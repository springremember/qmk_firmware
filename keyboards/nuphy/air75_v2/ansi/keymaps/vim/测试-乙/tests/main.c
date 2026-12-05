/* B 版测试代码 —— 主机行为套件入口：汇总全部用例表并运行 */
#include "test_common.h"

extern const hk_test_t hk_tests_table[];
extern const unsigned  hk_tests_table_n;
extern const hk_test_t hk_tests_esc_normal[];
extern const unsigned  hk_tests_esc_normal_n;
extern const hk_test_t hk_tests_ops_visual[];
extern const unsigned  hk_tests_ops_visual_n;
extern const hk_test_t hk_tests_review[];
extern const unsigned  hk_tests_review_n;
extern const hk_test_t hk_tests_mouse_altfn[];
extern const unsigned  hk_tests_mouse_altfn_n;

int main(int argc, char **argv) {
    hk_add_tests(hk_tests_table, hk_tests_table_n);
    hk_add_tests(hk_tests_esc_normal, hk_tests_esc_normal_n);
    hk_add_tests(hk_tests_ops_visual, hk_tests_ops_visual_n);
    hk_add_tests(hk_tests_mouse_altfn, hk_tests_mouse_altfn_n);
    hk_add_tests(hk_tests_review, hk_tests_review_n);
    return hk_run_all(argc > 1 ? argv[1] : NULL);
}
