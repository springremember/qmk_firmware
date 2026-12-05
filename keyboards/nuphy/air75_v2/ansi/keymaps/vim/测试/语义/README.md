# 宿主语义回放（验收层）

> 目的：把“固件发了什么键”推进到“用户在编辑器里得到什么文本/选区”。
> 这是 P0-1 的落地，不是替代 A/B 帧测试，而是补上缺失的验收层。

## 1. 为什么需要

A/B 两套主机测试是**帧级**的：断言 `Shift+Right ×3`、`Ctrl+C`、`Esc` 等帧序列。
它能锁 HID 配对、层解析、发键顺序，但不能证明宿主最终文本正确。
六轮评审里反复出现的 Visual 选区、行级 `p`、Fn Caps 都是“帧全绿、宿主结果错”。
本目录把评审者手工做的 Chromium 探针固化成每次可跑的回归。

## 2. 链路

```
真实实现 + A 版夹具（QMK stub）
        │  trace_runner.c：执行场景，导出 HID 帧 JSON
        ▼
   out/trace_runner <scenario>
        │  run.js：在 Chromium <textarea> 中重放帧
        ▼
   最终 value / selectionStart-End / 剪贴板
        │  与 Vim 语义期望比对
        ▼
   out/结果.md、out/结果.json（PASS/FAIL）
```

- `trace_runner.c`：只调用 A 版 harness 公开 API（`h_boot`/`h_tap`/…），不改实现。
- `run.js`：真实 Chromium 原生处理方向键/Home/End/Enter/Esc 的选区行为；
  `Ctrl+C/X/V` 由页面内剪贴板模型拦截（避免 headless 剪贴板权限差异）。
- 每个场景独立进程执行（实现内部静态状态天然隔离）。

## 3. 场景（12 个）

| 场景 | 输入/操作 | 期望 |
|---|---|---|
| `vhh_y` | `abcdef`，光标在 f，`v h h y` | 剪贴板 `def`，文本不变 |
| `vhhh_y` | 同上，`v h h h y` | 剪贴板 `cdef` |
| `v3h_d` | `abcdef`，`v 3 h d` | 文本 `ab` |
| `vk_d` | `abc\ndef`，光标 d，`v k d` | 文本 `ef` |
| `vb_d` | `abc def`，光标 f，`v b d` | 文本 `abc ` |
| `v0_d` | `abc def`，光标 f，`v 0 d` | 文本空 |
| `vgg_d` | `abc\ndef`，光标 e，`v g g d` | 文本 `f` |
| `yy_p` | `abc\ndef`，`y y p` | `abc\nabc\ndef`（不多空行） |
| `dd_p` | `abc\ndef`，`d d p` | `def\nabc`（允许行尾一个换行） |
| `V_y_p` | `abc\ndef`，`V y p` | `abc\nabc\ndef` |
| `fn_caps` | Mac Insert，按住 Fn，点 Caps | 无 `LCTL` 帧 |
| `fn_caps_f1` | Mac Insert，按住 Fn+Caps，点 F1 | 无 `LCTL` 帧 |

## 4. 运行

```bash
cd 测试/语义
make trace          # 编译追踪器
node run.js --probe # 只输出实测值（不因 FAIL 退出）
make semantic       # 断言模式；有 FAIL 退出 1
node run.js --filter=vk_d
```

依赖：gcc、Node、Playwright（DSH profile 内有）、本机 Chromium。
浏览器临时目录在 `~/.cache/dsh-semantic-chrome/`（不用 `/tmp`）。

## 5. HEAD 基线（2026-12-05 19:4x，实现 `fef72a6e8b`）

`node run.js --probe`：**PASS=4 FAIL=8**。

| 失败场景 | 实测 | 期望 | 对应评审问题 |
|---|---|---|---|
| `vk_d` | `adef` | `ef` | R6 复审5-2 D1（`v k d` 删错） |
| `vb_d` | `abc f` | `abc ` | R6 D1（词左选区少一字符） |
| `v0_d` | `f` | `` | R6 D1（行首选区少一字符） |
| `vgg_d` | `ef` | `f` | R6 D1（文档首选区少一字符） |
| `yy_p` | `abc\n\nabc\ndef` | `abc\nabc\ndef` | R6 D2（行级 p 多空行） |
| `V_y_p` | `abc\n\nabc\ndef` | `abc\nabc\ndef` | R6 D2 |
| `fn_caps` | 1 个 LCTL 帧 | 0 | R6 复审5-1 D1 |
| `fn_caps_f1` | 3 个 LCTL 帧 | 0 | R6 D1 |

通过的 4 个：`vhh_y`、`vhhh_y`、`v3h_d`（R5 水平反向修复有效）、`dd_p`（允许行尾换行）。

**基线为红是预期的**：它证明新验收层能捕获旧测试漏掉的真实缺陷。修复后必须转绿；
在此之前不应以 A/B 全绿作为交付依据。

## 6. 边界与局限

- 只覆盖 Chromium `<textarea>`；VS Code / macOS 原生控件 / 终端仍由 `测试/验收/真机清单` 负责。
- Ctrl+C/X/V 用页面内模型，不依赖系统剪贴板；这能稳定复现文本效果，但不测试剪贴板权限/格式。
- 不替代 A/B：帧测试仍负责 HID 配对、层解析、预算、同 scan 等实现级正确性。
- 不是真机：无线、睡眠、VIA/EEPROM、宿主差异仍未验证。
