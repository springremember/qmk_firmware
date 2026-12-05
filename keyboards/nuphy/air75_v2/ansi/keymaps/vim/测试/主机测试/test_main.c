/*
 * 主机测试入口：用例注册 + fork 隔离执行 + PASS/FAIL 统计
 *
 * 为什么要 fork：实现内部有大量静态状态（开关/count/g 前缀/影子/消费栈/寄存器类型），
 * 而规格不要求实现暴露 reset 钩子。每个用例在独立子进程里跑，天然获得「干净初始状态」，
 * 并且单个用例崩溃（段错误/断言）不会拖垮整套测试。
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#include "harness.h"
#include "cases.h"

#ifdef HOST_COVERAGE
/* gcc --coverage：子进程用 _exit，必须手动 reset/dump，否则用例执行不计入覆盖率 */
extern void __gcov_reset(void);
extern void __gcov_dump(void);
#endif

#define H_MAX_CASES 512

typedef struct {
    const char *id;
    const char *name;
    void (*fn)(void);
} test_case_t;

static test_case_t g_cases[H_MAX_CASES];
static int         g_case_count;

/* 用例注册：每个 TEST 宏生成一个 constructor，把用例加入总表 */
void h_register_case(const char *id, const char *name, void (*fn)(void)) {
    if (g_case_count >= H_MAX_CASES) {
        fprintf(stderr, "用例数超过上限 %d\n", H_MAX_CASES);
        exit(2);
    }
    g_cases[g_case_count].id   = id;
    g_cases[g_case_count].name = name;
    g_cases[g_case_count].fn   = fn;
    g_case_count++;
}

#define TEST(id_, name_, fn_)                                              \
    static void fn_(void);                                                 \
    static void __attribute__((constructor)) reg_##fn_(void) {             \
        h_register_case((id_), (name_), fn_);                              \
    }                                                                      \
    static void fn_(void)

/* 供 cases 文件包含：把 TEST 宏暴露出去 */
#ifndef HOST_TEST_CASE_MACRO
#define HOST_TEST_CASE_MACRO 1
#endif

static int run_one(int index) {
    const test_case_t *c = &g_cases[index];
    printf("[ RUN  ] %-16s %s\n", c->id, c->name);
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL  ] %-16s fork 失败\n", c->id);
        return 1;
    }
    if (pid == 0) {
        /* 子进程：独立状态 */
        alarm(20); /* 防死循环 */
#ifdef HOST_COVERAGE
        __gcov_reset();
#endif
        h_case_id = c->id;
        c->fn();
        fflush(stdout);
#ifdef HOST_COVERAGE
        __gcov_dump();
#endif
        _exit(h_fail_count() == 0 ? 0 : 1);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        printf("[FAIL  ] %-16s waitpid 失败\n", c->id);
        return 1;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("[PASS  ] %-16s %s\n", c->id, c->name);
        return 0;
    }
    if (WIFSIGNALED(status)) {
        printf("[FAIL  ] %-16s 子进程被信号 %d 终止（%s）\n", c->id, WTERMSIG(status),
               WTERMSIG(status) == SIGALRM ? "用例超时" : "崩溃");
    } else {
        printf("[FAIL  ] %-16s %s\n", c->id, c->name);
    }
    return 1;
}

int main(int argc, char **argv) {
    const char *filter = NULL;
    int         list_only = 0;
    const char *matrix_path = "../基线/组合矩阵.txt";
    int         matrix_create = 0, matrix_check = 0;

    setvbuf(stdout, NULL, _IOLBF, 0);

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--list")) list_only = 1;
        else if (!strcmp(argv[i], "--matrix-create") || !strcmp(argv[i], "--matrix-update")) matrix_create = 1;
        else if (!strcmp(argv[i], "--matrix-check")) matrix_check = 1;
        else if (!strncmp(argv[i], "--matrix=", 9)) matrix_path = argv[i] + 9;
        else if (!strncmp(argv[i], "--filter=", 9)) filter = argv[i] + 9;
        else if (!strcmp(argv[i], "--help")) {
            printf("用法: host-tests [--list] [--filter=子串]\n");
            return 0;
        }
    }

    h_global_init();

    if (matrix_create || matrix_check) {
        int nf = h_matrix_run(matrix_path, matrix_create);
        return nf == 0 ? 0 : 1;
    }

    if (list_only) {
        for (int i = 0; i < g_case_count; i++) printf("%s\t%s\n", g_cases[i].id, g_cases[i].name);
        return 0;
    }

    printf("============================================================\n");
    printf(" 主机测试（QMK stub，帧级断言）  用例数：%d\n", g_case_count);
    printf("============================================================\n");

    int pass = 0, fail = 0, skipped = 0;
    for (int i = 0; i < g_case_count; i++) {
        if (filter && !strstr(g_cases[i].id, filter) && !strstr(g_cases[i].name, filter)) {
            skipped++;
            continue;
        }
        if (run_one(i) == 0) pass++;
        else fail++;
    }

    printf("------------------------------------------------------------\n");
    printf("主机测试结果：PASS=%d FAIL=%d SKIP=%d（共 %d）\n", pass, fail, skipped, pass + fail + skipped);
    if (fail == 0) printf("判定：PASS\n");
    else printf("判定：FAIL（功能未实现或行为不符，见上面 [FAIL] 明细）\n");
    return fail == 0 ? 0 : 1;
}
