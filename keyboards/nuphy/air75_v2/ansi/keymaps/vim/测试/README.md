# qmk-vim-alt / Air75 V2 —— A 版测试代码

> 依据：《测试规则-合并.md》§2 合并规则集（全分支覆盖）+《规格-README.md》。
> 本目录只放测试代码与产物，**不修改任何 QMK 核心源码与键盘驱动源码**。

## 1. 一键运行

```bash
# 在宿主机（夹具自检 + 静态检查 + 主机测试；无 ARM 工具链时编译门禁 BLOCKED）
./run-all.sh

# 指定被测 keymap（vim / vim-a / vim-b 任一实现）
./run-all.sh --keymap vim-a

# 在容器 qmk-air75 内跑完整门禁（含真实 ARM 编译）
lxc_exec name=qmk-air75 command='cd <本目录> && ./run-all.sh --keymap vim'
```

退出码：`0` = 全绿；`1` = 有 FAIL / BLOCKED；`2` = 参数或目录错误。
日志写入 `日志/run-<时间>-<keymap>.log`（持久目录，禁止 `/tmp`）。

也可用 `make all`（等价入口，见根 `Makefile`）：

```bash
make all                 # 夹具自检 + 静态 + 主机 + 编译门禁
make static / host / selftest / compile
```

## 2. 目录与文件

| 路径 | 作用 |
|---|---|
| `run-all.sh` | 一键入口：自检 → 静态 → 主机 → 编译门禁，输出 PASS/FAIL 统计与退出码 |
| `Makefile` | 等价入口（`make all` 等子目标） |
| `静态检查/static_check.py` | 解析 keymap 层表/配置/源码，逐项断言规格（`S-*` 规则） |
| `主机测试/stub/` | 自建 QMK stub 头（纯 C；键码由 QMK 源自动生成，`gen/` 可重生成） |
| `主机测试/harness/` | QMK 运行时 stub + 帧记录 + 帧级断言 + 矩阵注入（含同 scan 构造） |
| `主机测试/cases/` | 用例集（`H-*`，按 README 章节分文件） |
| `主机测试/test_main.c` | 用例注册 / fork 隔离 / 统计 / 退出码 |
| `编译门禁/compile_gate.sh` | 真实 ARM 工具链编译指定 keymap（默认独立构建目录 `.build_atest`，避免与并行开发的主构建互相覆盖），断言产物大小、`keymaps` 16 层、`layer_state` 32 位、关键符号 |
| `日志/` | 运行日志（持久） |
| `主机测试/产物/` | 主机测试二进制（持久） |

## 3. 判定口径

- 静态检查：每条规则 PASS / FAIL / WARN；WARN 不计入 FAIL。
- 主机测试：每个用例在独立子进程中执行，逐帧断言「键码 + 修饰 + 顺序 + 帧数」；
  失败输出规则 ID、期望串、实际帧列表。
- 编译门禁：`make` 返回 0 + 产物大小 + 符号断言；宿主无 `arm-none-eabi-gcc` 时
  输出 **BLOCKED**（退出 3），**不得当成 PASS**。
- 功能套件要求 **0 FAIL**；编译门禁要求 PASS。
- 「零帧」= 该窗口内没有任何键/消费/鼠标动作帧（纯修饰帧允许）；
  `EXPECT_TOTAL_ZERO()` 才是字面零帧。

## 4. 主机夹具（stub）要点

- 6KRO：`mods + keys[6]`，仅在状态变化时产生报告（`memcmp` 去重）；
  消费键/系统键按 usage 变化发送；鼠标**不去重**。
- 层解析：`layer_state | default_layer_state` 最高置位位向下找第一个非 `KC_TRNS`；
  按下缓存键码，抬起用缓存解析（禁 `STRICT_LAYER_RELEASE`）。
- `process_record_user` 返回 `false` → 已消费、短路默认处理；`true` → 夹具按 QMK
  `process_action` 语义执行默认动作（基础键/修饰/MO/TO/DF/TG/鼠标…）。
- raw/matrix 双快照：`h_raw_set()` 只改去抖前、`h_matrix_set()` 只改去抖后，
  用于构造「Shift 松开与 d 同 scan」「Ctrl 与 f 同 scan」等竞态。
- 虚拟时钟：`h_advance(ms)`；`wait_ms/us` 会推进时钟并记录（用于发现实现阻塞）；
  32 位回绕可测。
- 灯光：`h_render()` 调用实现的 `rgb_matrix_indicators_user()`，记录
  `rgb_matrix_set_color` 的终值与被写索引；兼容「固定亮度 / 跟随亮度」两种策略。
- 每个用例 fork 独立执行：实现内部静态状态天然隔离，单用例崩溃不拖垮套件。

## 5. 最近一次运行（2026-12-05，实现补全中）

| 套件 | 结果 | 说明 |
|---|---|---|
| 夹具自检 | PASS 7/7 | 夹具自身语义可信 |
| 静态检查 | PASS 89 / FAIL 35 / WARN 1 | 红灯集中在当前 `keymaps/vim` 实现：模式层命令写字面键码、操作符层无统一透传标记码、层 15 用 KC_TRNS 等 |
| 主机测试 | PASS 163 / FAIL 27 / 190 | 红灯覆盖 Esc 宽限、Fn 释放、同 scan 补判、`s`/`Y`/`d0`/`d$` 序列、计数插入、VLINE、鼠标退出释放等 |
| 编译门禁 | 见 `日志/compile-*.log` | 必须在容器 `qmk-air75` 内跑（宿主工具链也可，但默认用 `.build_atest` 避免冲突） |

这些失败来自实现尚未补全/行为不符，不是测试写错；实现修正后同一套测试应转绿。
（换实现可跑 `./run-all.sh --keymap vim-a` / `vim-b`。）

## 6. 当前状态与红灯说明

第 4 步要求「功能未实现时必须红灯」。当前 `keymaps/vim` 的实现仍在补全阶段，
因此：

- 若 `keymap.c` 缺失或编译不过 → 主机测试**编译失败**，`run-all.sh` 汇总为 FAIL；
- 若层表/键位未按规格写 → 静态检查逐条 FAIL（精确到 `S-*` 规则）；
- 若行为未实现 → 主机用例逐条 FAIL（精确到 `H-*` 规则）。

这些红灯来自「功能不存在」，不是写错测试制造；实现补全后同一套测试应转绿。

## 7. 测试范围边界

- 主机测试只覆盖「按键事件 → 层 → 发键」链路；无线 UART 时序、侧灯、EEPROM、
  睡眠/唤醒、宿主真实剪贴板行为不在主机层（属真机清单，标 UNVERIFIED）。
- 同 scan 补判依赖实现读取 `raw_matrix`（`extern matrix_row_t raw_matrix[MATRIX_ROWS]`）；
  夹具提供该符号与 `matrix`/`raw_matrix` 双快照。
- 真机清单（README §5.6 / TESTING §11）不在本套件内，交付前须逐条勾选或标
  UNVERIFIED，不得默认为 PASS。
