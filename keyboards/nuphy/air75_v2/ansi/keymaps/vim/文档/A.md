# NuPhy Air75 V2（ANSI，84 键）键盘承接报告

> **依据规格**：`README.md`（qmk-vim-alt），**commit `56f7ee87fe3760c64672054c5cd5be393c2b199c`，1067 行**。
> **键盘**：NuPhy Air75 V2 ANSI，84 键，三模（USB / BLE 1-3 / 2.4G）。
> **源码基线**：`keyboards/nuphy/air75_v2/ansi/`（2026-12-04 22:22 CST 取证的当前状态；哈希见附录 C）。
> **报告类型**：README §5.4 第 0 步「键盘承接报告」（实现开工前的闸门版），按 §5.6 的五段结构组织（§1 硬件事实、§2 承接清单、§3 硬件差异、§4 未验证项、§5 已知偏差）。
> **存放说明**：按本次任务要求写在 `报告/A.md`；§5.6 要求最终版随 keymap 放在 `keymaps/<键盘>/承接报告.md`，实现落地时迁移。

---

## 0. 判定口径

本报告在实现开工前，把 README 的每条功能点落到这块键盘的具体键位、层号与灯位，并标出做不到或会走样的地方。

| 判定 | 含义 |
|---|---|
| **承接** | 本键盘的硬件与固件条件具备，且本报告已给出确定落点（哪个键、哪一层、哪颗灯）。表示「方案已定、可实现」，**不表示已在固件中实现或真机验证**。 |
| **部分承接** | 可以承接，但存在由原厂固件、硬件或上游 QMK 版本导致的限制，必须按本报告写明的偏差处理。 |
| **不承接** | 按 README 字面要求在本键盘上无法实现（已给出替代方案），或本键盘明确不做。 |

两点说明：

- **验证状态**：本报告的源码基线目录内没有 Vim 实现（`grep -r 'VIM_'` 无命中），所以 §2 中所有「承接」的真机验证状态均为**未验证**；§4 给出验证清单与判定方法。实现完成后的最终版报告应把每项升级为「已实现且验证」——这是 §5.6 对「承接 = 实现且验证过」的要求。
- **引用约定**：`文件:行号` 中，键盘相关文件相对于 `keyboards/nuphy/air75_v2/ansi/`；QMK/平台相关文件相对于 QMK 源码根目录。
- **统计口径**：按 README 章节逐条计项，一个条目可以覆盖同一节内的多条子规则（如表中的一行）；统计见 §2.7。

---

## 1. 键盘型号与硬件事实

### 1.1 型号、主控与存储

| 编号 | 事实 | 依据 |
|---|---|---|
| H1 | 型号 NuPhy Air75 V2，ANSI 84 键；USB VID:PID = `0x19F5:0x3246`，device_version 1.2.0 | `keyboard.json:2-8` |
| H2 | 主控 STM32F072（Cortex-M0），Bootloader 为 `stm32-dfu` | `keyboard.json:20-21` |
| H3 | Flash 128 KB / RAM 16 KB | `lib/chibios/os/common/startup/ARMCMx/compilers/GCC/ld/STM32F072xB.ld:22,30` |
| H4 | 无硬件 EEPROM：走 QMK 的「模拟 EEPROM（legacy emulated flash）」，4 个 2 KB 页、逻辑容量为一半 = **4096 B**；其中 4 KB 会在 RAM 里再建一份缓存 | `builddefs/common_features.mk:212-217`；`platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash_defs.h:30,33,108`；`platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash.c:153`；`platforms/eeprom.h:58` |
| H5 | 配置现状：`DYNAMIC_KEYMAP_LAYER_COUNT 12`、`EECONFIG_USER_DATA_SIZE 8`、`TAP_CODE_DELAY 8`（层数需按 D-01 调整到 16） | `config.h:37-41` |

### 1.2 矩阵与物理布局

| 编号 | 事实 | 依据 |
|---|---|---|
| H6 | 矩阵 6 行 × 17 列（102 个位置），COL2ROW 二极管，去抖 2 ms，无编码器（无 encoder 段） | `keyboard.json:23-52,1641-1644` |
| H7 | 物理键 84 个（`LAYOUT_ansi_84`），18 个矩阵位置未使用（如 `0-13`、`5-3`、`5-7`） | `keyboard.json:868-1637` |
| H8 | 行结构：功能行 16 键（Esc + F1-F12 + Print + Ins + Del）；数字行 15；Q 行 15；A 行 14；Z 行 14；底排 10 | `keyboard.json:871-1637` |
| H9 | 底排（左→右）：Ctrl、Opt/Win、Cmd/Alt、Space、**Alt 位**、Fn、右 Ctrl、←、↓、↑、→（↑ 在 A 行末） | `keyboard.json:1545-1637` |
| H10 | Space 右侧非方向键恰 **3 个**：Alt 位 `(5,9)`、Fn `(5,10)`、右 Ctrl `(3,14)`；符合 README 3.2 的 3 键档（Alt、Fn、Ctrl） | `keyboard.json:1565-1603` |
| H11 | **有右 Alt 位**：Win 档 `(5,9)` = `KC_RALT`；Mac 档 `(5,9)` = `KC_RGUI`（右 Command） | `keymaps/default/keymap.c:29,47`；`keyboard.json:1565-1575` |
| H12 | 有 4 个原生方向键：← `(5,13)`、↓ `(5,14)`、↑ `(4,14)`、→ `(5,15)`；另有 Home `(1,15)`、End `(2,15)`、PgUp `(1,16)`、PgDn `(2,16)` | `keyboard.json:1527-1637` |
| H13 | 无 Menu 键；无旋钮/编码器 | `keyboard.json:868-1637`；无 encoder 段 |

### 1.3 层与键位承载

| 编号 | 事实 | 依据 |
|---|---|---|
| H14 | 原厂用 5 个静态层：0 = Mac BASE、1 = Mac Fn、2 = Win BASE、3 = Win Fn、4 = 侧灯控制层（由 Fn 层的 `MO(4)` 进入）；5-7 空闲 | `keymaps/default/keymap.c:23,32,41,50,59`；同文件 `:37,55` 的 `MO(4)` |
| H15 | 默认层由拨档开关决定：Mac 档 `default_layer_set(1<<0)`，Win 档 `1<<2`；两档各写一套 BASE/FN，不做映射 | `ansi.c:304-320,375-390`；`config.h:21` |
| H16 | 层数上限 = `DYNAMIC_KEYMAP_LAYER_COUNT`（`MAX_LAYER` 宏）；层状态位宽由它自动推导：≤8 → 8 bit，≤16 → 16 bit，>16 → 32 bit | `quantum/action_layer.h:25-43,49-69`；当前 `config.h:39` = 12，即 16 bit 层状态 |

### 1.4 Fn 键类型

| 编号 | 事实 | 依据 |
|---|---|---|
| H17 | **Fn 是 QMK 层键，不是硬件 Fn**：BASE 的 Fn 位是 `MO(1)`（Mac）/ `MO(3)`（Win），无独立 Fn 引脚/矩阵线 | `keymaps/default/keymap.c:29,47` |
| H18 | 原厂 Fn 层已占用：`Fn+V` = RGB 自检、`Fn+B` = 电量数字、`Fn+M` = 进侧灯层 4、`Fn+<`/`>` = 侧灯速度、`Fn+↑` = 侧灯亮度（仅 default keymap；via keymap 去掉了 RGB_TEST/BAT_NUM） | `keymaps/default/keymap.c:37,55`；`keymaps/via/keymap.c:37,55` |

### 1.5 LED 布局

| 编号 | 事实 | 依据 |
|---|---|---|
| H19 | **键灯**：WS2812 串联，数据脚 `A7`；`rgb_matrix.layout` 有 **85 个条目**，其中 84 个带矩阵位（索引 0-83），第 85 个（索引 **84**）无矩阵位、无坐标 | `keyboard.json:53-54,103-862,865-867`；`:860-862` |
| H20 | 索引 84 被原厂每帧强制置黑（`rgb_matrix_set_color(RGB_MATRIX_LED_COUNT-1,0,0,0)`），**不可用于状态显示** | `ansi.c:703-713`（`:711`） |
| H21 | 亮度上限 `max_brightness = 128`；键灯索引顺序 = 灯链顺序，**不是矩阵行序**（0=Esc、30=`` `~ ``、83=左 Ctrl，全表见附录 B） | `keyboard.json:59`；附录 B |
| H22 | **侧灯**：左右各一条 6 颗灯带，共 12 颗（左 0-5、右 6-11），独立单线驱动（数据 `C8`、片选 `C9`），30 ms 刷新一次，不走 rgb_matrix | `config.h:28-29`；`side.c:21-26,50,69-76,870-873`；`side_driver.c:68-106` |
| H23 | 侧灯已被原厂占满：链路提示（左）、Caps Lock（左）、Mac/Win 档位闪烁（右）、电量条/充电呼吸（右）、睡眠开关提示（右）、5 种侧灯动画 | `side.c:229-258,263-292,297-309,508-550,604-637,642-712,348-503` |
| H24 | 键灯也被原厂局部占用：电量数字条用 **索引 20-29**（数字行 `)0`…`!1`）；RGB 自检会整屏染色 | `side.c:555-584`；`side.c:776-834` |

### 1.6 无线、电源与固件钩子

| 编号 | 事实 | 依据 |
|---|---|---|
| H25 | 三模：USB / BLE 1-3 / 2.4G。主控与 NRF 模块之间走 UART（SD1，`B6/B7`），460800 baud、9 bit、偶校验；链路模式用自定义键码 `LNK_USB/LNK_RF/LNK_BLE1..3` | `config.h:31-35`；`ansi.h:22-28,111-115`；`rf.c:653-660` |
| H26 | 无线发送：每份报告直接写 UART（无队列），带 200 µs 等待；重复发送 3 遍；**链路未连接时静默丢弃**（`rf_state != RF_CONNECT` 直接 return） | `rf.c:597-617`；`rf.c:549-579` |
| H27 | 电量只由 NRF 模块上报（`CMD_RF_STS_SYSC`），USB 档没有真实电量，`dev_info.rf_baterry` 初值 100 | `rf.c:250-266`；`ansi.c:23-27` |
| H28 | 电源：RF 连接后空闲 360 s（`SLEEP_TIME_DELAY = 100*360`，`no_act_time` 每 10 ms 加 1）进睡眠；USB 挂起约 1 s 进睡眠；睡眠时关 LED 电源与 RF | `ansi.h:131`；`ansi.c:414`；`sleep.c:97-110,47-58` |
| H29 | 唤醒/切链路/拨档/设备复位都会调用 `break_all_key()` 清修饰与报告 | `sleep.c:64-92`；`ansi.c:240,280,660` |
| H30 | Vim 实现的天然钩子：`process_record_kb()` **先**调用 `process_record_user()`，返回 false 即短路；之后才处理 RF/侧灯/电量/自定义键 | `ansi.c:445-448` |
| H31 | 原厂自定义键码共 24 个（`QK_KB_0`~`QK_KB_23` 区间）：RF_DFU、LNK_*、MAC_*、SIDE_*、DEV_RESET、SLEEP_MODE、BAT_SHOW、MAC_DND、BAT_NUM、RGB_TEST | `ansi.h:22-50` |
| H32 | 原厂 user EEPROM 结构与配置不一致：`user_config_t` 为 9 字节，`EECONFIG_USER_DATA_SIZE` 为 8 → 最后 1 字节（`retain2`）不落盘（原厂遗留，不影响 Vim，但 Vim 状态不要放 EEPROM） | `ansi.h:161-172`；`config.h:41` |

---

## 2. 承接清单（逐项对照 README）

### 2.1 第一章：层表与通用规则（16 项）

| # | README | 规格要点 | 判定 | 落点与依据 |
|---|---|---|---|---|
| A1 | 1.1 | 固件内实现、免装软件；默认开机 Insert；右 Alt+V 开关；「Vim 的 55%」定位 | 承接 | 全部在键盘固件内完成：原厂 0-4 层 + 新增 8-15 层都由 QMK 解析（`keyboard.json:868-1637`；`keymaps/default/keymap.c:20-66`）；不提供需读屏的命令见 1.6 |
| A2 | 1.2.1 | 0-7 层：原厂 + VIA 可编辑 | 承接 | 原厂实际使用 0/1（Mac）、2/3（Win）、4（侧灯）；5-7 空闲，可作 VIA 空层（`keymaps/default/keymap.c:23,32,41,50,59`）；拨档切 default_layer（`ansi.c:304-320`） |
| A3 | 1.2.1 | 8-15 八个层：NORMAL / D_OP / C_OP / Y_OP / VISUAL / VLINE / MOUSE / FUNCTION | 承接 | 本键盘原厂最大层号为 4，8-15 全部空闲可用（H14）；层号写入配置头（见 5.8.8 / E12） |
| A4 | 1.2.2 | 模式层用 `TO()` 严格互斥；层序 FUNCTION > MOUSE > 模式层 > 原厂 Fn > BASE | 承接 | QMK `layer_move()` 重写层位图（`quantum/action_layer.c:160-162`）；层优先级由最高位 bit 决定（`quantum/action_layer.h:49-69`） |
| A5 | 1.2.2 | FUNCTION(15) 按住右 Alt 叠加、松开退出 | 承接 | 右 Alt 位物理存在 `(5,9)`（H11）；press `layer_on(15)`、release `layer_off(15)`，不产生 RAlt/RGui 修饰 |
| A6 | 1.2.2 | Shift/Ctrl/Alt/GUI 不占层，运行时读物理修饰 | 承接 | 修饰键物理位：左 Shift `(4,0)`、右 Shift `(4,13)`、左 Ctrl `(5,0)`、右 Ctrl `(3,14)`、`(5,1)`/`(5,2)` 双档互换、Caps `(3,0)`（H9/H11） |
| A7 | 1.2.3 | `VIA_ENABLE = yes` | 承接 | `keymaps/via/rules.mk:1`；VIA 会连带开 `DYNAMIC_KEYMAP_ENABLE`（`builddefs/common_features.mk:627-628`） |
| A8 | 1.2.3 | `DYNAMIC_KEYMAP_LAYER_COUNT = 8`：动态键图只管 0-7，Vim 层 8-15 静态隔离 | **不承接** | QMK 把 `MAX_LAYER` 直接绑成 `DYNAMIC_KEYMAP_LAYER_COUNT`（`quantum/action_layer.h:29`）；count≤8 时层状态自动退化为 `uint8_t`（`:30-33,49-55`），层 8-15 无法表示；且含 16 层的静态 keymap 会触发 `keymap_introspection.c:29` 的 `_Static_assert`。替代：count=16（16 bit 状态，覆盖 0-15），代价是 VIA 可编辑 0-15。见 **D-01** |
| A9 | 1.2.3 | `LAYER_STATE_32BIT = yes` | **不承接** | 即使定义了 32 bit，count≤8 时 `action_layer.h:30-33` 仍会补定义 `LAYER_STATE_8BIT`，`:49` 的分支优先 → 实际仍是 `uint8_t`；count=16 时自动走 16 bit（`:34-37`）。16 bit 足以覆盖 0-15。见 **D-01** |
| A10 | 1.2.4 | 单矩阵双快照、层=最高位、`_kb → _user` 嵌套委托、按下缓存层、禁 `STRICT_LAYER_RELEASE` | 承接 | 矩阵 6×17、去抖 2 ms（`keyboard.json:22-52`）；`ansi.c:445-448` 已有 `_kb → _user` 链；`config.h` 未定义 `STRICT_LAYER_RELEASE`，也不使用 `process_record_nocache` |
| A11 | 1.4.1 | 切层时 count 保留/清零、g 前缀清零、操作符随层丢弃 | 承接 | 纯实现项；QMK 提供 `layer_state_set_user` 等切层钩子，状态保存在 Vim 运行期变量 |
| A12 | 1.4.2 | 操作符层非目标键：取原键物理位置 → 回模式层 → 重新解析 | 承接 | `keyrecord_t.event.key.row/col` 提供物理位置；层表可按位置回查（`quantum/action.h` 的 `keyevent_t`） |
| A13 | 1.4.3 | Esc 位约定：8-13 写 `VIM_ESC`、14 不写、15 写 `KC_NO` | 承接 | Esc 位 `(0,0)`（`keyboard.json:872`）；层 15 的 Esc 格写 `KC_NO`，层 14 不写 `VIM_ESC` |
| A14 | 1.4.4 | 层写法铁律 6 条（Fn 位 `VIM_FN`、Esc 约定、透传/吞、操作符层标记码、15 层全 `KC_NO`、修饰键位 `KC_TRNS`） | 承接 | 落点：Fn `(5,10)` 写 `VIM_FN`；右 Alt `(5,9)` 写 `KC_TRNS` 并由入口按位置拦截；修饰键位全部 `KC_TRNS`；15 层除功能键外全 `KC_NO`。Caps 特例见 **D-04** |
| A15 | 1.5 | 默认开启、开机 Insert、右 Alt+V 开关、关闭后恢复原厂（Caps 仍 Ctrl） | 承接 | 运行期状态（不写 EEPROM）；`TO(8)` / `layer_move(BASE)`；BASE 由 `default_layer_state` 动态取（H15） |
| A16 | 1.6 | 不提供的命令清单（文本对象、搜索、宏、分屏、`>` motion、多位计数、VISUAL_CTRL 等 7 类） | 承接 | 按规格不实现、不假装提供；与 1.6 清单逐条一致 |

### 2.2 第二章：Vim 功能（25 项）

| # | README | 规格要点 | 判定 | 落点与依据 |
|---|---|---|---|---|
| B1 | 2.1.1 | 五种模式与层 8/12/13/14、进入/退出路径 | 承接 | BASE=0/2；模式层 8/12/13/14；`TO()` 切换；鼠标模式记录返回层 |
| B2 | 2.1.2 | Esc 判定表（Insert/Normal/Visual/VLINE/操作符/Ctrl 组合）；3 s 宽限期；press/release 成对、release 内完成 | 承接 | Esc 位 `(0,0)`；press 时间戳用 32 位 timer；窗口只由「Normal 空闲 Esc 回 Insert」开启 |
| B3 | 2.1.2 | Shift+Esc（仅 Insert）：左 Shift → `~`，右 Shift → `` ` ``，右 Shift 剥离 | 承接 | 左右 Shift 物理位 `(4,0)`/`(4,13)` 可按位置区分；发键前清 Shift（5.8.2） |
| B4 | 2.1.3 | Caps 位两档 BASE 都映射左 Ctrl；Caps Lock 不保留；Visual/VLINE 模式层优先；原厂 Fn 层 Caps 保持原厂 | 承接 | Caps 位 `(3,0)`（`keyboard.json:1289`）；BASE 0/2 现为 `KC_CAPS`（`keymaps/default/keymap.c:27,45`）需改 `KC_LCTL`；原厂 Fn 层 `(3,0)` 是透明（同文件 `:36,54`），必须显式补 `KC_CAPS` 才能「保持原厂」。见 **D-04** |
| B5 | 2.1.4 | 默认开启；右 Alt+V 开/关 | 承接 | 层 15 的 V 位 `(4,5)` 映射 `VIM_TOGGLE`；开启 `TO(8)`、关闭 `layer_move(BASE)` |
| B6 | 2.1.5 | 灯光 8 色状态（绿/橙/蓝/黄/紫/洋红/青/红）与覆盖规则 | **部分承接** | 状态色落键灯（可用索引 0-83），推荐双锚点 Esc=LED 0、Space=LED 80；侧灯 12 颗被原厂占用不参与；索引 84 不可用；RGB 关闭/USB 挂起时无状态灯。详见 §2.6 与 **D-05** |
| B7 | 2.2.1 | Normal 键位表 18 行（h/j/k/l、w/b/e、0、i/a/o、p、u、s、x、d/c/y、1-9、g、`.`/`,`、Backspace、Space、`-`、Shift+=、`/`、Enter/Tab、Esc、Fn、修饰、其它吞、F 区透传） | 承接 | 逐键位置见附录 B：h `(3,6)`、j `(3,7)`、k `(3,8)`、l `(3,9)`、w `(2,2)`、b `(4,6)`、e `(2,3)`、0 `(1,10)`、g `(3,5)`、`.` `(4,10)`、`,` `(4,9)`、`/` `(4,11)`、Space `(5,6)`、Backspace `(1,13)`、Enter `(3,13)`；F 行写 `KC_TRNS` 落 BASE 原厂值（Mac 档媒体键 / Win 档 F1-F12，`keymaps/default/keymap.c:24,42`） |
| B8 | 2.2.2 | Shift 组合：D/C/Y/W/B/E/J/S/V/G/P/I/A/O/X、`$`(4 位)、`^`(6 位)、`=`、`.`/`,` 缩进，其它数字/符号吞 | 承接 | 物理 `$` `(1,4)`、`^` `(1,6)`、`=` `(1,12)` 均存在（H8）；大写命令用编译期键码区分，发键前清物理 Shift |
| B9 | 2.2.3 | Ctrl 组合：`f/b` 翻页、数字 chord、Esc 穿透、其它按 BASE 透传、h/j/k/l 有方向键则透传 | 承接 | 本键盘有 4 个原生方向键（H12），走「有方向键」分支：`Ctrl+h/j/k/l` 按 BASE 透传，不做 `Ctrl+←` 替代 |
| B10 | 2.2.4 | Alt/GUI：普通键按 BASE 透传；修饰键不吞；右 Alt 例外进层 15 | 承接 | 左 Alt/左 GUI 原生键位存在（`(5,1)/(5,2)` 按档互换，`keymaps/default/keymap.c:29,47`）；右 Alt 位拦截 |
| B11 | 2.3 | Visual：`v` 预选 `Shift+→`；键位表；`Shift+D/C` 只作用选区；`y` 后补 `Left`；`c/s` 进 Insert | 承接 | 层 12；`v` 位 `(4,5)`；`G`=`Shift+g` `(3,5)`；动作走 `Ctrl+X/C/V` + Esc |
| B12 | 2.4 | Visual-Line：`V` 选整行（Home×2 + Shift+End）；与字符选的差异表；DOWN 态补 `Shift+→`；动作后退出 | 承接 | 层 13；`V`=`Shift+v` 同 `(4,5)` |
| B13 | 2.5 | 操作符 d/c/y 三层；自叠 dd/cc/yy；11 种目标；计数在进入前；执行后回层（d/y→Normal，c→Insert） | 承接 | 层 9/10/11；目标键含 `l/0/$/G/gg/j/k/w/b/e`，位置见附录 B |
| B14 | 2.6 | 单数字计数 1-9、后按覆盖、不支持多位；Ctrl/右 Alt 数字例外 | 承接 | 数字位 `(1,1)`-`(1,9)`；`Ctrl+数字` 直接 chord、右 Alt+数字走层 15 F 区 |
| B15 | 2.7.1 | 插入入口 i/a/I/A/o/O；换行统一 `Shift+Enter` | 承接 | Enter `(3,13)`；`o`=`End+Shift+Enter`、`O`=`Home+Shift+Enter+↑` |
| B16 | 2.7.2 | 退出插入的光标补偿（非空补 1 Left；i/o/O 空插入不补；a/A 空插入补 1） | 承接 | 纯实现；`Left` 在列 0 会回绕，按规格区分入口 |
| B17 | 2.7.3 | 计数插入：录制 64 字符、重放 N−1、o/O 每遍重发入口、超限只插一遍但仍补偿 | 承接 | RAM 余量需确认（16 KB RAM，其中 4 KB 是 EEPROM 缓存，H4）；见 U10 |
| B18 | 2.7.4 | 粘贴与寄存器类型：行级/字符级、`x/X` 不进剪贴板 | 承接 | 类型变量在 glue 内维护；`p/P` 定位按类型 |
| B19 | 2.8.2 | 编辑动作：x/X/s/S/C/D/Y/p/P/J/u（`J`=End+Space+Delete+←） | 承接 | 全部键位存在（附录 B）；发键前清修饰、`J` 保持单报告和弦 |
| B20 | 2.8.4 | dd/Ndd（一次删除）、cc/S（留空行）、yy/Nyy（补 Esc）、多行选择序列、`dk` 特殊序列、D/C 带 count | 承接 | 多行选择依赖按住 Shift 发 `Shift+Down/End/→`（5.8.7）；键码预算 250 上限 |
| B21 | 2.8.5 | 只做 `>>`/`<<`：`Shift+.`/`Shift+,`，固定 1 次、忽略 count，`Tab`/`Shift+Tab` | 承接 | `.` `(4,10)`、`,` `(4,9)`；不支持 `>motion` |
| B22 | 2.9 | g 前缀：只置 pending；`gg`=Ctrl+Home；非 g 键回原模式重识别；无超时；Esc 清前缀只发 1 个 Esc | 承接 | `g` 位 `(3,5)`；`G`=`Shift+g` |
| B23 | 2.10.1 | 判定来源：Shift/Ctrl/Alt/GUI 用物理影子；Caps 按物理位置单独识别 | 承接 | 影子在回调入口按解析后键码更新；Caps `(3,0)` 按位置识别（`keyboard.json:1289`） |
| B24 | 2.10.2 | 同 scan 兜底：读去抖前 raw matrix 补判（NORMAL Shift 重解析、鼠标 Shift+J/K、Ctrl/Alt/GUI 和弦、VISUAL/VLINE Shift） | 承接 | `raw_matrix` 全局可读（`quantum/matrix_common.c:22`；`quantum/matrix.c:66`）；去抖 2 ms（`keyboard.json:22`）；需封装成可替换钩子 |
| B25 | 2.10.3 | 归一化：方向键↔h/j/k/l；保留 Ctrl/Alt/GUI、只清 Shift；x/X 与数字不归一化 | 承接 | 层把 h/j/k/l 映射成方向键（`KC_LEFT/DOWN/UP/RGHT`），glue 归一化回 VIM_H/J/K/L；操作符层方向键与原键等价 |

### 2.3 第三章：Alt 层（11 项）

| # | README | 规格要点 | 判定 | 落点与依据 |
|---|---|---|---|---|
| C1 | 3.1 | 右 Alt 位全局拦截：press `layer_on(15)` 不产生 RAlt/RGui、release `layer_off(15)`；Vim 开关都成立；左 Alt 保持原生 | 承接 | 右 Alt 位 `(5,9)`：Win=`KC_RALT`（`keymaps/default/keymap.c:47`）、Mac=`KC_RGUI`（`:29`）；按物理位置拦截，层 15 不输出修饰 |
| C2 | 3.2 | 底排约定：Space 右侧 3 键 = Alt、Fn、Ctrl；Alt 位逻辑含义 Win=RALT / Mac=RCMD | 承接 | 实际 `(5,9)` Alt 位、`(5,10)` Fn、`(3,14)` 右 Ctrl（H10）；Mac 档 Alt 位是 `KC_RGUI`，拦截后不产生 RGui |
| C3 | 3.2 | 双档各写一套 BASE/FN、不做 Win→Mac 映射、按 `default_layer` 动态取 | 承接 | 0/1 = Mac、2/3 = Win，拨档切默认层（`ansi.c:304-320,375-390`）；Vim 配置按 `default_layer_state` 取 BASE/FN |
| C4 | 3.3.1 | 层 15：`V` 开关、`1-9/0`=F1-F10、`-`=F11、`=`=F12、`M` 鼠标、`←/→` 音量、`↑/↓` 亮度 | 承接 | 数字行 `(1,1)`-`(1,12)`、`M` `(4,8)`、方向键 `(5,13)(5,14)(4,14)(5,15)`；注意 ↑ 在 row 4（**D-07**） |
| C5 | 3.3.1 | `Space` = 电量（`BAT_SHOW`） | **部分承接** | `BAT_SHOW` 是**开关式**保持（press 翻转 `f_bat_hold`，`ansi.c:675-679`），不是按住显示；电量只在无线档由 NRF 上报（`rf.c:250-266`），USB 档固定显示 100%（`ansi.c:23-27`）。见 **D-02** |
| C6 | 3.3.1 | `Q/W/R/T` = 蓝牙 1/2/3 + 2.4G | **部分承接** | `LNK_BLE1..3/LNK_RF` 仅在 `link_mode != LINK_USB` 时动作（`ansi.c:467-541`），USB 档按键无反应；长按 3 s 会重新广播配对（`ansi.c:118-144`，`RF_LONG_PRESS_DELAY=30`×100 ms）。见 **D-03** |
| C7 | 3.3.2 | 独占语义：层 15 除功能键外全部显式 `KC_NO`；glue 显式消费 `KC_NO` | 承接 | 层 15 全 `KC_NO` 可写；QMK 对 `KC_NO` 不产生动作（`quantum/action.c:883,953`），glue 在 user 钩子收到后返回「已消费」 |
| C8 | 3.3.3 | 边界：`VIM_TOGGLE` 后 `TO(8)` 清掉层 15、松开右 Alt 的 `layer_off(15)` 为空操作；仅右 Alt 位触发；FUNCTION 优先于 MOUSE/模式层 | 承接 | `layer_move(8)` 重写层位图（`quantum/action_layer.c:160-162`）；层 15 为最高层 |
| C9 | 3.4 | 原厂 Fn 层完全保持原样；Vim 模式 Fn 位用 `VIM_FN`（记录模式层→BASE+Fn，松开恢复）；原厂 Fn 的 Caps 位保持原厂 | 承接 | 原厂 Fn=1/3，侧灯层 4 由 Fn 层 `MO(4)` 进入（`keymaps/default/keymap.c:37,55`）；`VIM_FN` 保存/恢复模式层且不能破坏层 4 路径（U9）；Caps 例外见 **D-04** |
| C10 | 3.5 | 处理顺序：bootloader → 右 Alt 拦截 → VIM_FN → 原厂 Fn → Vim | 承接 | bootmagic 在启动瞬间检测 `(0,0)`（`readme.md:22-23`），不经按键回调；glue 钩子位于 `ansi.c:445-448` 的 `_user` 内，早于 RF/侧灯/电量处理——**必须放行 H31 的 24 个自定义键码**（**D-11**） |
| C11 | 3.6 | F 区只走右 Alt+数字/`-`/`=`，无 200 ms 判定、无 glue 分支 | 承接 | 层 15 直接映射 `KC_F1..KC_F12`；右 Shift+数字仍是宿主 Shift 符号 |

### 2.4 第四章：鼠标层（7 项）

| # | README | 规格要点 | 判定 | 落点与依据 |
|---|---|---|---|---|
| D1 | 4.1 | 进出：右 Alt+M → `layer_off(15)` + `TO(14)`；记录 `mouse_return_layer`；丢弃未完成命令；Visual/VLINE 进入时另存选区模型 | 承接 | MOUSE=14；`M` 位 `(4,8)`；返回层为进入前模式层 |
| D2 | 4.2 | `h/j/k/l`=指针；方向键=指针；`Shift+J/K`=滚轮；`Space` 按下即按住；`Enter`=右键 | 承接 | `features.mousekey = true`（`keyboard.json:12`）→ `MS_LEFT/DOWN/UP/RGHT`、`MS_BTN1`、`MS_BTN2`、`MS_WHLD/WHLU` 可用 |
| D3 | 4.2 | 方向键必须按物理位置解析，press/release 用同一位置配对，且排在「是否鼠标键」判断之前 | 承接 | 方向键物理位 `(5,13)(5,14)(4,14)(5,15)`；BASE 在这些位置是 `KC_LEFT/DOWN/UP/RGHT`（`keymaps/default/keymap.c:28,46`）；↑ 不在底排（**D-07**） |
| D4 | 4.2 | 右 Alt+数字 = F 区，鼠标模式内不退出 | 承接 | 右 Alt press 先进层 15（最高层），数字位映射 F1-F12；release 回 14 |
| D5 | 4.3 | 滚轮：Shift（物理影子）+ `J/K`；同 scan 用 raw matrix 补判 | 承接 | 影子判定与 2.10 同源；`raw_matrix` 可读（同 B24） |
| D6 | 4.4 | 退出规则：Shift 不退；右 Alt 不退；Caps 与 Ctrl 相同（按下即退出并重识别）；Ctrl/Alt/GUI 退出；方向键移动；其它键退出并重识别 | 承接 | Caps 位 `(3,0)` 改造后等同左 Ctrl（B4）；「重新识别」在退出动作内完成 |
| D7 | 4.4 | 退出回 Visual/VLINE 时恢复进入时保存的选区模型；Esc 退出不恢复 | 承接 | 与 D1 的 `mouse_return_layer` 一起保存选区模型 |

### 2.5 第五章：开发规范（13 项）

| # | README | 规格要点 | 判定 | 落点与依据 |
|---|---|---|---|---|
| E1 | 5.1 | 文档先行；规格/裁决类文档先改后提交；实现代码交子代理 | 承接 | 流程项；本报告即规格类文档，写入 `报告/` 并单独提交 |
| E2 | 5.2 | 验收基线：持久验收目录、`make all` 全绿（static/host/compile/selftest/device/coverage） | 承接 | 流程项；编译门禁按 5.2 执行（STM32F072 + stm32-dfu 平台），真机项见 §4 |
| E3 | 5.3 | TDD、帧感知（host_frame）、变异门禁 | 承接 | 流程项；host 侧需为 84 键 6×17 矩阵建夹具，无线路径另列 U2/U3 |
| E4 | 5.4 | 三路并行 + TDD 的开发流程 | 承接 | 流程项 |
| E5 | 5.5 | 键码预算：单命令 ≤250 动作、计数插入 64 字符、选区跨度 ≤100、无线 9dd≈60 报告需验证 | 承接 | 预算可算；无线开销见 **D-09**、验证见 U2 |
| E6 | 5.6 | 每个键盘必须有承接报告，与 keymap 同目录同提交 | 承接 | 本报告为第 0 步版本；实现后需更新验证状态并随 keymap 提交 |
| E7 | 5.7 | 禁止用 `/tmp` 作工作目录 | 承接 | 流程项；本报告的源码快照与日志都放持久目录 |
| E8 | 5.8.1 | 成对发键、无队列、命令只在 press 执行一次、零周期钩子 | 承接 | USB 路径直发；无线路径每份报告直接写 UART、无队列（H26）；鼠标 `Space` 按下即按住 |
| E9 | 5.8.2 | 发键前清全部物理修饰，发完恢复；方向键例外（保留 Ctrl/Alt/GUI、只清 Shift）；修饰+键合一份报告 | 承接 | QMK `clear_mods()/register_code()` 可用；和弦为单报告 |
| E10 | 5.8.3 | 消费栈：物理位置配对、32 项上限、Fn 转发栈 8 深、重识别栈 4 深、最多 2 层重解析、按下缓存层解析 | 承接 | 纯实现；RAM 预算见 U10 |
| E11 | 5.8.7 | 发键接口：单键/重复/和弦/序列/修饰按住/清恢复；多行 Shift 选择期间 Shift 保持 | 承接 | 纯实现；无线下每报告有额外 UART 开销（**D-09**） |
| E12 | 5.8.8 | 配置项：层号入配置、全部两两不同、BASE/FN 按 `default_layer` 取、无 Win 档用哨兵、EEPROM 容量与 VIA/32bit 前提、原厂 8-15 层为空 | 承接 | 原厂 8-15 为空（H14）；EEPROM 4096 B 可容纳 16 层动态键图：44 B 头部 + 16×6×17×2 = 3264 B，宏区剩 ≈788 B（>100 B 下限）（`quantum/eeconfig.h:32-51,92`；`quantum/dynamic_keymap.c:92`）；层数/位宽冲突见 A8/A9 |
| E13 | 5.9 | 已确认 8 条速查（操作符 Esc、Shift+D/C、Ctrl+数字、右 Alt+数字、鼠标方向键、Caps 两档、缩进、右 Alt 扩展键） | 承接 | 均在 A/B/C/D 条目中落位；无冲突 |

### 2.6 灯光落点（对应 README 2.1.5 的 8 色）

#### 2.6.1 本键盘的灯区与可用性

| 灯区 | 数量 | 索引 | 可用性 |
|---|---|---|---|
| 键灯（WS2812，A7） | 85 个 RGB 位置 | 0-84 | 0-83 对应 84 个键位；**84 号无矩阵位，被 `ansi.c:711` 每帧强制熄灭，不可用** |
| 键灯亮度上限 | — | — | `max_brightness = 128`（`keyboard.json:59`），V 的绝对上限是 128 |
| 侧灯（C8/C9 单线） | 12 颗（左 0-5、右 6-11） | 0-11 | 原厂占用：链路/Caps/档位/电量/睡眠提示 + 5 种动画（H23），**不参与 Vim 状态** |
| 电量数字条 | 键灯 20-29 | 20-29 | 原厂 `BAT_NUM`（`side.c:555-584`），用户主动操作时覆盖状态色 |
| RGB 自检 | 全部键灯+侧灯 | — | 原厂 `Fn+V`（default keymap），阻塞式整屏染色（`side.c:776-834`），非状态显示 |

#### 2.6.2 8 色落点与数值（推荐实现）

落点方案：**主锚点 Esc = LED 0（V=128，满上限）+ 辅锚点 Space = LED 80（V=64）**；其余 82 颗键灯不写，保留用户 RGB 动画；索引 84 与侧灯 0-11 不写。理由：README 2.1.5 明确「具体落点由承接报告说明」，单键/双键锚点可在不遮蔽原厂动画与电池提示的前提下给出确定、可测试的状态；若产品要求「全键盘染色」，备选方案见 2.6.3。

| 状态 | 颜色 | HSV（h,s,v） | 近似 RGB（满值 128） | 落点 LED | 规则 |
|---|---|---|---|---|---|
| Insert | 绿 | 85,255,128 | 0,128,0 | 0（128）、80（64） | 默认态 |
| Insert + 3 s 宽限 | 橙 | 21,255,128 | 128,63,0 | 0、80 | **强制覆盖绿**；只由「Normal 空闲 Esc 回 Insert」开启 |
| Normal（空闲） | 蓝 | 170,255,128 | 0,0,128 | 0、80 | — |
| Normal + 已按数字 | 黄 | 43,255,128 | 127,128,0 | 0、80 | 只在 Normal 生效；不覆盖 Visual/VLINE（层不同，天然不冲突） |
| Visual（字符选） | 紫 | 191,255,128 | 63,0,128 | 0、80 | — |
| Visual-Line（行选） | 洋红 | 213,255,128 | 128,0,127 | 0、80 | — |
| 鼠标模式 | 青 | 128,255,128 | 0,127,128 | 0、80 | — |
| Vim 已关闭 | 红 | 0,255,128 | 128,0,0 | 0、80 | 关闭后进入 BASE，仍显示红 |

说明：

- HSV 是 QMK 的 0-255 色相制；`rgb_matrix_set_color()` 写的是原始 RGB，不做全局亮度缩放（`quantum/rgb_matrix/rgb_matrix.c:146-148`），所以上表 V 就是绝对亮度（≤128）。
- 渲染钩子：keymap 的 `rgb_matrix_indicators_user()`，由原厂 `rgb_matrix_indicators_kb()` 调用（`ansi.c:703-713`），在 `BAT_NUM` 处理与 84 号置黑**之前**执行。
- **限制**：`rgb_matrix_indicators` 只在 `effect != 0` 时调用（`quantum/rgb_matrix/rgb_matrix.c:364-378`）；用户 `RGB_TOG` 关灯、或 USB 挂起时，状态色不可见（**D-05**）。

#### 2.6.3 备选：全键盘染色（需产品裁决）

若要求「整块键盘显示状态色」：对索引 0-83 全部 `set_color`，V=96（128 的 75%），索引 84 不写。代价：动画完全不可见；`BAT_NUM` 仍会覆盖数字行 20-29；`Fn+V` 自检期间不可见。二者取其一，默认取 2.6.2。

#### 2.6.4 LED 索引 → 键位（摘要）

完整对照见附录 B。关键锚点：`0 = Esc`、`80 = Space`、`78 = Fn`、`79 = 右 Alt 位`、`59 = Caps`、`64 = V`、`84 = 不可用`。

### 2.7 统计

| 章 | 项数 | 承接 | 部分承接 | 不承接 |
|---|---|---|---|---|
| 第一章 层表与通用规则 | 16 | 14 | 0 | 2 |
| 第二章 Vim 功能 | 25 | 24 | 1 | 0 |
| 第三章 Alt 层 | 11 | 9 | 2 | 0 |
| 第四章 鼠标层 | 7 | 7 | 0 | 0 |
| 第五章 开发规范 | 13 | 13 | 0 | 0 |
| **合计** | **72** | **67** | **3** | **2** |

---

## 3. 硬件差异（README 假设 vs 本键盘实际）

| # | README 的假设 | 本键盘实际 | 影响与处置 |
|---|---|---|---|
| X1 | 3.2 的「Alt 位」是逻辑位置：Win 档 `KC_RALT`、Mac 档 `KC_RCMD` | Win 档 `(5,9)` = `KC_RALT`；Mac 档 `(5,9)` = `KC_RGUI`（右 Command） | 相符；拦截后不产生 RGui，左 Alt/左 GUI 保持原生（C1） |
| X2 | 3.2 支持 2/3/4 键档 | 本键盘 Space 右侧非方向键恰 3 个（Alt、Fn、Ctrl），**无 Menu 键** | 按 3 键档写 keymap（C2） |
| X3 | 2.1.3 Caps 位可映射为左 Ctrl | 物理 Caps `(3,0)`；BASE 现为 `KC_CAPS`；原厂 Fn 层该格透明 | 改 BASE 0/2 为 `KC_LCTL`，并在 Fn 层 1/3 显式补 `KC_CAPS`，否则 `Fn+Caps` 变 Ctrl（D-04） |
| X4 | 2.2.3 区分「有/无方向键」键盘 | 有 4 个原生方向键；`↑` 在 A 行末 `(4,14)`，不在底排 | 走「有方向键」分支：`Ctrl+h/j/k/l` 透传 BASE；鼠标模式按物理位置查方向键，勿按行假设（D-07） |
| X5 | 1.2.1 的 0-7 层是原厂层 | 原厂只定义 0-4：0/1 Mac BASE/Fn、2/3 Win BASE/Fn、4 侧灯层；5-7 空 | 5-7 可作 VIA 空层；层 4 由 Fn 层 `MO(4)` 进入，`VIM_FN` 必须保留该路径（C9） |
| X6 | 2.1.5 的状态灯可落在「独立灯条/灯带」 | 只有 84 颗键灯 + 12 颗侧灯；侧灯被链路/Caps/档位/电量/睡眠/动画占满；键灯索引 84 被强制熄灭 | 状态色落键灯锚点（Esc/Space），侧灯不参与（§2.6、D-05） |
| X7 | 3.3.1 的 `Q/W/R/T` 可切蓝牙/2.4G | 原厂只在非 USB 链路时响应 `LNK_*`；USB 档按了无反应；长按 3 s 会重新广播配对 | 功能保留但在 USB 档无效；文档标注（D-03） |
| X8 | 3.3.1 的 `Space` 是「电量」 | `BAT_SHOW` 是开关式保持；电量仅无线档由 NRF 上报，USB 档固定 100% | 按原厂语义承接，标注 USB 档无效（D-02） |
| X9 | 2.2.1 的「F 区/媒体键原样透传」 | Mac BASE 的 F 行是媒体/功能键（`keymaps/default/keymap.c:24`）；Win BASE 是 F1-F12（`:42`） | 层 8 的 F 行必须写 `KC_TRNS`，落当前 BASE，不能写死 F 区 |
| X10 | 无线键盘的发键是「立即到宿主」 | 报告经 UART 460800（9 bit 偶校验）发给 NRF，每份 3 遍 + 等待；链路未连接时静默丢弃 | 无线时延/丢键需真机验证（U2）；断连行为记为 D-08 |
| X11 | 键盘一直可用 | RF 空闲 360 s 或 USB 挂起约 1 s 进睡眠，关 LED 电源与 RF；唤醒/切链路/拨档/复位会 `break_all_key()` | 睡眠后状态灯灭；影子/消费栈可能失同步（D-10、U3/U4） |
| X12 | 适配只需改 keymap | 原厂固件已有 EEPROM（4 KB 模拟）、4 KB RAM 缓存、16 KB RAM、24 个自定义键码、`TAP_CODE_DELAY=8` | 预算与钩子顺序按 D-09/D-11 处理；Vim 状态放 RAM（H32） |
| X13 | 5.8.8 的 EEPROM 容量检查 | 4 KB 逻辑 EEPROM；16 层动态键图需 3264 B，余 ≈788 B 宏区（>100 B 下限） | 可容纳 16 层；不宜再增大（E12） |
| X14 | 原厂 Fn 层是唯一的原厂基准 | `default` 与 `via` 两套 keymap 的 Fn 层不同：via 去掉 `RGB_TEST`/`BAT_NUM` | 适配需选定基准；建议以 `default` 为准（D-06） |

---

## 4. 未验证项（真机验证清单）

| # | 项目 | 现状 | 怎么验（判定标准） |
|---|---|---|---|
| U1 | 全命令宿主效果 | 未验证 | 在 macOS 与 Windows 各一套：VSCode、浏览器（地址栏/输入框）、终端；逐条执行 B7-B25 的命令，录屏 + 帧日志（host_frame）双记录；Normal 移动/删除行数、Visual 选区、`p/P` 落点必须与 README 一致 |
| U2 | 无线 6dd/9dd 时延与丢键 | 未验证 | BLE1 与 2.4G 各 10 次：`6dd`/`9dd` 计时（毫秒）并核对删除行数；观察 UART 阻塞（`rf.c:549-579` 三重发送）是否导致丢报告或卡顿；与 USB 档对比 |
| U3 | 睡眠唤醒后的状态一致性 | 未验证 | RF 档静置 6 min、USB 档挂起 → 按任意键唤醒；检查修饰影子（Shift/Ctrl 是否残留）、消费栈、层状态、状态灯恢复；`break_all_key()`（`sleep.c:89`）后 glue 需自行复位 |
| U4 | 链路切换/拨档/复位后的状态 | 未验证 | 无线档 `右Alt+Q/W/R` 切 BLE、拨 DEV/SYS 拨档、`DEV_RESET` 长按 3 s、USB 插拔；检查是否卡在 NORMAL、是否残留修饰、是否误发键 |
| U5 | 灯光 8 色观感与优先级 | 未验证 | 在明亮/暗光下看 Esc/Space 锚点（V=128/64）；`RGB_TOG` 关闭后确认无状态灯（已知限制）；`Fn+B` 电量条覆盖数字行、`Fn+V` 自检时的表现；确认 84 号灯不亮 |
| U6 | 右 Alt+Q/W/R/T 与长按副作用 | 未验证 | USB 档（应无效）、无线档（短按切链路、长按 3 s 重新配对）；确认右 Alt 仍不产生 RAlt/RGui |
| U7 | VIA 层隔离 | 未验证 | 用 VIA 连接，确认可见层数（count=16 时 0-15）；手工改层 8-15 后 Vim 是否异常；若采用 QMK 补丁方案，确认 VIA 仍只显示 0-7 |
| U8 | Caps=Ctrl 的宿主组合 | 未验证 | macOS：`Ctrl+Space`（输入法）、`Ctrl+Tab`、`Ctrl+←/→`、`Ctrl+Click`；Windows：`Ctrl+Shift+Esc` 等；确认 `Fn+Caps` 仍是 Caps Lock |
| U9 | VIM_FN 与侧灯层 4 的交互 | 未验证 | Vim 模式下按住 Fn → `Fn+M` 进层 4 → 调侧灯 → 松 M/松 Fn（两种顺序）；确认回到原模式层且灯效正常 |
| U10 | 固件尺寸与 RAM 余量 | 未验证 | 编译后看 size（128 KB flash / 16 KB RAM；其中 EEPROM 缓存 4 KB）；压测 `64` 字符计数插入 ×3、消费栈 32 项、多行选择 100 跨度，确认不重启/不死机 |
| U11 | Shift+Esc 左右差异 | 未验证 | macOS/Windows 各测左 Shift+Esc（应出 `~`）与右 Shift+Esc（应出 `` ` ``，且不残留右 Shift） |
| U12 | 鼠标模式细节 | 未验证 | `Space` 按住拖动/单击、方向键移动（含 ↑）、`Shift+J/K` 滚轮、退出后 `Ctrl` 重识别；确认方向键不退出鼠标模式 |
| U13 | 2.10.2 同 scan 场景 | 未验证 | 快速同 scan 按 Shift+4（`$`）、Shift+6（`^`）、Shift+J/K（滚轮）、Shift+V（VLINE）、Shift+dd（`dd` 与 Shift 同 scan）；每项 20 次，要求 0 失败 |
| U14 | 宿主编辑器差异 | 未验证 | `Home`（smart home）、`Shift+Enter`（2.7.1 `o/O`）、`Ctrl+X` 在目标应用的行为；确认 `o/O` 新行、`cc` 留空行、`dd` 不多留空行 |
| U15 | 250 动作上限与 100 选区跨度 | 未验证 | 构造超长命令（如 `100j`、`250x`）与文档首/末行边界，确认不越界、不多个空行、不丢键 |
| U16 | 断电/复位后的层状态 | 未验证 | 无线档拔电池/复位后再连，确认默认层回到拨档对应档、Vim 默认开启且为 Insert（运行期状态不写入 EEPROM，见 H32） |

---

## 5. 已知偏差

| 编号 | README 说 | 本键盘做成/必须做成 | 处置建议 |
|---|---|---|---|
| **D-01** | 1.2.3：`DYNAMIC_KEYMAP_LAYER_COUNT = 8`，动态键图只管 0-7，8-15 静态隔离；`LAYER_STATE_32BIT = yes` | 本仓库的 QMK（2024 年版）把 `MAX_LAYER` 绑成动态层数，且 count≤8 时强制 8 bit 层状态；含 16 层的静态 keymap 会触发静态断言。**本键盘必须用 count=16（最小可行值，16 bit 状态）**，此时 VIA 可编辑 0-15 | 方案 A（推荐，零 QMK 改动）：`count = 16`，在 VIA/文档中约定「层 8-15 只读、勿改」，并把 1.2.3 的「8 层」标为待人工裁决的规格冲突；方案 B（严格合规）：给 QMK 打 3 处小补丁（`action_layer.h` 自动位宽条件、`MAX_LAYER` 可覆盖、`keymap_introspection` 断言用 32 位上限），保留 count=8 与 32 bit。**改 README 需人工确认（5.1）** |
| **D-02** | 3.3.1：`Space` = 电量 | `BAT_SHOW` 是开关式保持，不是按住显示；USB 档固定显示 100%，只有无线档是真实电量 | 文档标注「USB 档电量无意义」；如需按住显示可改 glue 在 press/release 切换 `f_bat_hold`（但会改动原厂键语义，需确认） |
| **D-03** | 3.3.1：`Q/W/R/T` = 蓝牙 1/2/3 + 2.4G | 仅无线档生效；USB 档按键无反应；长按 3 s 触发重新广播配对（原厂长按机制） | 文档标注；如需 USB 档也能切，需要 glue 先切 `link_mode` 再调原厂命令（改动原厂逻辑，风险高，建议不做） |
| **D-04** | 2.1.3：两档 BASE 的 Caps 都映射左 Ctrl；3.4：原厂 Fn 层 Caps 保持原厂 | BASE 0/2 需从 `KC_CAPS` 改 `KC_LCTL`；原厂 Fn 层 1/3 的 Caps 格是透明，会落回 BASE 变成 Ctrl | 在 Fn 层 1/3 的 `(3,0)` 显式写 `KC_CAPS`，恢复原厂 Caps Lock；该项不改变原厂 Fn 其它键 |
| **D-05** | 2.1.5：8 色灯光状态 | 只能用键灯 0-83；索引 84 被 `ansi.c:711` 强制熄灭；侧灯 12 颗被原厂占用；RGB 关闭/USB 挂起时无状态灯；`BAT_NUM`/`RGB_TEST` 会覆盖状态色 | 按 §2.6.2 的 Esc+Space 双锚点实现；在 README/说明中标注「状态灯依赖 RGB 开启」与「侧灯不参与」；如需全键盘染色，用 §2.6.3 备选（需产品裁决） |
| **D-06** | 5.6/3.4：原厂 Fn 层为唯一基准 | 仓库有 `default` 与 `via` 两套 keymap，Fn 层不同（via 去掉了 `RGB_TEST`/`BAT_NUM`） | 适配以 `keymaps/default/keymap.c` 为基准（保留原厂全部 Fn 功能），VIA 版另外派生 |
| **D-07** | 4.2/2.10.2：方向键可按物理位置解析 | `↑` 的矩阵位是 `(4,14)`，与底排 `(5,13)(5,14)(5,15)` 不同行 | 方向键映射一律按 `record->event.key` 的 row/col 查 BASE，禁止按「底排连续 4 键」假设 |
| **D-08** | 5.8.1：无队列、命令只在 press 执行 | 无线链路未连接时 `uart_send_report()` 直接 return，报告被静默丢弃（`rf.c:597-600`） | 链路断开时命令会「看起来执行了但宿主没收到」；在说明中标注，不做重发（重发会违反无队列/键数预算） |
| **D-09** | 5.5：键码预算按固定键数 | `TAP_CODE_DELAY = 8`（`config.h:37`）使 `tap_code()` 每条多等 8 ms；无线每份报告再加约 1.6 ms（3 遍发送 + 200 µs 等待，`rf.c:549-617`） | glue 的成对发键用 `register_code/unregister_code`（或自建无延迟 tap），不要用 `tap_code16`；若用 `tap_code`，60 报告 ≈ 0.1 s（UART）+ 8 ms×键数，需 U2 实测 |
| **D-10** | 1.2.4/2.1.5：状态在切层/按键之外保持 | 睡眠会关 LED 与 RF；唤醒/切链路/拨档/复位调用 `break_all_key()` 清修饰与报告 | glue 在 `break_all_key` 后需复位影子/消费栈（无法挂回调，可在 housekeeping 检测 `no_act_time`/链路变化，或包装原厂函数）；状态灯睡眠期间不亮，属预期 |
| **D-11** | 3.3.1：层 15 其它键吞掉 | glue 钩子在 `process_record_user`（`ansi.c:446`），早于原厂对 `LNK_*`/`MAC_*`/`SIDE_*`/`BAT_*`/`DEV_RESET`/`RGB_TEST` 的处理 | glue 必须放行 H31 的 24 个自定义键码（`QK_KB_0`~`QK_KB_23`），否则层 15 的蓝牙/电量/鼠标入口以及原厂 Fn 的侧灯/复位全部失效 |
| **D-12** | 2.1.5：状态色稳定显示 | `BAT_NUM`（键灯 20-29）与 `Fn+V` 自检（整屏）优先级高于状态色，会临时覆盖 | 视为「用户主动操作优先」，文档标注即可；不需要改原厂显示逻辑 |

---

## 附录 A　本键盘层表（0-15）

| 层 | 本键盘用途 | 状态 |
|---|---|---|
| 0 | Mac BASE（拨档 Mac） | 原厂，需改 Caps→LCtrl（D-04） |
| 1 | Mac Fn（`MO(1)`） | 原厂，Caps 格需补 `KC_CAPS` |
| 2 | Win BASE（拨档 Win） | 原厂，需改 Caps→LCtrl |
| 3 | Win Fn（`MO(3)`） | 原厂，Caps 格需补 `KC_CAPS` |
| 4 | 侧灯控制层（Fn+`M` = `MO(4)`） | 原厂，保留 |
| 5-7 | 空 | 可作 VIA 空层 |
| 8 | NORMAL | 待实现 |
| 9 | D_OP | 待实现 |
| 10 | C_OP | 待实现 |
| 11 | Y_OP | 待实现 |
| 12 | VISUAL | 待实现 |
| 13 | VLINE | 待实现 |
| 14 | MOUSE | 待实现 |
| 15 | FUNCTION（右 Alt 按住） | 待实现 |

## 附录 B　键位 / 矩阵位置 / LED 索引对照

格式：`LED 索引·键名·矩阵(行-列)`。LED 索引即 `rgb_matrix.layout` 的数组下标（灯链顺序），不是矩阵行序。

| 物理行 | 对照 |
|---|---|
| 功能行 | 0·Esc·0-0 / 1·F1·0-1 / 2·F2·0-2 / 3·F3·0-3 / 4·F4·0-4 / 5·F5·0-5 / 6·F6·0-6 / 7·F7·0-7 / 8·F8·0-8 / 9·F9·0-9 / 10·F10·0-10 / 11·F11·0-11 / 12·F12·0-12 / 13·Print·2-14 / 14·Ins·0-15 / 15·Del·0-14 |
| 数字行 | 30·`` `~ ``·1-0 / 29·!1·1-1 / 28·@2·1-2 / 27·#3·1-3 / 26·$4·1-4 / 25·%5·1-5 / 24·^6·1-6 / 23·&7·1-7 / 22·*8·1-8 / 21·(9·1-9 / 20·)0·1-10 / 19·`-`·1-11 / 18·+=·1-12 / 17·Backsp·1-13 / 16·PageUp·1-16 |
| Q 行 | 31·Tab·2-0 / 32·Q·2-1 / 33·W·2-2 / 34·E·2-3 / 35·R·2-4 / 36·T·2-5 / 37·Y·2-6 / 38·U·2-7 / 39·I·2-8 / 40·O·2-9 / 41·P·2-10 / 42·`{[`·2-11 / 43·`}]`·2-12 / 44·反斜杠键·2-13 / 45·PageDn·2-16 |
| A 行 | 59·Caps·3-0 / 58·A·3-1 / 57·S·3-2 / 56·D·3-3 / 55·F·3-4 / 54·G·3-5 / 53·H·3-6 / 52·J·3-7 / 51·K·3-8 / 50·L·3-9 / 49·`:`·3-10 / 48·`"`·3-11 / 47·Enter·3-13 / 46·Home·1-15 |
| Z 行 | 60·Shift·4-0 / 61·Z·4-2 / 62·X·4-3 / 63·C·4-4 / 64·V·4-5 / 65·B·4-6 / 66·N·4-7 / 67·M·4-8 / 68·`<,`·4-9 / 69·`>.`·4-10 / 70·`?/`·4-11 / 71·Shift·4-13 / 72·↑·4-14 / 73·End·2-15 |
| 底排 | 83·Ctrl·5-0 / 82·Opt/Win·5-1 / 81·Cmd/Alt·5-2 / 80·Space·5-6 / 79·Alt 位·5-9 / 78·Fn·5-10 / 77·Ctrl·3-14 / 76·←·5-13 / 75·↓·5-14 / 74·→·5-15 |
| 不可用 | 84·无矩阵位（`ansi.c:711` 强制熄灭） |

## 附录 C　基线哈希与 QMK 引用

源码基线（`keyboards/nuphy/air75_v2/ansi/`，2026-12-04 22:22 CST，SHA-256）：

| 文件 | SHA-256（前 16 位） |
|---|---|
| `ansi.c` | `e1572d9c91e03941` |
| `ansi.h` | `48cd4cf4ce3ae1ce` |
| `config.h` | `5749525a8aa92527` |
| `keyboard.json` | `770b92baebe19678` |
| `rules.mk` | `dae7ebb2e58f9c17` |
| `side.c` | `da5865215e1e4656` |
| `side_driver.c` | `d2596be1c37f3cd9` |
| `side_table.h` | `370f3a0aae3b5ddb` |
| `sleep.c` | `33e399b96963af7c` |
| `rf.c` | `070d90774568d65c` |
| `rf_driver.c` | `93d01eb465cd0bf3` |
| `keymaps/default/keymap.c` | `72b71b737af43829` |
| `keymaps/via/keymap.c` | `e0eb517184aea045` |

本报告引用的 QMK/平台事实：

| 事实 | 位置 |
|---|---|
| 层状态位宽自动推导、`MAX_LAYER` 绑定动态层数 | `quantum/action_layer.h:25-43,49-69` |
| 静态 keymap 层数断言 | `quantum/keymap_introspection.c:18,29` |
| 动态键图 EEPROM 布局与宏区下限断言 | `quantum/dynamic_keymap.c:30-98` |
| eeconfig 头部尺寸与 user datablock | `quantum/eeconfig.h:32-51,72,92` |
| 模拟 EEPROM 页大小/页数/逻辑容量 | `platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash_defs.h:30,33,108` |
| 模拟 EEPROM 的 4 KB RAM 缓存 | `platforms/chibios/drivers/eeprom/eeprom_legacy_emulated_flash.c:153` |
| STM32F072 使用 legacy emulated flash | `builddefs/common_features.mk:212-217` |
| 总 EEPROM 字节数 = FEE 逻辑容量 | `platforms/eeprom.h:58` |
| Flash/RAM 容量 | `lib/chibios/os/common/startup/ARMCMx/compilers/GCC/ld/STM32F072xB.ld:22,30` |
| `rgb_matrix_set_color` 不缩放亮度 | `quantum/rgb_matrix/rgb_matrix.c:146-148` |
| 指示器仅在 effect≠0 时渲染 | `quantum/rgb_matrix/rgb_matrix.c:364-378,388-394` |
| `raw_matrix` 全局可读 | `quantum/matrix_common.c:22`；`quantum/matrix.c:66` |
| `tap_code` 的 `TAP_CODE_DELAY` 等待 | `quantum/action.c:1010-1022` |
| 所有按键事件先走 `process_record` | `quantum/action.c:122-128` |
| VIA 隐含 `DYNAMIC_KEYMAP_ENABLE` | `builddefs/common_features.mk:627-628` |
| 本键盘 `_kb → _user` 委托 | `ansi.c:445-448` |
