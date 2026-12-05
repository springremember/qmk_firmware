/* B 版测试代码 —— 静态表套件入口（只链接 keymap.c，不依赖 glue 实现文件） */
#include "test_common.h"

extern const hk_test_t hk_tests_table[];
extern const unsigned  hk_tests_table_n;

int main(int argc, char **argv) {
    hk_table_mode = true;
    hk_add_tests(hk_tests_table, hk_tests_table_n);
    return hk_run_all(argc > 1 ? argv[1] : NULL);
}
