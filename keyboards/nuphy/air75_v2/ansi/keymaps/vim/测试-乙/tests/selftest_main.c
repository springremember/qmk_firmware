/* 夹具自检入口 */
#include "test_common.h"
extern const hk_test_t hk_tests_selftest[];
extern const unsigned  hk_tests_selftest_n;
int main(int argc, char **argv) {
    hk_add_tests(hk_tests_selftest, hk_tests_selftest_n);
    return hk_run_all(argc > 1 ? argv[1] : NULL);
}
