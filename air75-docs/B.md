# NuPhy Air75 V2（ANSI 84 键）键盘承接报告

| 项 | 内容 |
|---|---|
| 依据规格 | `README.md`（qmk-vim-alt 规格，唯一权威） |
| README commit | `56f7ee87fe3760c64672054c5cd5be393c2b199c`（1067 行） |
| 本机 README 校验 | sha256 `c17230578e14c029eb52517f8c95a7b96939b8b90f7902f0683746252fc51c16`，1067 行（与上列 commit 对应版本；若两者不一致，以该 commit 为准并重核本报告） |
| 源码树 | `qmk-build/keyboards/nuphy/air75_v2/ansi/`（QMK 2024-08 树，`docs/ChangeLog/20240825.md` 为最新一次破坏性变更） |
| 报告路径 | `qmk-build/报告/B.md` |
| 报告性质 | **承接评估**（README §5.4 第 0 步产物）：说明本键盘承接哪些功能、哪些不承接、哪些有偏差。判定口径见 §0.2；本快照实现状态见 §0.3 |
| 源码改动 | 无（本报告只读源码；未修改任何源码，未使用 `/tmp` 作工作目录） |

> 下文所有 `文件:行号` 中，**键盘源码路径均相对 `keyboards/nuphy/air75_v2/ansi/`**；QMK 核心路径（`quantum/…`、`platforms/…`、`builddefs/…`、`docs/…`）相对 `qmk-build/`。

---

## 0. 快照、判定口径与实现状态

### 0.1 源码快照

本报告写作时（2026-12-04 22:2x CST）对源码逐文件取 sha256 锁定版本；后续若文件哈希变化，本报告的 `文件:行号` 需重新核对。

| 文件 | 行数 | sha256（前 16 位） |
|---|---|---|
| `config.h` | 55 | `5749525a8aa92527` |
| `ansi.c` | 745 | `e1572d9c91e03941` |
| `ansi.h` | 172 | `48cd4cf4ce3ae1ce` |
| `side.c` | 874 | `da5865215e1e4656` |
| `side_driver.c` | 106 | `d2596be1c37f3cd9` |
| `side_table.h` | 575 | `370f3a0aae3b5ddb` |
| `sleep.c` | 121 | `33e399b96963af7c` |
| `rf.c` | 707 | `070d90774568d65c` |
| `rf_driver.c` | 65 | `93d01eb465cd0bf3` |
| `keyboard.json` | 1645 | `770b92baebe19678` |
| `keymaps/default/keymap.c` | 66 | `72b71b737af43829` |
| `keymaps/via/keymap.c` | 66 | `e0eb517184aea045` |
| `keymaps/via/rules.mk` | 1 | `c694b71bc1323fe6` |
| `keymaps/via/NuPhy Air75 V2 via3.json` | 191 | `5c159cd4f219b855` |
| `rules.mk` | 3 | `dae7ebb2e58f9c17` |
| `halconf.h` / `mcuconf.h` | 23 / 23 | `5c8c9e8b588cd297` / `8ffa8918982b1ecd` |

> 说明：`config.h` 在本次任务起草期间被外部改动过一次（`DYNAMIC_KEYMAP_LAYER_COUNT` 由 16 改为 12、`RGB_MATRIX_DEFAULT_MODE` 由 `RGB_MATRIX_SOLID_COLOR` 改为 `RGB_MATRIX_CYCLE_LEFT_RIGHT`，mtime 22:11:56）。本报告一律以上表哈希（= 当前 `qmk-build` 工作树）为准。

### 0.2 判定口径（§5.6 三分法）

| 判定 | 含义 |
|---|---|
| **承接** | 本键盘的硬件与固件底座能按 README 原样承接，无需本键盘特有改造 |
| **部分承接** | 可承接，但需要本键盘特有改造，或承接后仍存在偏差（每条在「依据」里写明） |
| **不承接** | 本键盘无法承接（物理/资源限制），或 README 自身明确不提供/明确让位于其它设计（写明原因） |

另设「**本快照现状**」列：`已实现` = 原厂源码已有该行为；`部分实现` = 原厂有底座但不完整；`未实现` = 本快照无任何代码，适配阶段需要写；`待裁决` = 需人工在规格层裁决后才能定实现。

### 0.3 本快照实现状态（必须先看）

**本快照是原厂 NuPhy QMK 端口，没有任何 Vim 实现。**

- 本键盘目录 `keyboards/nuphy/air75_v2/` 与 `quantum/` 下 grep `vim`：键盘目录无命中，`quantum/` 只有 `quantum/repeat_key.c` 注释里提到 Vim（QMK 自带 repeat key，与本项目无关）；
- keymaps 只有 `default` 与 `via` 两套，均为 **5 层**（0=Mac BASE、1=Mac Fn、2=Win BASE、3=Win Fn、4=侧灯层），见 `keymaps/default/keymap.c:20-66`；
- 不存在层 8-15，不存在 `VIM_*` 键码，不存在 glue/消费栈/修饰影子。

因此：**本报告中所有「承接」是承接能力判定，不是交付验收结论。** 按 §5.6「承接 = 实现且验证过」，交付时每一项「承接/部分承接」都必须用真机验证把「本快照现状」从「未实现」改为「已实现」，否则不得宣称适配完成。

---

# 第一章 键盘型号与硬件事实

> 对应 §5.6 第 1 项：矩阵尺寸、MCU、层数上限、底排布局、有无右 Alt、Fn 键类型、LED 布局。

## 1.1 型号与键盘身份

| 事实 | 值 | 依据 |
|---|---|---|
| 型号 | NuPhy Air75 V2，ANSI，84 键 | `keyboard.json:2`、`keyboard.json:869`（`LAYOUT_ansi_84`）、`readme.md:3` |
| 布局键数 | 84（`LAYOUT_ansi_84` 的 84 个条目） | `keyboard.json:869-1638` |
| USB | VID `0x19F5` / PID `0x3246`，device_version `1.2.0`，`no_startup_check: true` | `keyboard.json:4-9` |
| 刷写 | `stm32-dfu`；Bootmagic 复位键位 (0,0) 即 Esc | `keyboard.json:21`、`keyboard.json:11`、`readme.md:24` |
| 构建名 | `make nuphy/air75_v2/ansi:default` / `:via` | `readme.md:10-16` |

## 1.2 矩阵

| 事实 | 值 | 依据 |
|---|---|---|
| 矩阵尺寸 | **6 行 × 17 列**（102 个位置） | `keyboard.json:23-51`、`keyboard.json:1641-1644` |
| 行引脚 | `C14, C15, A0, A1, A2, A3` | `keyboard.json:43-50` |
| 列引脚 | `A4, A5, A6, B9, B0, B1, B10, B11, B12, B13, B14, B15, A8, A9, A10, A15, B3` | `keyboard.json:24-42` |
| 二极管方向 | `COL2ROW`；扫描按行 0→5（逐行置行、读列） | `keyboard.json:52`、`quantum/matrix.c:326-330` |
| 去抖 | `debounce: 2`（ms）；去抖算法为默认 `sym_defer_g`（全局延迟去抖） | `keyboard.json:22`、`builddefs/common_features.mk:653` |
| 实际使用 | 84 个位置；**18 个位置空置**：`(0,13) (0,16) (1,14) (3,12) (3,15) (3,16) (4,1) (4,12) (4,15) (4,16) (5,3) (5,4) (5,5) (5,7) (5,8) (5,11) (5,12) (5,16)` | 由 `keyboard.json:869-1638` 枚举得出 |
| 矩阵≠物理行 | 底排右 Ctrl 用矩阵 `(3,14)`（物理在第 5 行 x=12,y=5）；右列四颗 `(1,16) PgUp`、`(2,16) PgDn`、`(0,14) Del`、`(0,15) Ins` 是编辑键区 | `keyboard.json:1602-1610`、`keyboard.json:1142-1150`、`keyboard.json:1279-1287`、`keyboard.json:997-1014` |
| 原始矩阵可读 | `raw_matrix[MATRIX_ROWS]` 是 `quantum/matrix.c` 的全局（`extern`），但 `quantum/matrix.h` 只暴露去抖后的 `matrix_get_row()` | `quantum/matrix.c:66`、`quantum/matrix.h:59` |

## 1.3 MCU、存储与构建

| 事实 | 值 | 依据 |
|---|---|---|
| MCU | `STM32F072`（Cortex-M0），QMK 按 `STM32F072xB` 链接 = **128 KB Flash / 16 KB RAM** | `keyboard.json:20`、`platforms/chibios/mcu_selection.mk:221-239`、`platforms/chibios/boards/GENERIC_STM32_F072XB/board/board.mk:2`（`ST_NUCLEO64_F072RB`） |
| EEPROM | STM32F0 emulated flash：`FEE_PAGE_SIZE 0x800`（2 KB）×`FEE_PAGE_COUNT 4`，`FEE_DENSITY_BYTES = 4×2048/2 = 4096 B` | `platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash_defs.h:28-34`、同文件 `:108`；驱动选择见 `builddefs/common_features.mk:211-217` |
| EECONFIG 头部 | `sizeof(eeprom_core_t)=36` + `EECONFIG_KB_DATA_SIZE 0` + `EECONFIG_USER_DATA_SIZE 8` = **44 B**；动态键图从 44 开始 | `quantum/eeconfig.h:32-56`、`:72-92`、`config.h:41` |
| 动态键图每层 | `MATRIX_ROWS×MATRIX_COLS×2 = 6×17×2 = 204 B`（宏区需 ≥100 B） | `quantum/dynamic_keymap.c:52-92` |
| 用户数据块 | 配置 `EECONFIG_USER_DATA_SIZE 8`，但 `user_config_t` 是 **9 字节**（含 `retain2`）→ `retain2` 永不入库 | `config.h:41`、`ansi.h:161-172` |
| 灯光驱动引脚 | 键灯 WS2812 走 `A7` + `PWMD3/DMA1_STREAM3`；键灯 CS `C6`、侧灯 CS `C9`、侧灯数据 `C8`、LED 升压 `C2` | `keyboard.json:865-867`、`config.h:26-29`、`config.h:46-55` |
| 无线 | UART1（SD1）`B6/B7`，**460800 bps**，带奇偶校验；NRF 唤醒 `B8`、复位 `B4`、测试 `B5` | `config.h:31-35`、`halconf.h:22-23`、`mcuconf.h:22-23`、`rf.c:653-668` |
| 拨档开关 | `DEV_MODE_PIN C0`（USB ↔ 2.4G）、`SYS_MODE_PIN C1`（Mac ↔ Win） | `config.h:20-21`、`ansi.c:261-330` |
| 功能开关 | `bootmagic / mousekey / extrakey / console / nkro / key_lock / rgb_matrix` 开；`command` 关 | `keyboard.json:10-19`；`features.* → *_ENABLE` 见 `lib/python/qmk/cli/generate/rules_mk.py:81-86` |
| 额外源文件 | `side.c rf.c sleep.c side_driver.c rf_driver.c`，并 `UART_DRIVER_REQUIRED = yes` | `rules.mk:1-2` |

## 1.4 层、档位与底排

| 事实 | 值 | 依据 |
|---|---|---|
| 原厂层表 | 0=Mac BASE、1=Mac Fn、2=Win BASE、3=Win Fn、4=侧灯层 | `keymaps/default/keymap.c:20-66` |
| 档位来源 | **硬件拨档**：Mac → `default_layer_set(1<<0)` 且 NKRO 关；Win → `default_layer_set(1<<2)` 且 NKRO 开 | `ansi.c:304-320`、`ansi.c:374-390` |
| 层数上限（QMK） | 32（需要 32 位层状态） | `quantum/action_layer.h:64-68` |
| 层数上限（本键盘当前） | `MAX_LAYER = DYNAMIC_KEYMAP_LAYER_COUNT = 12`（层 0-11 可寻址） | `config.h:39`、`quantum/action_layer.h:29` |
| 层宽（本键盘当前） | 12 ≤ 16 → **`LAYER_STATE_16BIT`**（`layer_state_t = uint16_t`），不是 32 位 | `quantum/action_layer.h:30-47` |
| EEPROM 可容纳动态层 | 44 + 204×N + 100 ≤ 4096 → **N ≤ 19**；N=16 时宏区 788 B，N=12 时 1604 B | `quantum/dynamic_keymap.c:52-92`、`platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash_defs.h:108` |
| 底排（物理，从左到右） | `Ctrl(5,0) Opt(5,1) Cmd(5,2) Space(5,6) Cmd(5,9) Fn(5,10) Ctrl(3,14) ←(5,13) ↓(5,14) →(5,15)`；Up 在 `(4,14)` | `keyboard.json:1544-1637` |
| Space 右侧非方向键 | **3 个**：`(5,9) Cmd`、`(5,10) Fn`、`(3,14) Ctrl` → 对应 README §3.2 的「3 键」行：Alt、Fn、Ctrl | `keyboard.json:1585-1610`、README §3.2 |
| 右 Alt 位 | **`(5,9)`**：Mac 档 `KC_RGUI`（右 Cmd）、Win 档 `KC_RALT`（右 Alt） | `keymaps/default/keymap.c:29`、`:47` |
| 左三键（随档不同） | Mac：`(5,0) LCTL`、`(5,1) LALT`、`(5,2) LGUI`；Win：`(5,0) LCTL`、`(5,1) LGUI`、`(5,2) LALT` | `keymaps/default/keymap.c:29`、`:47` |
| 方向键数量 | 4（`(5,13) (5,14) (5,15) (4,14)`）→ README 中「有方向键的键盘」分支适用 | `keyboard.json:1526-1543`、`:1611-1637` |
| 编辑键区 | `Ins(0,15) Del(0,14) Print(2,14) Home(1,15) End(2,15) PgUp(1,16) PgDn(2,16)` | `keyboard.json:997-1014`、`:1407-1415`、`:1535-1543`、`:1142-1150`、`:1279-1287` |
| F 区映射 | Mac BASE 第 0 行 = 亮度/媒体/Mac 专用键；Win BASE 第 0 行 = F1-F12；Mac 档 F1-F12 需按住 Fn（层 1） | `keymaps/default/keymap.c:24`、`:42`、`:33` |

## 1.5 Fn 键类型

- **QMK 软件 Fn**，不是硬件 Fn：Fn 键在 `(5,10)`，Mac BASE 写 `MO(1)`、Win BASE 写 `MO(3)`（`keymaps/default/keymap.c:29`、`:47`）。
- 原厂 Fn 层本身还带一层「侧灯层」：Fn 按住时按 `M(4,8)` → `MO(4)`（`keymaps/default/keymap.c:37`、`:55`）。
- 原厂 Fn 层键位清单见 **附录 A**（README §3.4 要求写进承接报告）。

## 1.6 灯光布局（三个灯区）

| 灯区 | 规模 | 驱动/位置 | 说明 | 依据 |
|---|---|---|---|---|
| 键灯（RGB Matrix） | **85 条 layout 条目 = 84 颗按键灯 + 1 条无矩阵坐标条目** | WS2812 `A7`，PWM+DMA；`max_brightness 128`、`val_steps 26`、`speed_steps 52` | 84 颗按键灯按 layout 顺序编号 0-83；第 85 条（索引 **84**）无 `matrix` 字段，且 `ansi.c` 每帧强制置黑 | `keyboard.json:53-61`、`:103-863`、`:860-862`、`ansi.c:703-713` |
| 侧灯（side strip） | **12 颗**（左 6 + 右 6） | `C8` 位操作 WS2812（关中断），`chSysLock` | 亮度 6 档（0/22/34/55/79/106，再 `>>2`）；动画 5 种（wave/mix/static/breath/off）；被电量/系统档位/大写/RF 指示复用 | `side.c:21-26`、`side.c:60-76`、`side_driver.c:68-105`、`side.c:839-873` |
| 状态提示（复用上面两区） | 电量条 = 右 6 侧灯；电量数字 = 键灯 20-29；大写 = 左 6 侧灯；RF = 左 6 侧灯 | — | 没有独立「指示灯」灯珠 | `side.c:604-637`、`side.c:555-584`、`side.c:297-309`、`side.c:508-550` |

## 1.7 无线、功耗与睡眠

| 事实 | 值 | 依据 |
|---|---|---|
| 链路 | USB / 2.4G / BLE 1-3；拨档 `C0` 选 USB↔RF，按键 `LNK_*` 选频道 | `ansi.h:111-115`、`ansi.c:261-330`、`ansi.c:467-541` |
| 报告上行 | 键盘 8 B / NKRO 16 B / 鼠标 5 B / 消费键 2 B / 系统键 2 B；逐报告同步 `uart_send_report`，每次 `wait_us(50+len*32)` | `rf.c:185-200`、`rf.c:158-181`、`rf.c:549-573`、`rf.c:597+` |
| 周期重发 | 每 50 ms 重发一次字节报告（NKRO 有活动才发） | `rf.c:132-152` |
| 强制 Boot 协议 | RF 路径每次键盘报告前 `keyboard_protocol = 1` | `rf_driver.c:45-53`、`rf.c:137` |
| 蓝牙切换语义 | 仅在**非 USB** 链路下生效；短按切频道，**长按 ≥3 s**（`RF_LONG_PRESS_DELAY 30 × 100 ms`）才重新配对；非 USB 链路下按下即 `break_all_key()` | `ansi.c:118-144`、`ansi.c:467-541`、`ansi.h:134`、`ansi.c:201-231` |
| 睡眠 | RF 模式 6 分钟无操作（`SLEEP_TIME_DELAY = 100×360` 个 10 ms tick）；USB suspend 约 1 s；睡眠时断 LED 电源 | `ansi.h:131`、`sleep.c:96-118`、`sleep.c:44-60` |
| 唤醒 | 有活动 → 重新握手、必要时 `usb_lld_wakeup_host` + `break_all_key` | `sleep.c:64-93` |
| 电量 | `rf_baterry` 由 RF 模块经 UART 上报；`BAT_SHOW` 保持显示、`BAT_NUM` 数字显示 | `ansi.c:675-687`、`side.c:555-591` |

## 1.8 其它外设

- **无**编码器、**无**显示屏、**无**扬声器/音频、**无**分体、**无** QWIIC；`features` 里也没有 `audio`/`encoder`/`split`（`keyboard.json:10-19`）。
- 有 `mousekey`（鼠标键码可用）、`key_lock`、`nkro`、`extrakey`、`console`（`console` 仅调试，`command` 关闭）。
- 键帽/轴：原厂 84 键；无额外宏键区。

---

# 第二章 承接清单（逐章逐节对照 README）

## 2.0 说明

- 判定与「本快照现状」按 §0.2 定义；「承接」只表示**能力**，不代表已实现（§0.3）。
- 未在表中逐条列出、但属于 README 明确排除项的内容统一见 R11。
- 关键物理位置与 LED 索引见 **§2.6（灯光落点）** 与 **§2.7（位置/LED 对照）**。

## 2.1 第一章（概述）

| # | README 章节与功能点 | 判定 | 依据（文件:行号） | 本快照现状 |
|---|---|---|---|---|
| R01 | §1.1 固件内实现、默认 Insert、`右 Alt+V` 开关 | 承接 | 全部逻辑可在固件内：层 0/2 即 BASE（`keymaps/default/keymap.c:23-47`）；自定义键码可用（`ansi.h:22-49`；`QK_KB` 余 8 个，见 §5 偏差 D14） | 未实现 |
| R02 | §1.2.1 八层职责：0-7 原厂+VIA，8-15 Vim/鼠标 | 部分承接 | 原厂只占 0-4（`keymaps/default/keymap.c:20-66`）；`DYNAMIC_KEYMAP_LAYER_COUNT 12`（`config.h:39`）→ `MAX_LAYER 12`（`quantum/action_layer.h:29`）；VIA 构建下层 12-15 经 `keycode_at_keymap_location` 返回 `KC_NO`（`quantum/dynamic_keymap.c:198-203`），等于**没有键图** | 部分实现 |
| R03 | §1.2.2 层序与互斥（`TO()`） | 承接 | 层判定取最高置位 bit；层号满足 15>14>13>12>8-11>3/1>0/2；`TO()`=`layer_move` 重写层位图（`quantum/action_layer.c:160-161`） | 未实现 |
| R04 | §1.2.3 构建配置：VIA=yes、`LAYER_STATE_32BIT`=yes、`DYNAMIC_KEYMAP_LAYER_COUNT`=8 | 部分承接 | VIA 只在 via keymap（`keymaps/via/rules.mk:1` → `builddefs/common_features.mk:627-628`）；DKL=12≠8（`config.h:39`）；层宽由 DKL 自动选为 16 位（`quantum/action_layer.h:30-47`），不是 32 位 | 部分实现 |
| R05 | §1.2.4 QMK 基础事实（单矩阵、双快照、层=最高位、`_kb→_user`、按下缓存层、不得 `STRICT_LAYER_RELEASE`） | 承接 | QMK 2024-08 树；按下缓存层（`quantum/keymap_common.c:200-203`）；`config.h` 未定义 `STRICT_LAYER_RELEASE`（`config.h:18-55`）；`process_record_kb` 先调 user（`ansi.c:445-448`） | 成立 |
| R06 | §1.4.1 切层时 count/g/操作符的处理 | 承接 | `layer_state_set_kb` 钩子可用（QMK 标准实现）；无额外阻塞 | 未实现 |
| R07 | §1.4.2 非目标键透传标记码 + 物理位置重识别 | 承接 | `keyrecord_t` 带 `event.key.row/col`；透传标记码只占 1 个自定义码 | 未实现 |
| R08 | §1.4.3 Esc 位统一约定 | 承接 | Esc 在 `(0,0)`；BASE 写原生 `KC_ESC`（`keymaps/default/keymap.c:24`、`:42`）；模式层可写 `VIM_ESC` | 未实现 |
| R09 | §1.4.4 层写法铁律（Fn 位 `VIM_FN`、修饰键位 `KC_TRNS`、层 15 全 `KC_NO`） | 承接 | BASE 修饰键位齐全：`LSFT(4,0)`、`RSFT(4,13)`、`LCTL(5,0)`、`RCTL(3,14)`、`LALT(5,1)/(5,2)`、`LGUI(5,2)/(5,1)`、`RGUI/RALT(5,9)`（`keymaps/default/keymap.c:24-29`、`:42-47`）；Fn 位 `(5,10)` 可写 `VIM_FN` | 未实现 |
| R10 | §1.5 默认状态与开关（默认开、`右 Alt+V`→NORMAL/BASE） | 承接 | 右 Alt 位 `(5,9)` 可全局拦截；`TO(8)` / `layer_move(BASE)` 可做 | 未实现 |
| R11 | §1.6 不提供的功能（文本对象、搜索、宏、分屏、替换、`.`、`>motion`、操作符后计数、可视扩展等） | 不承接 | README 明确不提供；本键盘无额外输入手段（无屏幕、无宏键），同样不做 | — |

## 2.2 第二章（Vim）

| # | README 章节与功能点 | 判定 | 依据（文件:行号） | 本快照现状 |
|---|---|---|---|---|
| R12 | §2.1.1 模式一览（Insert/Normal/Visual/VLINE/Mouse） | 部分承接 | Insert=BASE 0/2 已有；Normal/Visual/VLINE/MOUSE 需新建层 8/12/13/14，受 R02 的 12 层上限约束 | 未实现 |
| R13 | §2.1.2 Esc 判定（200 ms、3 s 宽限、Shift+Esc→`~`/`` ` ``、Ctrl/Alt/GUI+Esc） | 承接 | 物理 Esc `(0,0)`；左右 Shift `(4,0)`/`(4,13)` 可区分（影子可分左右）；32 位 timer 可用（`timer_read32`） | 未实现 |
| R14 | §2.1.3 Caps = Ctrl（两档 BASE；Caps Lock 不保留；原厂 Fn 层 Caps 不改） | 部分承接 | 需把 BASE 0/2 的 `(3,0)` 从 `KC_CAPS` 改成 `KC_LCTL`（`keymaps/default/keymap.c:27`、`:45`）；副作用：侧灯大写指示失效（`side.c:297-309`）；原厂 Fn 层 `(3,0)` 是透明（`keymaps/default/keymap.c:36`、`:54`），改 BASE 后会连带变 Ctrl → 必须显式写 `KC_CAPS` 才满足 §3.4 | 未实现 |
| R15 | §2.1.4 开关（右 Alt+V；关闭后仍是原厂键盘） | 承接 | 同 R10；`VIM_TOGGLE` 用 1 个 `QK_KB` 余量即可 | 未实现 |
| R16 | §2.1.5 灯光状态 8 色 | 部分承接 | 落点见 §2.6：只能用键灯（索引 0 = Esc），无独立状态灯；灯效关闭/宿主休眠时 basic indicators 不执行（`quantum/rgb_matrix/rgb_matrix.c:371-378`） | 未实现 |
| R17 | §2.1.5 用侧灯灯带做 8 色落点 | 不承接 | 12 颗侧灯被原厂动画/电量/系统档位/大写/RF 指示占满（`side.c:839-873`），且每 30 ms 被重写（`side.c:870-873`）；覆盖会丢原厂指示 | 不存在 |
| R18 | §2.2.1 Normal 层键位（h/j/k/l、w/b/e、0、i/a/o、p、u、s、x、d/c/y、1-9、g、`.`/`,`、BS、Space、`-`、`Shift+=`、`/`、Enter/Tab、Esc、Fn、修饰键、其它字母吞掉、F 区/媒体透传） | 承接 | 84 键含全部所需键（见 §2.7 对照表）；F 区/媒体键原厂已在 BASE/Fn 层映射（Mac BASE 行 0 是亮度/媒体、Win BASE 行 0 是 F1-F12，`keymaps/default/keymap.c:24`、`:42`）；透传语义按原厂 BASE 值即可 | 未实现 |
| R19 | §2.2.2 Shift 组合（D/C/Y、W/B/E、J、S、V、G、P、I/A/O、X、`$`、`^`、`=`、`.`/`,`、其它数字吞掉） | 承接 | 左右 Shift 存在；大写码可编译期区分；发键前清物理 Shift 可做（`clear_mods`） | 未实现 |
| R20 | §2.2.3 Ctrl 组合（f/b→PgDn/PgUp、Ctrl+数字 chord、Ctrl+Esc、其它透传、Ctrl+h/j/k/l） | 部分承接 | **本键盘有原生方向键** → `Ctrl+h/j/k/l` 适用「透传 BASE 值」分支；`Ctrl+f/b` 需先清 Ctrl 再发 PgDn/PgUp | 未实现 |
| R21 | §2.2.4 Alt / GUI 组合（普通键按 BASE 透传；右 Alt 例外） | 部分承接 | 右 Alt 位被 FUNCTION 占用（R38）；左 Alt 在 `(5,1)`（Mac）/`(5,2)`（Win），LGUI 反之（`keymaps/default/keymap.c:29`、`:47`） | 未实现 |
| R22 | §2.2.4 右 Alt 原生组合（RAlt+键） | 不承接 | 右 Alt 位 `(5,9)` 被 `layer_on(15)` 全局拦截、不产生 RAlt/RGui（README §3.1 自身要求）；需要 Option 组合用左 Alt | 设计决定 |
| R23 | §2.3 Visual 字符选（v 预选、h/j/k/l、w/e/b、0、`$`、`^`、G、gg、1-9、d/x/y/c/s/p、V、Shift+D/C、Esc、其它吞掉） | 承接 | 键位齐备：`v(4,5)`、`4(1,4)`、`6(1,6)`、`g(3,5)`、`0(1,10)`、`$=Shift+4`、`^=Shift+6`；Home/End/方向键可发 | 未实现 |
| R24 | §2.4 Visual-Line（V=Shift+v、整行选中、w/e→Shift+↓/↑、j/k、gg/G、行选动作） | 承接 | `V=Shift+v` 的物理键 `(4,5)` 存在；Home/End/Shift+方向可发；动作序列可实现 | 未实现 |
| R25 | §2.5 操作符 d/c/y（层 9/10/11、自叠 dd/cc/yy、目标 w/b/e/j/k/l/0/$/G/gg、计数在进入前） | 承接 | 层 9/10/11 可建；`$=Shift+4`、`G=Shift+g`、`gg` 物理位齐备（§2.7） | 未实现 |
| R26 | §2.6 计数（单数字 1-9、后按覆盖；`Ctrl+数字` 与 `右Alt+数字` 例外） | 承接 | 数字行 `(1,1)-(1,10)`；`Ctrl+数字` 可直接发宿主 chord；`右Alt+数字` 在层 15 映射 F 区（R45） | 未实现 |
| R27 | §2.7.1 插入入口 i/a/I/A/o/O（换行用 Shift+Enter） | 承接 | `Home/End/Shift+Enter` 均可发；`a`/`A` 的右移/行尾可实现 | 未实现 |
| R28 | §2.7.2 退出插入的光标补偿（非空插入补 1 个 Left；`a/A` 空插入补 Left） | 承接 | `KC_LEFT` 可发；计数插入同一路径 | 未实现 |
| R29 | §2.7.3 计数插入 3i/3o（录制 64 个字符键、溢出只插一遍） | 承接 | RAM 16 KB 足够（64×2 B 录制缓冲 + 逻辑）；`Shift+Enter`/`End`/`Home`/`Up` 可发 | 未实现 |
| R30 | §2.7.4 粘贴与寄存器类型（字符级/行级；`x/X` 不写剪贴板） | 承接 | `Ctrl+V/Ctrl+X/Ctrl+C` 可发；行级定位（`End,→` / `Home`）可实现 | 未实现 |
| R31 | §2.8.2 编辑（x X s S C D Y p P J u） | 承接 | `Delete/Backspace/Ctrl+Z` 可发；`J` 的 End+Space+Delete+← 可实现 | 未实现 |
| R32 | §2.8.4 行操作与多行选择（6dd 序列、Shift 按住、向上多行 dk 序列、D/C 带 count） | 承接 | `Home/Shift+Down/Shift+End/Shift+→/Ctrl+X` 均可发；Shift 可用「修饰按住」维持（README §5.8.7） | 未实现 |
| R33 | §2.8.5 缩进 `>>`/`<<`（固定 1 行、忽略 count、Tab/Shift+Tab） | 承接 | `.(4,10)`、`,(4,9)` 两个物理键存在（配 Shift 触发）；`Tab`/`Shift+Tab` 可发 | 未实现 |
| R34 | §2.9 g 前缀（gg→Ctrl+Home；无超时；Esc 清前缀只发 1 个 Esc） | 承接 | `Ctrl+Home/End` 可发；`g(3,5)` 存在 | 未实现 |
| R35 | §2.10.1 修饰影子（按解析后键码记录；Caps 按物理位置识别） | 承接 | 按键入口可按解析键码记录；Caps 物理位 `(3,0)` 可单独识别；BASE 修饰键位齐全 | 未实现 |
| R36 | §2.10.2 同 scan 兜底（读物理 raw matrix） | 部分承接 | `raw_matrix` 只是 `quantum/matrix.c:66` 的全局，`quantum/matrix.h` 无公共读取 API；去抖 2 ms 全局延迟（`keyboard.json:22`、`builddefs/common_features.mk:653`）→ 必须 extern + 封装可替换钩子 | 未实现 |
| R37 | §2.10.3 方向键归一化（KC_LEFT/h→VIM_H 等；有方向键的保留修饰） | 承接 | 归一化本身可实现（层把 h/j/k/l 映射成方向键）；**本键盘有原生方向键**，故 `Ctrl+h/j/k/l` 走「透传 BASE 值」分支（README §2.2.3），不冲突 | 未实现 |

## 2.3 第三章（Alt 层 / FUNCTION 15）

| # | README 章节与功能点 | 判定 | 依据（文件:行号） | 本快照现状 |
|---|---|---|---|---|
| R38 | §3.1 右 Alt 全局拦截（`layer_on(15)`、不产生 RAlt/RGui；Vim 关也成立） | 承接 | `(5,9)` 两档分别为 `KC_RGUI`（Mac）/`KC_RALT`（Win）（`keymaps/default/keymap.c:29`、`:47`）；按**物理位置**拦截比按键码稳（VIA 可改键） | 未实现 |
| R39 | §3.2 底排约定（Space 右侧 2/3/4 键；双档各写一套 BASE/FN） | 承接 | Space 右侧非方向键 3 个：`(5,9) Cmd`、`(5,10) Fn`、`(3,14) Ctrl`（`keyboard.json:1585-1610`）；两档 BASE 已各写一套（`keymaps/default/keymap.c:23-47`） | 已实现 |
| R40 | §3.3.1 FUNCTION 键位表（V、1-0→F1-F10、`-`/`=`→F11/F12、M、方向键→音量/亮度、Space→电量、Q/W/R/T→蓝牙/2.4G、其它吞） | 部分承接 | `F1-F12`、`KC_VOLD/VOLU/BRIU/BRID` 是标准 QMK 键码（`EXTRAKEY_ENABLE` 已开，`keyboard.json:13`），`BAT_SHOW`、`LNK_BLE1/2/3`、`LNK_RF` 是原厂自定义码（`ansi.h:22-49`）；但 `LNK_*` 在 USB 链路下是 no-op，短按切频道/长按 3 s 重配对（`ansi.c:467-541`、`ansi.c:118-144`）→ 与 README 的「直接切蓝牙 1/2/3、2.4G」有偏差；`M` 需新增 `VIM_MOUSE_ENTER` 码 | 部分实现 |
| R41 | §3.3.2 独占语义（除功能键外全 `KC_NO`；glue 显式处理 `KC_NO`） | 承接 | 层 15 可全写 `KC_NO`；glue 处理 `KC_NO` 属实现细节 | 未实现 |
| R42 | §3.3.3 边界（`右 Alt+V` 后层 15 被 `TO(8)` 清掉，松开 `layer_off` 空操作） | 承接 | `layer_move` 重写位图（`quantum/action_layer.c:160-161`）；松开时 `layer_off(15)` 对已清位为空操作 | 未实现 |
| R43 | §3.4 原厂 Fn 层完全保持原样（含 Caps 位、无线/媒体/电量/复位/侧灯/RGB） | 部分承接 | 层 1/3 原样保留（附录 A）；但 Fn 层带 `MO(4)` 侧灯层（`keymaps/default/keymap.c:37`、`:55`）；Caps 位是透明（`:36`、`:54`），若按 R14 改 BASE 会连带变 Ctrl → 需显式 `KC_CAPS`；VIM_FN 还要按 `default_layer` 选 1 或 3 | 部分实现 |
| R44 | §3.5 处理顺序（bootloader→右 Alt 拦截→VIM_FN→Fn 原生→Vim 逻辑） | 承接 | 拦截点可放 `process_record_user`（`ansi.c:445-448` 中 `process_record_kb` 先调 user），早于原厂 `LNK_*`/`BAT_*` 分支；Bootmagic 在启动期不经按键回调（`keyboard.json:11`、`readme.md:24`） | 未实现 |
| R45 | §3.6 F 区入口（右 Alt+数字/`-`/`=`；右 Shift+数字不发 F 区） | 承接 | 数字行 `(1,1)-(1,10)`、`-(1,11)`、`=(1,12)` 齐备（`keyboard.json:1015-1133`）；右 Shift+数字仍是宿主符号（`KC_1` 等不变） | 未实现 |

## 2.4 第四章（鼠标层 MOUSE 14）

| # | README 章节与功能点 | 判定 | 依据（文件:行号） | 本快照现状 |
|---|---|---|---|---|
| R46 | §4.1 进出（右 Alt+M、记录 `mouse_return_layer`、丢弃未完成命令） | 承接 | 层 14 可建；`mousekey` 已启用（`keyboard.json:12`）；进入/退出用 `layer_off(15)+TO(14)` / `layer_move(return)` 可实现 | 未实现 |
| R47 | §4.1 从 Visual/VLINE 进入并恢复选区模型 | 承接 | 选区模型可另存（RAM 足够）；层返回可实现 | 未实现 |
| R48 | §4.2 键位（h/j/k/l→指针、方向键按物理位置、`Shift+J/K` 滚轮、Space 按住=左键按住、Enter=右键、右 Alt+数字不退出） | 部分承接 | `MS_LEFT/DOWN/UP/RGHT`、`MS_BTN1/BTN2`、`MS_WHLD/WHLU` 均可用（`mousekey` 开）；Space 按住需 press/release 成对；滚轮需 Shift 影子 + 同 scan 补判；默认鼠标参数 `MOVE_DELTA 8 / INTERVAL 20 ms / WHEEL_DELTA 1 / WHEEL_INTERVAL 80 ms`（`quantum/mousekey.h:44`、`:58`、`:83-86`） | 未实现 |
| R49 | §4.3 滚轮（Shift 影子判定；MOUSE 层 J/K 解析成指针码再改滚轮；同 scan 补判） | 部分承接 | 同 R36 的 raw matrix 限制；改滚轮可在 glue 里替换键码实现 | 未实现 |
| R50 | §4.4 退出规则（Caps/Ctrl/Alt/GUI 按下退出并重识别；右 Alt 不退出；方向键不退出；其它任意键退出并重识别） | 部分承接 | Caps 改 Ctrl 后需按 Ctrl 处理并重识别；方向键需在「是否鼠标键」判定之前按物理位置映射（§4.2 要求） | 未实现 |

## 2.5 第五章（开发规范）

| # | README 章节与功能点 | 判定 | 依据（文件:行号） | 本快照现状 |
|---|---|---|---|---|
| R51 | §5.1 文档先行、写文件权限 | 承接 | 流程项；本报告即产物；未改源码 | 进行中 |
| R52 | §5.2 验收基线（`make all`、真机、持久目录、快照一致） | 部分承接 | 可编译 `default` 与 `via`；真机刷写需 USB DFU；本报告与后续目录均在 `qmk-build/`（非 `/tmp`）；本键盘的 `make all` 门禁与快照目录需按 §5.2 另建（当前 `qmk-build/.build` 是别的键盘产物） | 未开始 |
| R53 | §5.3 测试规则（TDD、帧感知、变异门禁） | 承接 | host frame 可 mock 矩阵/灯；本键盘无特殊外设阻碍 | 未开始 |
| R54 | §5.4 开发流程（并行 + 评审） | 承接 | 流程项 | 进行中 |
| R55 | §5.5 键码预算（250 键/命令、录制 64、选区 100、无线 9dd≈60 报告） | 部分承接 | 250 键可满足；无线路径逐报告同步发送且阻塞（`rf.c:549-573`、`:597+`），60 报告的实际耗时与丢包需真机验证 | 未验证 |
| R56 | §5.6 键盘承接报告 | 承接 | 本文件；交付时需与 keymap 同提交 | 完成 |
| R57 | §5.7 禁止使用 `/tmp` | 承接 | 本报告位于 `qmk-build/报告/` | 完成 |
| R58 | §5.8.1 成对发键、无队列、命令只在 press 执行、零周期钩子 | 部分承接 | QMK `register_code/unregister_code` 同步；但原厂侧灯 bit-bang 关中断（`side_driver.c:91-105`）、RF 同步发送、`LNK_*`/`DEV_RESET`/`MAC_SEARCH` 链路里的 `wait_ms`（`ansi.c:201-231`、`:460-464`、`:551-559`）→ 发键时序有固有抖动 | 未实现 |
| R59 | §5.8.2 发键前清修饰、单报告和弦 | 承接 | `clear_mods` + `register_code` 合并报告可做；归一化方向键保留 Ctrl/Alt/GUI 的例外也可做 | 未实现 |
| R60 | §5.8.3 消费栈（32 项上限、存物理位置、按下缓存层、透传重解析 2 层） | 承接 | RAM 16 KB 足够；固定表可实现；`STRICT_LAYER_RELEASE` 未开（R05） | 未实现 |
| R61 | §5.8.7 发键接口（单键/重复/和弦/序列/修饰按住/清恢复） | 承接 | 均可在 QMK 原语上封装 | 未实现 |
| R62 | §5.8.8 层号配置与两两不同（BASE/FN/侧灯/NORMAL/三操作符/VISUAL/VLINE/MOUSE/FUNCTION） | 承接 | BASE=0/2、FN=1/3、SIDE=4、Vim=8-15 可两两不同；本键盘有 Win 档，不需要哨兵 | 未实现 |
| R63 | §5.8.8 BASE/FN 按 `default_layer` 动态取 | 承接 | `default_layer_set(1<<0)`（Mac）/`(1<<2)`（Win）（`ansi.c:304-320`、`:374-390`） | 未实现 |
| R64 | §5.8.8 适配前确认：EEPROM 容量、VIA 与 `LAYER_STATE_32BIT` 兼容、8-15 层为空 | 部分承接 | EEPROM 4096 B：DKL=16 时占 3308 B、宏区 788 B（够）；但 VIA 使层宽自动 16 位、且 8-15 在 VIA 构建走 EEPROM（R04、D3）；原厂 8-15 层确实为空（只有 0-4） | 待裁决 |
| R65 | §5.8.8 鼠标 Shift 滚轮不走层、方向键按物理位置、Space 按住、运行期状态 | 承接 | 均在 glue 内可实现；运行期状态不落 EEPROM（RAM 足够） | 未实现 |

## 2.6 灯光落点（§2.1.5 的 8 色）

**结论：8 色状态灯只用键灯，主落点 = LED 索引 0（Esc，矩阵 `(0,0)`）。**

### 2.6.1 8 色落点表

| 状态 | 颜色 | LED 索引 | 矩阵位置 | 基色 RGB（v=255 基准） | 备注 |
|---|---|---|---|---|---|
| Insert | 绿 | **0** | `(0,0)` | `(0,255,0)` | 开机默认即绿灯 |
| Insert + 3 s 宽限窗内 | 橙（强制覆盖） | **0** | `(0,0)` | `(255,128,0)` | 只由「Normal 空闲 Esc 回 Insert」开启 |
| Normal（空闲） | 蓝 | **0** | `(0,0)` | `(0,0,255)` | — |
| Normal + 已按数字（pending） | 黄 | **0** | `(0,0)` | `(255,255,0)` | 不覆盖 Visual/VLINE（README §2.1.5） |
| Visual（字符选） | 紫 | **0** | `(0,0)` | `(160,0,255)` | — |
| Visual-Line（行选） | 洋红 | **0** | `(0,0)` | `(255,0,255)` | — |
| 鼠标模式 | 青 | **0** | `(0,0)` | `(0,255,255)` | — |
| Vim 关闭 | 红 | **0** | `(0,0)` | `(255,0,0)` | — |

### 2.6.2 落点与亮度规则（实现约束）

1. **LED 索引 0 = Esc**：`keyboard.json:104-112` 是 layout 第 0 条（`matrix (0,0)`），由 `keyboard.json:103-863` 顺序编号得出，`ansi.c:711` 只强制灭 `RGB_MATRIX_LED_COUNT-1`（= 84），不影响 0。
2. **不得用 LED 84**：它是第 85 条无矩阵坐标条目（`keyboard.json:860-862`），`ansi.c:711` 每帧置黑。
3. **亮度**：`rgb_matrix_set_color` 是原始 PWM 值，不乘全局亮度（`quantum/rgb_matrix/rgb_matrix.c:146-148`；WS2812 驱动直写 `rgb_matrix_drivers.c:160`）。因此实现必须自己缩放：
   - `实际 = 基色 × rgb_matrix_get_val() / 255`；
   - `rgb_matrix_get_val()` 返回 `hsv.v`，上限 `RGB_MATRIX_MAXIMUM_BRIGHTNESS = 128`（`keyboard.json:59`、`quantum/rgb_matrix/rgb_matrix.c:576`、`:597`）；
   - 原厂默认 `v = 128 - 26×2 = 76`（`ansi.c:426`、`ansi.c:761`），即默认亮度约 30%；状态灯与原厂默认同亮度，不刺眼也不熄。
4. **执行位置**：在 keymap 的 `rgb_matrix_indicators_user()` 里画即可——`ansi.c:703-707` 的 `rgb_matrix_indicators_kb()` 会先调用 user，再画电量数字（LED 20-29）并灭 LED 84；basic indicators 在 effect 渲染完成后调用（`quantum/rgb_matrix/rgb_matrix.c:371-378`），因此能盖住灯效。
5. **已知限制**：`RGB_MATRIX_SLEEP`（`config.h:44`）与「灯效关闭（effect=0）」时 basic indicators 不执行 → 状态灯会灭；若要求「灯效全关仍亮」，只能绕过 RGB Matrix 直接驱动 LED，**不建议**（与原厂灯效/睡眠冲突）。
6. **不采用侧灯**：12 颗侧灯被原厂动画 + 电量 + 系统档位 + 大写 + RF 指示占用（`side.c:839-873`），且每 30 ms 重写一次（`side.c:870`）；状态色若写侧灯会把原厂提示盖掉，故不采用。

## 2.7 关键物理位置与 LED 索引对照

> 用途：Normal/Visual/操作符/Alt 层实际要按的键，以及状态灯/电量灯占用的 LED。
> 「矩阵」列是 `keyboard.json` 的 `matrix`；「LED」列是 `rgb_matrix.layout` 的条目序号（0-83 为按键灯，84 为无坐标条目）。

| 键 | 矩阵 | LED | 用途 |
|---|---|---|---|
| Esc | `(0,0)` | **0** | `VIM_ESC`；8 色状态灯主落点 |
| Caps | `(3,0)` | 59 | §2.1.3 改为左 Ctrl |
| Fn | `(5,10)` | 78 | `VIM_FN` / 原厂 `MO(1)`/`MO(3)` |
| 右 Alt 位（Cmd 标印） | `(5,9)` | 79 | FUNCTION(15) 入口 |
| Space | `(5,6)` | 80 | Normal 右移；MOUSE 左键按住 |
| 左 Shift / 右 Shift | `(4,0)` / `(4,13)` | 60 / 71 | Shift 影子（分左右） |
| 左 Ctrl / 右 Ctrl | `(5,0)` / `(3,14)` | 83 / 77 | 修饰影子 |
| 左 Alt（Mac）/ 左 GUI（Win） | `(5,1)` | 82 | Alt/GUI 组合 |
| 左 GUI（Mac）/ 左 Alt（Win） | `(5,2)` | 81 | GUI/Alt 组合 |
| ← ↓ → | `(5,13)` `(5,14)` `(5,15)` | 76 / 75 / 74 | 归一化/鼠标方向 |
| ↑ | `(4,14)` | 72 | 同上 |
| Home / End | `(1,15)` / `(2,15)` | 46 / 73 | 行首/行尾 |
| PgUp / PgDn | `(1,16)` / `(2,16)` | 16 / 45 | Ctrl+f/b |
| Ins / Del / Print | `(0,15)` / `(0,14)` / `(2,14)` | 14 / 15 / 13 | 透传 |
| 数字 `1`..`0` | `(1,1)`..`(1,10)` | 29..20 | 计数 / F 区（层 15） |
| `-` / `=` | `(1,11)` / `(1,12)` | 19 / 18 | F11/F12；`Shift+=` 下一行行首 |
| Backspace | `(1,13)` | 17 | Normal 左移 |
| Tab / Enter | `(2,0)` / `(3,13)` | 31 / 47 | 透传；缩进 |
| `g` / `j` / `k` / `v` | `(3,5)` / `(3,7)` / `(3,8)` / `(4,5)` | 54 / 52 / 51 / 64 | 前缀/移动/可视 |
| `4` / `6` | `(1,4)` / `(1,6)` | 26 / 24 | `$` / `^` |
| `,` / `.` / `/` | `(4,9)` / `(4,10)` / `(4,11)` | 68 / 69 / 70 | 缩进/行首查找 |
| `M` | `(4,8)` | 67 | 鼠标入口 |
| `Q` `W` `R` `T` | `(2,1)` `(2,2)` `(2,4)` `(2,5)` | 32 / 33 / 35 / 36 | 蓝牙 1/2/3、2.4G |

---

# 第三章 硬件差异（README 假设 vs 本键盘实际）

| # | README 假设 | 本键盘实际 | 依据 | 影响/处理 |
|---|---|---|---|---|
| H1 | 有「右 Alt」物理键 | 右 Alt 位是标印 **Cmd** 的键 `(5,9)`：Mac 档 `KC_RGUI`、Win 档 `KC_RALT` | `keyboard.json:1585-1592`、`keymaps/default/keymap.c:29`、`:47` | 符合 §3.2「Alt 位是逻辑位置」；右 Alt 原生组合不可用（R22） |
| H2 | Space 右侧非方向键按 2/3/4 键统计 | 3 键：Cmd/Fn/Ctrl | `keyboard.json:1574-1610` | 按「3 键」行写：Alt、Fn、Ctrl |
| H3 | `DYNAMIC_KEYMAP_LAYER_COUNT=8` + `LAYER_STATE_32BIT` | 当前 DKL=12，层宽自动 16 位（`MAX_LAYER=12`） | `config.h:39`、`quantum/action_layer.h:29-47` | 见 D1/D2；VIA 构建下层 12-15 无键图（`KC_NO`），8-15 静态隔离不成立 |
| H4 | 原厂静态 keymap 的 8-15 层为空，可直接放静态 Vim 层 | 0-4 有内容，5-15 为空 | `keymaps/default/keymap.c:20-66` | 8-15 确实空；但 VIA 构建下它们走 EEPROM 而非静态（D3） |
| H5 | 原厂 Fn 层可整体保持原样 | Fn 层含 `MO(4)` 侧灯层；Caps 位是透明 | `keymaps/default/keymap.c:37`、`:55`、`:36`、`:54` | VIM_FN 必须保留 `MO(4)` 路径；Caps 需显式写 `KC_CAPS` |
| H6 | 有独立状态灯/灯带用于 2.1.5 | 84 颗键灯 + 12 颗侧灯；无独立状态灯；第 85 颗无坐标且恒灭 | `keyboard.json:103-863`、`:860-862`、`ansi.c:711` | 2.1.5 落点用键灯（§2.6）；侧灯不可用（R17） |
| H7 | 0-7 层由原厂 + VIA 使用 | 原厂只用 0-4：0/2=BASE、1/3=Fn、4=侧灯 | `keymaps/default/keymap.c:20-66` | 5-7 空闲，可留给实现缓冲；8-15 需新增 |
| H8 | 无线键盘需验证 9dd≈60 报告的洪峰 | 2.4G/BT 走 460800 UART，逐报告同步发送，每报告 `wait_us(50+len*32)` | `rf.c:549-573`、`:597+`、`:185-200` | 见 V03/V04；无线连发需实测 |
| H9 | Shift+Esc 需区分左右 Shift | 左右 Shift 都在：`(4,0)`/`(4,13)` | `keyboard.json:1416-1425`、`:1516-1525` | 可做 `~`/`` ` `` 区分 |
| H10 | 「有方向键的键盘」Ctrl+h/j/k/l 透传 BASE | 有 4 个原生方向键 | `keyboard.json:1526-1543`、`:1611-1637` | 适用透传分支（R20/R37） |
| H11 | 零周期钩子、发键时序不受干扰 | housekeeping 已在跑 RF/侧灯/睡眠；侧灯 bit-bang 关中断约 12×3 字节×位时间≈数百 µs/30 ms | `ansi.c:729-744`、`side_driver.c:91-105`、`side.c:870` | 发键时序有抖动，Vim 判定用 32 位 timer 不受影响 |
| H12 | 蓝牙键可直接切换 | `LNK_*` 在 USB 链路下 no-op；短按切频道、长按 3 s 重配对 | `ansi.c:458-541`、`ansi.c:118-144` | 与 §3.3.1 有偏差（D7） |
| H13 | 电池/系统/RF 指示可与 Vim 状态共存 | 电量条占右 6 侧灯；电量数字占键灯 20-29；大写/RF 占左 6 侧灯 | `side.c:604-637`、`:555-584`、`:297-309`、`:508-550` | 状态灯选 LED 0 不冲突；注意别选到 20-29 |
| H14 | 需要 `Esc` 单键 | Esc 在 `(0,0)`，同时是 Bootmagic 复位键 | `keyboard.json:11`、`keyboard.json:872-879`、`readme.md:24` | 开机时长按 Esc 会进 DFU；运行期不影响 Vim Esc 判定 |

---

# 第四章 未验证项（清单 + 怎么验）

> 本快照没有任何 Vim 代码，下列均为「实现后必须真机确认」的项；同时列出原厂底座相关的未验证点。

| # | 未验证项 | 为什么未验证 | 怎么验 |
|---|---|---|---|
| V01 | 8 色状态灯实机可见性/颜色/亮度 | 未实现；仅按 §2.6 设计了落点 | 烧录后在 8 个状态逐一切换，暗室拍照比对；确认动画不覆盖 LED 0；确认 `rgb_matrix_get_val()` 缩放后不刺眼 |
| V02 | 灯效关闭（effect=0）/宿主休眠时状态灯行为 | 依赖 `rgb_matrix_indicators` 的调用条件（`quantum/rgb_matrix/rgb_matrix.c:371-378`） | 关闭灯效、合盖/休眠后观察；确认是否接受「状态灯灭」 |
| V03 | 无线连发 60 报告（`6dd`）是否丢报告/卡顿 | 需真实 RF 模块与接收器 | 2.4G 与 BT 下用 keylogger/逻辑分析仪抓宿主收到的键序列，与 USB 对比；记录总耗时与丢包 |
| V04 | 单条 250 键命令在无线的总耗时 | 受 `uart_send_report` 阻塞（`rf.c:549-573`）影响 | 用计时器在固件里打点（console 开）或逻辑分析仪测 UART 帧间隔；超 250 键上限时验证「同向移动不再扩展」 |
| V05 | 同 scan 修饰判定（Shift 与 j 同 scan） | `raw_matrix` 需 extern（`quantum/matrix.c:66`），无公共 API | 用 `dprintf` 打印 `raw_matrix` 与影子；或用逻辑分析仪构造 <2 ms 的 Shift+j；验证 `dd`/`Shift+J/K` 不误判 |
| V06 | VIA 层隔离与 EEPROM 迁移 | DKL 改动后 EEPROM 布局变化；当前 VIA 显示 12 层（5-11 为空、8-11 可编辑） | 改 DKL 后：VIA 显示的层数；改 0-7 层是否影响 8-15；旧 12 层 EEPROM 升级到 16 层后是否残留脏数据（必要时 `eeconfig_init`/清 EEPROM） |
| V07 | 睡眠唤醒后的首键、层状态、状态灯 | `sleep.c` 在睡眠时断 LED 电源并重握手 | RF 模式静置 6 分钟（`ansi.h:131`）后按键；USB suspend 后唤醒；确认层/模式/灯正确 |
| V08 | Caps=Ctrl 后侧灯大写指示失效 | 侧灯指示依赖 `host_keyboard_led_state().caps_lock`（`side.c:299`） | 改键后按 Caps，确认左 6 侧灯不再变青；确认 macOS/Windows 下 Ctrl 语义正确 |
| V09 | 右 Alt 拦截后 macOS 右 Cmd 组合不可用 | 设计使然（§3.1） | macOS 下按右 Cmd+Q 等，确认无响应；改用左 Option 验证正常 |
| V10 | VIM_FN 临时切换与原厂 Fn 的交互 | 原厂 Fn 层含 `MO(4)` 与透明 Caps | 按住 Fn 逐个试附录 A 的键（含 Fn+M 侧灯层）；Fn 按住时关闭 Vim 的边界；松开顺序不同（先松 Fn / 先松其它键） |
| V11 | 鼠标指针/滚轮默认速度手感 | 未配置 `MOUSEKEY_*`，用默认值（`quantum/mousekey.h:44`、`:58`、`:83-86`） | 真机拖选/滚轮；必要时调 `MOUSEKEY_MOVE_DELTA/INTERVAL/WHEEL_*` |
| V12 | NKRO 档位差异（Mac 6KRO / Win NKRO） | `keymap_config.nkro` 随档切换（`ansi.c:309`、`:317`） | 两档分别同时按 6+ 键，用 keylogger 看报告；确认 Vim 多键按住不丢键 |
| V13 | Bootmagic (0,0) Esc 与 Vim Esc 判定 | 开机长按 vs 运行期短按 | 插线时长按 Esc 进 DFU；正常运行时短按 Esc 走 Vim 判定；确认不串 |
| V14 | `EECONFIG_USER_DATA_SIZE 8` < `sizeof(user_config_t)=9` | 原厂小 bug（`config.h:41`、`ansi.h:161-172`） | 改侧灯设置后重启，确认 `retain2` 未持久化不影响功能（`retain2` 当前未使用） |
| V15 | 第 85 颗 LED 物理是否存在/位置 | JSON 有 1 条无坐标条目（`keyboard.json:860-862`） | 拆机观察或点亮测试；确认 `ansi.c:711` 恒灭它没有副作用 |
| V16 | 层 4（侧灯层）与 Vim 层共存 | Fn+M 进层 4，松开 Fn 的层状态需确认 | 真机按 Fn+M、改侧灯、松开 Fn；确认回到模式层而非 BASE |

---

# 第五章 已知偏差（README 说 A、本键盘做成 B）

| # | README 说法 | 本键盘实际 | 依据 | 处理建议 |
|---|---|---|---|---|
| D1 | §1.2.3 `DYNAMIC_KEYMAP_LAYER_COUNT = 8` | `12`，`MAX_LAYER=12`；VIA 构建下层 12-15 取不到键图（`KC_NO`）；且 VIA 会显示 12 层，第 5-11 层为空（`KC_TRNS`），8-11 可被 VIA 编辑 | `config.h:39`、`quantum/action_layer.h:29`、`quantum/dynamic_keymap.c:153-160`、`:198-203`、`quantum/keymap_introspection.c:34-40` | 若要 8-15 层，DKL 必须 ≥16；建议 16（见 D2/D3 的裁决） |
| D2 | §1.2.3 `LAYER_STATE_32BIT = yes` | DKL=12 → 自动 `LAYER_STATE_16BIT`（16 位层状态） | `quantum/action_layer.h:29-47` | 16 位可覆盖 0-15 层，够用；若要 32 位，DKL 需 >16（EEPROM 允许 17-19 层） |
| D3 | §1.2.3 动态键图只管 0-7，8-15 静态隔离 | VIA 构建下 `keycode_at_keymap_location` 对所有 `< DKL` 的层读 EEPROM；层 ≥DKL 返回 `KC_NO` | `quantum/dynamic_keymap.c:198-203`、`quantum/keymap_introspection.c:41` | 需覆盖 weak `keycode_at_keymap_location()`：层 ≥8 回落到静态 keymap；并把 DKL 保持 ≥16 |
| D4 | §2.1.3 Caps 两档 BASE 都是左 Ctrl | BASE 0/2 的 `(3,0)` 仍是 `KC_CAPS` | `keymaps/default/keymap.c:27`、`:45` | 改成 `KC_LCTL`；注意 VIA 用户可能改回 |
| D5 | §3.4 原厂 Fn 层 Caps 位保持原厂 | Fn 层 `(3,0)` 是 `KC_TRNS`（透明），BASE 改 Ctrl 后会连带变 Ctrl | `keymaps/default/keymap.c:36`、`:54` | 在层 1/3 显式写 `KC_CAPS` |
| D6 | §3.2「Alt 位是逻辑位置」 | 物理键印 **Cmd**，Mac=RCmd / Win=RAlt | `keyboard.json:1585-1592`、`keymaps/default/keymap.c:29`、`:47` | 文档中统一称「右 Alt 位（Cmd 键）」 |
| D7 | §3.3.1 Q/W/R/T 直接切蓝牙 1/2/3 + 2.4G | `LNK_*` 在 USB 链路下 no-op；按下 `break_all_key()`；短按切频道、长按 3 s 重配对 | `ansi.c:458-541`、`ansi.c:118-144`、`ansi.h:134` | FUNCTION 层照 README 映射；行为差异写入 keymap 注释与用户说明 |
| D8 | §5.8.1 命令只在 press 执行、无阻塞 | `LNK_*`/`DEV_RESET` 按下即 `break_all_key()`（内部多次 `wait_ms(10)`）；`MAC_SEARCH` 有 `wait_ms(50)` | `ansi.c:201-231`、`:460-464`、`:657-664`、`:551-559` | Vim 发键路径避免走这些原厂分支；必要时把阻塞操作移到 housekeeping/deferred |
| D9 | §2.1.5 有明确灯光落点 | 无独立状态灯；85 条 LED 条目里第 85 条无坐标且恒灭；侧灯被原厂占用 | `keyboard.json:860-862`、`ansi.c:711`、`side.c:839-873` | 用 LED 0（§2.6）；不要用侧灯/84 |
| D10 | §2.1.5 8 色始终可见 | effect=0 或 `RGB_MATRIX_SLEEP` 时 basic indicators 不执行 | `quantum/rgb_matrix/rgb_matrix.c:371-378`、`config.h:44` | 接受「灯效关闭时无状态灯」；或在用户文档写明 |
| D11 | 无线/有线报告语义一致 | RF 路径每次键盘报告前 `keyboard_protocol = 1`（强制 Boot 协议） | `rf_driver.c:45-53`、`rf.c:137` | 无线下 NKRO 走独立 bit report（`rf.c:196-200`），验证 6 键以上同时按 |
| D12 | default 与 via 键图一致 | via 版删掉了 Fn 层的 `RGB_TEST` 与 `BAT_NUM` | `keymaps/via/keymap.c:37`、`:55` 对比 `keymaps/default/keymap.c:37`、`:55` | 交付前统一两份 keymap，或在 VIA JSON 里补齐自定义码 |
| D13 | §5.8.8 运行期状态不落配置 | `EECONFIG_USER_DATA_SIZE 8` 小于 `user_config_t` 9 字节 | `config.h:41`、`ansi.h:161-172` | 与 Vim 无关；如需存侧灯新字段应同时改大小 |
| D14 | 自定义键码够用 | `QK_KB_0..QK_KB_23` 已被原厂占 24 个，仅剩 8 个（`QK_KB_24..31`） | `ansi.h:22-49`、`quantum/keycodes.h:748`、`:779` | Vim 专用码改用 `QK_USER_0..31`（`quantum/keycodes.h:780`），或按「标记码 + 物理位置」编码 |
| D15 | 影子即可判定修饰 | 去抖 2 ms 全局延迟（`sym_defer_g`），同 scan 时影子与 `get_mods()` 都可能滞后 | `keyboard.json:22`、`builddefs/common_features.mk:653`、`quantum/matrix.c:66` | 按 §2.10.2 读 `raw_matrix` 补判；封装成可替换钩子 |
| D16 | 键盘逻辑不受 Bootmagic 影响 | (0,0)=Esc 是 Bootmagic 复位键 | `keyboard.json:11`、`readme.md:24` | 无冲突（启动期），但在用户文档说明「开机长按 Esc 会进 DFU」 |

---

# 第六章 统计与结论

## 6.1 统计

| 判定 | 数量 | 编号 |
|---|---|---|
| **承接** | **45** | R01 R03 R05 R06 R07 R08 R09 R10 R13 R15 R18 R19 R23 R24 R25 R26 R27 R28 R29 R30 R31 R32 R33 R34 R35 R37 R38 R39 R41 R42 R44 R45 R46 R47 R51 R53 R54 R56 R57 R59 R60 R61 R62 R63 R65 |
| **部分承接** | **17** | R02 R04 R12 R14 R16 R20 R21 R36 R40 R43 R48 R49 R50 R52 R55 R58 R64 |
| **不承接** | **3** | R11 R17 R22 |
| 合计 | **65** | — |

**一句话统计：承接 45 项 / 部分承接 17 项 / 不承接 3 项（共 65 项）。**

另：**本快照 Vim 功能已实现 0 项**（原厂端口无 8-15 层、无 `VIM_*` 码）；原厂底座已实现项为 R39（底排）、R43 部分（原厂 Fn 层）。

## 6.2 结论

1. **硬件层没有阻塞项**：84 键、6×17 矩阵、原生方向键、左右 Shift、右 Alt 位、QMK 软件 Fn、键灯 + 侧灯、mousekey、EEPROM 4 KB——README 第 2-4 章的功能在本键盘上都具备承接条件；唯一受限的是**灯光落点**（无独立状态灯、侧灯被原厂占用，只能用键灯 LED 0）。
2. **三个必须先裁决的规格冲突**（否则实现无法收敛）：
   - **D1/D2/D3 层数**：README 的「DKL=8 + 32 位层状态 + 8-15 静态隔离」在本 QMK 版本无法直接成立（DKL 决定 `MAX_LAYER` 与层宽；层 ≥DKL 在 VIA 构建下返回 `KC_NO`）。本键盘可行方案是 **DKL=16**（16 位层状态，刚好 0-15 层，EEPROM 3308 B + 宏 788 B）并覆盖 `keycode_at_keymap_location` 让 8-15 回落到静态 keymap；若必须 32 位，则 DKL=17（EEPROM 3512 B + 宏 584 B，VIA 多出第 16 层）。当前 **DKL=12 时层 12-15 在 VIA 构建下取不到键图**，是必须修的第一项。
   - **D4/D5 Caps**：两档 BASE 改写 Ctrl 时，必须同时在原厂 Fn 层 `(3,0)` 显式写 `KC_CAPS`，否则违反 §3.4。
   - **D7 蓝牙键**：`LNK_*` 的「USB 下 no-op + 长按 3 s 重配对 + 按下清报告」与 §3.3.1 的直觉语义不同，需在规格层确认是否接受。
3. **报告状态**：本报告是承接评估（§5.4 第 0 步）；交付前需按 §5.6 用真机把每条「承接」验证为「已实现且验证过」，并把第四章的 V01-V16 清空。

---

# 附录 A 原厂 Fn 层逐键清单（README §3.4 要求）

> 只列非透明（`KC_TRNS`/`_______`）的键；其余键落回 BASE。层 4 = 侧灯层（Fn+M 进入）。
> 依据：`keymaps/default/keymap.c:32-38`（Mac Fn）、`:50-56`（Win Fn）、`:59-65`（侧灯层）。
> 注意：`keymaps/via/keymap.c` 的对应层删掉了 `RGB_TEST` 与 `BAT_NUM`（D12）。

| 物理键 | 矩阵 | Mac Fn（层 1） | Win Fn（层 3） | 侧灯层（层 4） |
|---|---|---|---|---|
| F1 | `(0,1)` | `KC_F1` | `KC_BRID` | — |
| F2 | `(0,2)` | `KC_F2` | `KC_BRIU` | — |
| F3 | `(0,3)` | `KC_F3` | — | — |
| F4 | `(0,4)` | `KC_F4` | — | — |
| F5 | `(0,5)` | `KC_F5` | — | — |
| F6 | `(0,6)` | `KC_F6` | — | — |
| F7 | `(0,7)` | `KC_F7` | `KC_MPRV` | — |
| F8 | `(0,8)` | `KC_F8` | `KC_MPLY` | — |
| F9 | `(0,9)` | `KC_F9` | `KC_MNXT` | — |
| F10 | `(0,10)` | `KC_F10` | `KC_MUTE` | — |
| F11 | `(0,11)` | `KC_F11` | `KC_VOLD` | — |
| F12 | `(0,12)` | `KC_F12` | `KC_VOLU` | — |
| Print | `(2,14)` | `MAC_PRT` | — | — |
| `1` | `(1,1)` | `LNK_BLE1` | `LNK_BLE1` | — |
| `2` | `(1,2)` | `LNK_BLE2` | `LNK_BLE2` | — |
| `3` | `(1,3)` | `LNK_BLE3` | `LNK_BLE3` | — |
| `4` | `(1,4)` | `LNK_RF` | `LNK_RF` | — |
| `[` | `(2,11)` | `DEV_RESET` | `DEV_RESET` | — |
| `]` | `(2,12)` | `SLEEP_MODE` | `SLEEP_MODE` | — |
| `\` | `(2,13)` | `BAT_SHOW` | `BAT_SHOW` | — |
| `C` | `(4,4)` | `RGB_TEST` | `RGB_TEST` | — |
| `B` | `(4,6)` | `BAT_NUM` | `BAT_NUM` | — |
| `M` | `(4,8)` | `MO(4)` | `MO(4)` | 透明（落到层 1/3 的 `MO(4)`，保持侧灯层） |
| `<` | `(4,9)` | `RGB_SPD` | `RGB_SPD` | `SIDE_SPD` |
| `>` | `(4,10)` | `RGB_SPI` | `RGB_SPI` | `SIDE_SPI` |
| `↑` | `(4,14)` | `RGB_VAI` | `RGB_VAI` | `SIDE_VAI` |
| `Fn` | `(5,10)` | `MO(1)` | `MO(3)` | `MO(4)` |
| `←` | `(5,13)` | `RGB_MOD` | `RGB_MOD` | `SIDE_MOD` |
| `↓` | `(5,14)` | `RGB_VAD` | `RGB_VAD` | `SIDE_VAD` |
| `→` | `(5,15)` | `RGB_HUI` | `RGB_HUI` | `SIDE_HUI` |

补充：层 4 的 `M(4,8)` 是透明（`keymaps/default/keymap.c:64` 第 7 项为 `_______`），因此按住 M 时仍由层 1/3 的 `MO(4)` 保持侧灯层；`Fn(5,10)` 在层 4 写 `MO(4)`（自保持）。

---

# 附录 B 84 键 LED 索引表

> 由 `keyboard.json:103-863` 的 `rgb_matrix.layout` 顺序枚举得出（条目序号 = LED 索引）；第 85 条无 `matrix`，索引 84，`ansi.c:711` 恒灭。
> 底排与数字行的 LED 链是反向的（例如左 Ctrl=83、右 Ctrl=77；`~`=30、`0`=20），实现时不要假设「索引=物理行序」。

| 物理行 | 键 = LED 索引 |
|---|---|
| 第 0 行 | Esc=0、F1=1、F2=2、F3=3、F4=4、F5=5、F6=6、F7=7、F8=8、F9=9、F10=10、F11=11、F12=12、Print=13、Ins=14、Del=15 |
| 第 1 行 | `~`=30、`1`=29、`2`=28、`3`=27、`4`=26、`5`=25、`6`=24、`7`=23、`8`=22、`9`=21、`0`=20、`-`=19、`=`=18、Backsp=17、PgUp=16 |
| 第 2 行 | Tab=31、Q=32、W=33、E=34、R=35、T=36、Y=37、U=38、I=39、O=40、P=41、`[`=42、`]`=43、`\`=44、PgDn=45 |
| 第 3 行 | Caps=59、A=58、S=57、D=56、F=55、G=54、H=53、J=52、K=51、L=50、`;`=49、`'`=48、Enter=47、Home=46 |
| 第 4 行 | LShift=60、Z=61、X=62、C=63、V=64、B=65、N=66、M=67、`,`=68、`.`=69、`/`=70、RShift=71、↑=72、End=73 |
| 第 5 行 | →=74、↓=75、←=76、RCtrl=77、Fn=78、右 Alt 位=79、Space=80、左 Cmd=81、左 Opt=82、左 Ctrl=83 |

（第 5 行按 LED 索引从右到左排列，便于对照 LED 链方向。）

---

# 附录 C 引用清单（便于复核）

| 事实类别 | 主要引用 |
|---|---|
| 键盘身份/矩阵/特性 | `keyboard.json:2-51`、`:869-1638`、`:1641-1644`、`readme.md:3`、`:24` |
| 键灯/侧灯/亮度 | `keyboard.json:53-61`、`:103-863`、`:860-862`、`ansi.c:703-713`、`side.c:21-26`、`:60-76`、`:839-873`、`side_driver.c:68-105` |
| 原厂层表/Fn/底排 | `keymaps/default/keymap.c:20-66`、`keymaps/via/keymap.c:20-66`、`keymaps/via/rules.mk:1` |
| 无线/睡眠/电量 | `ansi.c:118-144`、`:201-231`、`:261-330`、`:445-700`、`rf.c:132-200`、`:549-668`、`rf_driver.c:32-53`、`sleep.c:30-118`、`ansi.h:111-136` |
| 层宽/动态键图/EEPROM | `config.h:39-44`、`quantum/action_layer.h:26-68`、`quantum/action_layer.c:160-161`、`quantum/dynamic_keymap.c:39-92`、`:198-203`、`quantum/keymap_introspection.c:20-42`、`platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash_defs.h:28-34`、`:108`、`quantum/eeconfig.h:32-92` |
| 矩阵/去抖/同 scan | `quantum/matrix.c:66`、`:323-349`、`quantum/matrix.h:59`、`builddefs/common_features.mk:653` |
| 灯光 hook/亮度语义 | `quantum/rgb_matrix/rgb_matrix.c:146-148`、`:371-378`、`:576`、`:597`、`quantum/rgb_matrix/rgb_matrix_drivers.c:160`、`quantum/rgb_matrix/rgb_matrix_types.h:61-68` |
| 鼠标/自定义码 | `quantum/mousekey.h:44-86`、`quantum/keycodes.h:748`、`:779-780`、`ansi.h:22-49` |
| 构建/版本 | `platforms/chibios/mcu_selection.mk:221-239`、`builddefs/common_features.mk:211-217`、`:627-628`、`lib/python/qmk/cli/generate/rules_mk.py:81-86`、`docs/ChangeLog/20240825.md` |
