# 宿主语义回放基线（HEAD，2026-12-05 19:4x）

> 实现快照：`fef72a6e8b`（第五轮复审修复）；追踪器 + 回放器：`测试/语义/`。
> 命令：`node run.js --probe`（只记录，不因 FAIL 退出）。
> 结果：**PASS=4 FAIL=8**。

| 场景 | 结果 | 实测 value / clip | 期望 | 对应问题 |
|---|---|---|---|---|
| vhh_y | PASS | value=`abcdef` clip=`def` | value=`abcdef` clip=`def` | — |
| vhhh_y | PASS | value=`abcdef` clip=`cdef` | value=`abcdef` clip=`cdef` | — |
| v3h_d | PASS | value=`ab` clip=`cdef` | value=`ab` | — |
| vk_d | FAIL | value=`adef` clip=`bc\n` | value=`ef` | R6 复审5-2 D1 |
| vb_d | FAIL | value=`abc f` clip=`de` | value=`abc ` | R6 D1（词左少一字符） |
| v0_d | FAIL | value=`f` clip=`abc de` | value=`` | R6 D1（行首少一字符） |
| vgg_d | FAIL | value=`ef` clip=`abc\nd` | value=`f` | R6 D1（文档首少一字符） |
| yy_p | FAIL | value=`abc\n\nabc\ndef` clip=`abc\n` | value=`abc\nabc\ndef` | R6 复审5-2 D2 |
| dd_p | PASS | value=`def\nabc\n` clip=`abc\n` | value=`def\nabc`（允许行尾换行） | — |
| V_y_p | FAIL | value=`abc\n\nabc\ndef` clip=`abc\n` | value=`abc\nabc\ndef` | R6 D2 |
| fn_caps | FAIL | 1 个 LCTL 帧 | 0 | R6 复审5-1 D1 |
| fn_caps_f1 | FAIL | 3 个 LCTL 帧 | 0 | R6 D1 |

## 判读

- 失败集与 R6 三份报告的真实缺陷一致：Visual 非水平（4）、行级 `p`（2）、Fn Caps（2）。
- `vhh_y`/`vhhh_y`/`v3h_d` 通过，说明 R5 的水平反向修复有效；R6 暴露的是同一模型未覆盖的非水平分支。
- 该基线为红是预期：它证明新验收层确实能捕获 A/B 帧级测试漏掉的行为错误。
- 修复顺序：先修 P1 选区模型，再修行级 `p` 与 Caps；三者转绿后，本文件重命名为“基线（PASS）”。
