# qmk-vim-alt / NuPhy Air75 V2 完整测试规则（编号 C）

> 本文件是**测试设计说明**（规则 + 判定标准），不是测试代码。
> 它要能直接指导第 3 步的测试代码实现，并作为第 6/7/8 步的验收依据。
>
> 编写方式：只依据 `README.md`（规格权威）、`TESTING.md`（测试要点）、`报告/承接报告.md`（键盘事实）、
> `报告/环境说明.md`（环境事实）与 `keyboards/nuphy/air75_v2/ansi/`、`quantum/` 源码独立推导，
> **未参考任何其他测试规则产出**；未修改任何源码；未使用 `/tmp`。

**输出编号**：C　**目标路径**：`/home/springremember/qmk-build/报告/测试规则-C.md`
**规则总数**：见 §13 覆盖矩阵末行的统计（S/C/H/X/D/R/M/G/HC 八类）。

---

## 0. 本文件的地位与用法

### 0.1 权威顺序

| 序 | 依据 | 用途 | 冲突时 |
|---|---|---|---|
| 1 | `README.md`（1067 行，commit `56f7ee87…`） | 行为规格 | **以 README 为准** |
| 2 | `报告/承接报告.md`（第 0 步闸门通过版） | 本键盘硬件事实、灯光落点、已知偏差 | 与 README 冲突时以 README 为准，并在规则备注里写明偏差编号（D-xx） |
| 3 | `报告/环境说明.md` | 工具链、容器、可用的 QMK 头文件、测试环境限制 | 只作环境事实 |
| 4 | `TESTING.md` | 测试要点（**不是**用例清单，也不是权威） | 与 README 冲突时以 README 为准；本文件 §12 列出本规则与 TESTING 的取舍 |
| 5 | 本文件 | 测试规则 | 本文件与 README 冲突 → 本文件错，需修本文件 |

### 0.2 被测对象

- 源码树：`/home/springremember/qmk-build`（QMK snapshot `fab422f1` + 两个已裁决核心补丁 `319ee871`、`61df67af`）。
- 键盘目录：`keyboards/nuphy/air75_v2/ansi/`。
- 被测 keymap：`keyboards/nuphy/air75_v2/ansi/keymaps/vim/`。
  - 下文用 **`KM`** 指代该目录。若实现方使用其它目录名，只需把 `KM` 全局替换，**规则本身不变**。
  - `KM/承接报告.md` 必须存在（README §5.6，L967-987），本文件 §9 D-01 检查。

### 0.3 每条规则的字段

复杂规则用块状格式，字段固定：

```
#### <ID> <标题>
- 来源：README §x.x（L起-L止）[；承接报告 Cx.x / D-xx]
- 层：静态 | 编译 | 主机 | 真机
- 前置：Vim 开关 / 档位（Mac=0、Win=2）/ 起始层 / 光标与文本假设 / 时钟
- 输入：矩阵位置或键序列（含 ↓↑ 与时长）
- 期望：键事件序列 / 帧 / 层状态 / consumed 标记 / LED / 鼠标报告
- 判定：PASS 条件；FAIL 时打印什么
- 备注：推导来源、规格空白 G-xx、变异覆盖 M-xx
```

批量同类规则用表格，列固定为：`ID | 前置 | 输入 | 期望 | 判定/备注`。

### 0.4 不做什么

- 本文件**不写**测试代码、不指定测试框架、不指定断言库。
- 本文件**不做**实现选型（例如 VIM_* 键码的具体数值）。
- 本文件**不重复** README 全文，只引用章节与行号。

---

## 1. 判定口径

### 1.1 四个测试层（README §5.2 L849-863）

| 层 | 代号 | 跑什么 | 判定方式 | 失败时的含义 |
|---|---|---|---|---|
| 静态 | `S` | 解析 `KM/keymap.c`、`KM/config.h`、`KM/rules.mk`、`KM/*.c` 源码文本/AST | 逐条规则断言源码结构；不编译 | 层表写错、层写法违规、禁项被引入 |
| 编译 | `C` | 容器 `qmk-air75` 内 `make nuphy/air75_v2/ansi:vim SKIP_VERSION=yes -j4` | `rc=0` + 编译期静态断言 + 产物符号/尺寸/哈希 | 层数/位宽/配置冲突、产物缺失 |
| 主机 | `H` | 宿主 gcc + **自建 QMK stub**（纯 C），帧级断言 | 0 FAIL（逐用例） | 行为与 README 不符 |
| 真机 | `D` | 烧录后人工清单 | 清单逐项勾选；未测项必须写「未验证」 | 硬件/宿主兼容/时序问题 |

**硬性约束**（`报告/环境说明.md` L58-64）：

- 主机测试**不得**依赖 QMK 自带 gtest：`lib/googletest` 不存在，`make test:*` 不可用。必须自建 stub。
- 不使用 `/tmp` 作工作目录；测试代码、stub、二进制、日志一律放
  `/home/springremember/qmk-build/测试/`（持久目录，README §5.7 L989-991）。
- 主机测试禁止用真实 `sleep` 推进时间：所有计时用虚拟时钟（规则 HC-09）。

### 1.2 PASS / FAIL / 未验证

| 结论 | 定义 | 允许出现在 |
|---|---|---|
| **PASS** | 该规则的全部断言成立 | 所有层 |
| **FAIL** | 任一断言不成立；必须打印「期望序列 vs 实际序列」的逐项 diff | 所有层 |
| **SKIP** | 仅允许「夹具无矩阵几何」导致同 scan 类规则不可执行；必须在报告中列出 SKIP 清单与原因 | 仅 `H` 层 |
| **未验证** | 需要真机但尚未执行 | 仅 `D` 层；且**不得**被当作 PASS |

门禁数字（README §5.2 L856-861、§5.3 L865-869）：

1. `make all` 全绿；功能套件 **0 FAIL**；
2. 矩阵测试（定义见附录 E）对基线 **无 NEW-FAIL**（唯一例外）；
3. 变异门禁：§11 的 10 处破坏必须**全部**被抓到（每处至少 1 条规则变红）；
4. 真机清单全过，未测项标「未验证」；
5. 红灯必须真实（第 4 步红灯来自「功能不存在」，不得靠写错测试制造）。

### 1.3 不允许的「通过」方式

- 用 `SKIP` 掩盖功能缺失（SKIP 只允许同 scan 且无矩阵几何）。
- 把「真机没测」写成 PASS。
- 用「实现里加开关让测试走另一条路」制造绿灯（变异门禁会抓，见 §11）。
- 只断言「有发键」不断言「发了什么键、几帧、什么修饰」——所有发键规则都必须断言键码 + 修饰 + 次数。

---

## 2. 记号与观测模型

### 2.1 输入记号

| 记号 | 含义 |
|---|---|
| `A↓` / `A↑` / `A↓↑` | 按下 / 抬起 / 一次 tap（按下后立即抬起，中间无其它事件） |
| `A↓⟨120⟩↑` | 按下 120 ms 后抬起（用于 Esc 时长判定） |
| `×N` | 重复 N 次 |
| `[S]+d` | 物理 Shift 按住时按 `d`（Shift 的按下事件在此之前已投递） |
| `d∥[S]↓` | 同 scan：`d` 与 Shift 的按下落在同一次扫描（§7.14） |
| `(r,c)` | 矩阵位置 `row, col`（本键盘 6×17，见 §4.2） |
| `─` / `零帧` | 不产生任何 HID 报告 |
| `Δt=+3000ms` | 虚拟时钟推进 3000 ms |

### 2.2 观测模型（主机层必须全部可观测）

| 观测量 | 记法 | 说明 |
|---|---|---|
**键事件序列** | `KSE` | 每次真正发给宿主的键：`(键码, 修饰, press/release)`，按时间排序。**这是主断言。** |
**动作** | `ACT` | 一对同键码 press/release（含修饰）。用于 §5.5 的 250 上限与线性性检查。 |
**帧** | `FRM` | 每份 HID 报告：`(mods, keys[6])` 或鼠标报告 `(buttons, dx, dy, wheel)`。顺序记录，含空报告。 |
**零帧** | `FRM=0` | 报告条数为 0（连空报告都没有）。 |
**consumed** | `C` | 该按键事件是否被固件吞掉（`process_record` 返回 false）。每个事件单独记录，press/release 分别记。 |
**层** | `LAYER` | 当前有效层 = `get_highest_layer(layer_state \| default_layer_state)`；同时记录 `layer_state` 原始位图与 `default_layer_state`。 |
**LED** | `LED[i]` | `rgb_matrix_set_color(i,r,g,b)` 的最终值（每个索引只保留最后一次调用）；同时记录被写过的索引集合。 |
**鼠标** | `MS` | 鼠标报告事件（按钮位、位移、滚轮）。 |
**等待** | `WAIT` | 该用例窗口内 `wait_ms()` 的累计毫秒数。 |

### 2.3 期望值的书写规则

1. **键码**一律写 QMK 键码名（`KC_LEFT`、`KC_PGDN`、`KC_F1`…）或鼠标码（`MS_LEFT`…）。
2. **修饰**写成 `mods=LCTL` 这类位集合；未写即 `mods=0`。
3. **次数**必须写数字，不写「若干」。
4. **和弦**必须写「单帧同时含修饰与键」（README §5.8.2 L1005-1009），拆帧即 FAIL：
   - 允许的按下帧：`{mods=M, keys=[K]}`；
   - 禁止的中间帧：`{mods=0, keys=[K]}`（键还在按、修饰已松）；
   - 抬起允许 1～2 帧，最后一帧必须 `{mods=0, keys=[]}`（若用户没有物理按住该修饰）。
5. **零帧**类规则必须同时断言 `FRM=0` **与** press/release 两个事件 `C=true`（只断言不发键不够，还要确认 release 也被吞）。
6. 每条规则只测一件事；同一前置的多条规则由用例框架共享 setup。

---

## 3. 主机夹具契约（HC）

> 这一节是主机层的**实现前提**。测试代码必须先满足 HC，否则 H 类规则没有意义。

### 3.1 夹具边界

| ID | 契约 | 判定 |
|---|---|---|
| **HC-01** | 纯 C（C99+），宿主 gcc 或容器 gcc 直接编译；**不引入 C++、不引入 gtest、不调用 `make test:*`** | 编译命令中无 gtest/`-lstdc++` |
| **HC-02** | 源码与产物放 `测试/` 下的持久子目录；二进制、日志、失败 diff 落盘 | 路径以 `/home/springremember/qmk-build/测试/` 开头 |
| **HC-03** | 输入原语：`press(r,c)` / `release(r,c)` / `advance(ms)`；一次调用只投递一个矩阵事件 | 存在同名 API |
| **HC-04** | 按下解析：`layer_switch_get_layer(key)` → `keymap_key_to_keycode(layer,key)` → `process_record`；抬起解析**用按下时缓存的层与键码** | 用例「按下 d 后切层再抬起 d」不重复执行命令 |
| **HC-05** | 分派链必须是 `process_record` → `process_record_quantum` → `process_record_kb` → `process_record_user`（与 QMK 一致：kb 先调 user，见 `quantum/quantum.c:165-171`、`ansi.c:445-448`） | 用例断言「user 返回 false 时 kb 不执行」 |
| **HC-06** | 必须实现并记录：`register_code` / `unregister_code` / `register_mods` / `unregister_mods` / `add_mods` / `del_mods` / `set_mods` / `clear_mods` / `send_keyboard_report` | 每调用一次都进 KSE/FRM |
| **HC-07** | 帧模型 6KRO：每份报告 = 6 个键槽 + mods；`send_keyboard_report()` 每次调用记 1 帧（**即使内容与上帧相同**）；「零帧」= 该窗口内帧数 0 | 孤儿 release 会被抓成一帧 |
| **HC-08** | 鼠标：`mousekey_on/off` + `send_mouse_report` 记录 buttons/dx/dy/wheel | 鼠标规则可断言 |
| **HC-09** | 虚拟时钟：`timer_read32/timer_elapsed32/timer_elapsed` 由夹具提供，`advance(ms)` 推进；**禁止真实 sleep** | 全用例总耗时 < 5 s |
| **HC-10** | `wait_ms()` 记账到 `WAIT`，不真实等待 | `WAIT=0` 是 §7.12 的一条规则 |
| **HC-11** | raw matrix 钩子：默认「无数据」；`set_raw(r,c,v)` 注入；`reset` 清空。实现侧必须通过可替换钩子读取（README §2.10.2 L618） | 同 scan 用例依赖此项 |
| **HC-12** | 层状态用 QMK 真语义：`layer_state_t` ≥ 32 位、`layer_move/on/off`、`get_highest_layer`、`default_layer_state`；**默认层由用例显式设置**（Mac=`1<<0`，Win=`1<<2`），不得依赖拨档 GPIO | 用例可自由切档 |
| **HC-13** | LED：`rgb_matrix_set_color(i,r,g,b)` 记录终值；`rgb_matrix_get_val()` 可配置（默认 128）；`rgb_matrix_is_enabled()` 可配置 | 灯光规则可断言 |
| **HC-14** | 每个用例开始前 reset：层状态、默认层、Vim 开关、count、g 前缀、寄存器类型、操作符状态、消费栈、修饰影子、时钟、帧缓冲、KSE、LED、WAIT | 用例可乱序执行 |
| **HC-15** | 断言 API 至少提供：`expect_kse([...])`、`expect_frames([...])`、`expect_layer(8)`、`expect_consumed(pos, press, bool)`、`expect_led(0, r,g,b)`、`expect_zero_frames()`、`expect_wait(0)` | 规则可逐条映射 |
| **HC-16** | 失败输出：打印「规则 ID / 期望序列 / 实际序列 / 首个分歧位置 / 当时的层与修饰影子」 | 可直接定位 |

### 3.2 夹具自检（必须先跑，否则 H 层结果不可信）

| ID | 自检 | 期望 |
|---|---|---|
| **HC-S1** | Mac 档 BASE(0)，按 `A(3,1)` | KSE = `KC_A↓↑`，1 动作 2 帧，`C=false` |
| **HC-S2** | Win 档 BASE(2)，按 `Caps(3,0)` + `C(4,4)` | KSE 含 `mods=LCTL` 的 `KC_C↓↑`（改造后） |
| **HC-S3** | 夹具时钟 `advance(199)` / `advance(200)` | `timer_elapsed32` 精确差 199 / 200 |
| **HC-S4** | `set_raw(r,c,1)` 后读钩子 | 读到 1；`reset` 后读到「无数据」 |
| **HC-S5** | `layer_move(8)` 后 `get_highest_layer` | 8；`layer_on(15)` 后 15；`layer_off(15)` 后 8 |
| **HC-S6** | 人为让 `process_record_user` 返回 false 的键 | 该事件 `C=true` 且 `FRM` 不增 |

### 3.3 夹具的能力边界（必须在报告里声明）

- 6KRO 模型：NJRO/NKRO 的 6 键以上并发**不在主机层验证**（转真机 D-14）。
- 无线链路、睡眠、侧灯位操作、EEPROM 均**不在主机层**（转真机 D-09/D-10/D-12）。
- 触摸/手势、宿主编辑器真实行为**不在主机层**（转真机 D-17）。

---

## 4. 本键盘固定事实（规则的前置常量）

> 来源：`报告/承接报告.md` §1（H01-H47）、附录 A/B/C，并已用 `keyboard.json` 复核。

### 4.1 层号（README §1.2.1 L48-60 + 承接报告附录 A）

| 层 | 名称 | 备注 |
|---|---|---|
| 0 | Mac BASE | Mac 档默认层 |
| 1 | Mac Fn | `MO(1)`；含 `MO(4)` 侧灯入口 |
| 2 | Win BASE | Win 档默认层 |
| 3 | Win Fn | `MO(3)`；含 `MO(4)` |
| 4 | 侧灯层（SIDE） | `Fn+M → MO(4)`，原厂自保持 |
| 5-7 | 空 | VIA 可编辑但无层激活路径；必须为空 |
| 8 | NORMAL | Vim 单键命令 |
| 9 | D_OP | `d` |
| 10 | C_OP | `c` |
| 11 | Y_OP | `y` |
| 12 | VISUAL | `v` |
| 13 | VLINE | `V` |
| 14 | MOUSE | `右Alt+M` |
| 15 | FUNCTION | 按住右 Alt 位 |

- 默认层由硬件拨档决定：Mac → `default_layer_set(1<<0)`、NKRO 关；Win → `1<<2`、NKRO 开（`ansi.c:304-320`、`:374-390`）。
- 原厂只定义 0-4 层（`keymaps/default/keymap.c:23-65`），5-7 与 8-15 当前为空 → 8-15 可建（承接报告 C1.2.1）。

### 4.2 矩阵位（`MATRIX_ROWS=6`、`MATRIX_COLS=17`、`COL2ROW`、去抖 2 ms）

按矩阵行列出**实际使用**的 84 个位置（`keyboard.json:869-1638` 与附录 B 复核）：

| 行 | 位置 |
|---|---|
| r0（15） | (0,0)Esc (0,1)F1 (0,2)F2 (0,3)F3 (0,4)F4 (0,5)F5 (0,6)F6 (0,7)F7 (0,8)F8 (0,9)F9 (0,10)F10 (0,11)F11 (0,12)F12 (0,14)Del (0,15)Ins |
| r1（16） | (1,0)`` ` `` (1,1)1 (1,2)2 (1,3)3 (1,4)4 (1,5)5 (1,6)6 (1,7)7 (1,8)8 (1,9)9 (1,10)0 (1,11)- (1,12)= (1,13)Bksp (1,15)Home (1,16)PgUp |
| r2（17） | (2,0)Tab (2,1)Q (2,2)W (2,3)E (2,4)R (2,5)T (2,6)Y (2,7)U (2,8)I (2,9)O (2,10)P (2,11)[ (2,12)] (2,13)\\ (2,14)Print (2,15)End (2,16)PgDn |
| r3（14） | (3,0)Caps (3,1)A (3,2)S (3,3)D (3,4)F (3,5)G (3,6)H (3,7)J (3,8)K (3,9)L (3,10); (3,11)' (3,13)Enter (3,14)RCtrl |
| r4（13） | (4,0)LShift (4,2)Z (4,3)X (4,4)C (4,5)V (4,6)B (4,7)N (4,8)M (4,9), (4,10). (4,11)/ (4,13)RShift (4,14)↑ |
| r5（9） | (5,0)LCtrl (5,1)Opt/Win (5,2)Cmd/Alt (5,6)Space (5,9)Cmd/RAlt (5,10)Fn (5,13)← (5,14)↓ (5,15)→ |

- **底排 10 键**：`(5,0)(5,1)(5,2)(5,6)(5,9)(5,10)(3,14)(5,13)(5,14)(5,15)`；**`↑` 在 (4,14)**，不在底排（承接报告 D-07）。
- **Space 右侧非方向键恰 3 个**：`(5,9)(5,10)(3,14)` → README §3.2 的 **3 键档（Alt、Fn、Ctrl）**，无 Menu。
- 两档左三键互换：Mac `(5,0)LCTL (5,1)LALT (5,2)LGUI`；Win `(5,0)LCTL (5,1)LGUI (5,2)LALT`。
- 右 Alt 位 `(5,9)`：Mac = `KC_RGUI`（右 Cmd），Win = `KC_RALT`；**按物理位置拦截**（VIA 改键也有效）。

### 4.3 LED（`rgb_matrix.layout` 85 条）

| 事实 | 值 |
|---|---|
| 键灯 | 索引 0-83 对应 84 键；**索引 84 无矩阵位，`ansi.c:711` 每帧强制置黑 → 不可用** |
| 状态灯落点（承接报告 §3.2 主方案） | **LED 0（Esc）**，辅 **LED 80（Space）**；其余键灯不写 |
| LED 0 | `matrix [0,0]` = Esc |
| LED 80 | `matrix [5,6]` = Space |
| 亮度上限 | `max_brightness=128`；`rgb_matrix_set_color()` **不缩放**（`quantum/rgb_matrix/rgb_matrix.c:146-148`） |
| 侧灯（12 颗，C8） | 被原厂链路/Caps/档位/电量占用 → **不参与 Vim 状态**（承接报告 D-05） |
| 渲染钩子 | keymap 的 `rgb_matrix_indicators_user()` **必须返回 true**，否则 `ansi.c:705-707` 短路，原厂电量数字与 84 号灯置黑失效（承接报告 D-18） |

### 4.4 原厂自定义键码（必须放行，不得吞）

`ansi.h:22-50` 共 24 个：`RF_DFU`、`LNK_USB`、`LNK_RF`、`LNK_BLE1/2/3`、`MAC_TASK`、`MAC_SEARCH`、`MAC_VOICE`、`MAC_CONSOLE`、`MAC_PRT`、`MAC_PRTA`、`SIDE_VAI/VAD/MOD/HUI/SPI/SPD`、`DEV_RESET`、`SLEEP_MODE`、`BAT_SHOW`、`MAC_DND`、`BAT_NUM`、`RGB_TEST`。

- 它们落在 `QK_KB_0..QK_KB_23`；Vim 专用码应使用 `QK_USER_0..31`（`0x7E40` 起）或 `QK_KB_24..31` 余量（承接报告 D-11）。
- **任何吞掉这些码的实现都是 FAIL**（会让层 15 蓝牙/电量/鼠标入口与原厂 Fn 侧灯/复位全部失效）。

### 4.5 环境与工具链（`报告/环境说明.md` L58-64）

| 项 | 值 |
|---|---|
| 编译容器 | `qmk-air75`（base = `/home/springremember/qmk-build`，bind mount 同路径） |
| 编译命令 | `make nuphy/air75_v2/ansi:vim SKIP_VERSION=yes -j4` |
| 工具链 | `arm-none-eabi-gcc 14.2.1`、`qmk CLI 1.2.0`、`dfu-util 0.11` |
| 主机测试 | **QMK gtest 不可用**（`lib/googletest` 缺失）→ 自建纯 C stub |
| raw matrix | `extern matrix_row_t raw_matrix[MATRIX_ROWS]`（`quantum/matrix_common.c:22`），`matrix.h` 不暴露，需自行 extern |
| 持久目录 | `测试/`、`日志/`、`验收/`、`交付/`、`备份/`、`报告/` |

---
