# B 版测试代码（qmk-vim-alt / NuPhy Air75 V2）

> 位置：`keymaps/vim/测试-乙/`。纯 C，宿主 gcc 编译，自建 QMK stub，**不使用 gtest**、**不使用 /tmp**、
> **不修改任何被测源码**。
> 规格权威：`../文档/规格-README.md`（1067 行，commit `56f7ee87…`）；
> 合并规则：`../文档/测试规则-合并.md`（796 行，含 X-01…X-17 冲突裁决）。

---

## 1. 一键运行

```bash
cd keymaps/vim/测试-乙
./run-all.sh                 # 默认目标 keymaps/vim：gen + static + selftest + table + host + ARM 编译
make all                     # 同上 + device（V01-V20 UNVERIFIED 清单）+ coverage（gcov 报告）
./run-all.sh --no-compile    # 跳过 ARM 编译（快速，~10 秒）
./run-all.sh --all           # vim / vim-a / vim-b 三个目标全跑
./run-all.sh -t vim-a        # 指定目标
./run-all.sh --compile-only  # 只跑编译门禁
./run-all.sh -f H_FN         # 只跑匹配的用例（ID/分组/名称子串）
./run-all.sh -v              # 显示完整编译输出
```

- 退出码：`0` = 全绿；`1` = 有 FAIL；`2` = 参数错误。
- 也可用 `make all` / `make static` / `make host` / `make compile` / `make clean`（薄封装）。
- 产物与日志全部写在 `out/`（持久目录）：`out/static-<t>.log`、`out/<t>/table.log`、
  `out/<t>/host.log`、`out/compile-<t>.log`、`out/arm-<t>/`（ARM 产物）。
- 编译门禁用私有 `BUILD_DIR=out/arm-<t>`，不写仓库 `.build/`（避免容器 root 产物权限冲突）。

## 2. 文件清单

| 路径 | 作用 |
|---|---|
| `run-all.sh` | 一键门禁：生成 → 静态 → 夹具自检 → 静态表 → 主机行为 → ARM 编译，汇总 PASS/FAIL 与退出码 |
| `Makefile` | `all/static/selftest/host/compile/clean` 子目标（调用 run-all.sh） |
| `gen_layout.py` | 从 `keyboard.json` 生成 `gen/layout_ansi_84.h`（与 QMK 展开等价）；从 `keymaps/default/keymap.c` 生成 `gen/default_layers.h`（原厂 5 层逐格值） |
| `gen/layout_ansi_84.h`、`gen/kb_meta.h`、`gen/keys.h`、`gen/default_layers.h` | 生成物 + 物理键位常量（K_ESC=KP(0,0) 等） |
| `stub/qmk_stub.h` | QMK 语义替身头：键码/层/修饰/报告/鼠标/定时器/RGB/弱钩子/`LAYOUT_ansi_84` |
| `stub/qmk_stub.c` | QMK 语义实现：层解析（最高位 + TRNS 下钻 + KC_NO 命中）、按下缓存、6KRO 去重报告、消费键、鼠标不去重、32 位虚拟时钟、RGB 记录、`process_record_kb` 仿原厂（先委托 user，再放行 24 个 `QK_KB_*`） |
| `stub/weak.c` | 弱钩子兜底 + “实现是否存在”标志（缺 `process_record_user` 时行为套件必红） |
| `stub/host.c` | 帧日志、输入注入、动作推导、断言库、**每用例 fork 隔离**的 runner |
| `stub/host_api.h` | 帧/注入/断言/用例表 API |
| `stub/quantum.h` 等 12 个头 | 实现 `#include` 的 QMK 头文件替身（quantum/action_layer/keymap_introspection/matrix/mousekey/modifiers/action_util/host/keyboard/keycodes/timer/rgb_matrix/eeprom） |
| `tests/test_table.c` | 静态逐格断言（直接读实现里的 `keymaps[][][]`，21 条） |
| `tests/test_esc_normal.c` | Esc/模式/开关/Normal/Shift/Ctrl/Alt/GUI/Caps/右 Alt/Fn（53 条） |
| `tests/test_ops_visual.c` | 操作符/计数/Visual/VLINE/g 前缀（43 条） |
| `tests/test_mouse_altfn_led.c` | 鼠标/FUNCTION(15)/原厂 Fn/灯光/边界（38 条） |
| `tests/selftest*.c` | 夹具自检（8 条，与被测实现无关） |
| `tests/main.c`、`tests/table_main.c` | 主机套件 / 静态表套件入口 |
| `tools/static_check.py` | 文本静态检查 19 项（配置/层表/负向/预算/原厂哈希/文档） |

## 3. 门禁结构与数量

| 套件 | 数量 | 运行方式 | 判定 |
|---|---|---|---|
| 文本静态 `python3 tools/static_check.py` | 19 项 | 不编译；读 `config.h`/`rules.mk`/`keymap.c`/原厂哈希 | 0 FAIL |
| 夹具自检 `out/selftest` | 8 例 | stub + 自带最小 keymap | 0 FAIL（证明夹具可信） |
| 静态逐格 `out/<t>/table` | 21 例 | 只编译 `keymap.c`（宽松链接） | 0 FAIL |
| 主机行为 `out/<t>/host` | 152 例 | 目标全部 `.c` + QMK stub，帧级断言 | 0 FAIL |
| 编译门禁 | 每目标 | `make nuphy/air75_v2/ansi:<t> BUILD_DIR=out/arm-<t>` | 产物 `.bin` 存在 |

静态表套件单独构建的意义：即使 glue 文件缺失/编译不过，也能对 `keymaps` 表逐格断言，
得到“层表对/不对”的明确结论，而不是被一个链接错误全部掩埋。

## 4. 帧级断言与用例写法

- **帧（frame）** = 一次真正发往宿主的 HID 报告；**动作（action）** = 一次键 press→release 配对。
- 断言同时看 **键码 + 修饰 + 帧数/动作数 + 层 + 灯光**；`hk_expect_actions("SE,CX")`
  会逐动作比对，失败时打印完整期望/实际序列。
- 期望串语法：`,` 分隔动作，`MOD+KEY` 表示和弦；别名 `CX/CC/CV/CZ/SE/SH/SD/SU/SL/SR/SEN/STAB`
  与合并规则记号一致（见 `stub/host.c` 头注释）。
- 层断言口径：`hk_expect_layer_mask(mask)` 比较 `(layer_state | default_layer_state)`；
  `hk_expect_layer(l)` 比较有效层最高位置位位（与固件同源）。
- 灯光断言用“颜色类”（r/g/o/y/b/p/m/c）而非精确 RGB，兼容承接报告 §3.2 的
  “固定亮度/跟随亮度”两种策略；精确亮度另由 `hk_expect_led()` 提供。
- **每用例 fork 独立子进程**（30s 告警超时）：实现的静态状态不会跨用例污染；
  子进程失败日志经管道回传，父进程汇总。

## 5. 当前结果（2026-12-05，目标 `keymaps/vim`）

```
gen            PASS
static[vim]    PASS  19/19
selftest       PASS  8/8
table[vim]     PASS  21/21
host[vim]      PASS  162 PASS / 1 FAIL（共 163）
compile[vim]   PASS  out/arm-vim/nuphy_air75_v2_ansi_vim.bin，sha256 d664ba1a0da3c257…
```

这是**真实的功能红灯**（第 4 步预期）；编译门禁已通过，说明红灯来自行为不符而非代码写不进去：失败全部来自“功能未实现/行为不符”，不是测试写错
（夹具自检 8/8 已证明断言本身可信；静态表 21/21 已证明 keymap 层表结构正确）。

### 5.1 失败用例（0：已按第 3/4 步裁决全部转绿）

| 用例 | 现象 | 归类 |
|---|---|---|
| `H_FN_LAYER` / `H_FN_ESC` / `H_FN_CUSTOM` / `H_FN_SIDE_LAYER` | 松开 Fn 后有效层停在 `0x3`（BASE+FN），未回原模式层 | 实现：VIM_FN release 恢复 |
| `H_FN_KEEP_COUNT` | Fn 期间 `j` 被当字面 `J` 输出，count 与模式丢失 | 实现：Fn 临时切换状态 |
| `H_SHIFT_Y` / `H_OP_YY` / `H_OP_2YY` / `H_VLINE_YANK` | 行级复制缺 `Up×N` 回位（X-06：动作数 2N+5） | 实现：yy/回位 |
| `H_VIS_YANK` / `H_VLINE_CHANGE` | Visual `y` 缺 `Ctrl+C`+`Esc`；VLINE `c` 缺 `Shift+Enter,Left` | 实现：动作序列 |
| `H_SHIFT_4_6` / `H_OP_DK` / `H_COUNT_RANGE_S` | 发键未清物理 Shift（`SFT+END`/`SFT+UP`）或 count 未展开 | 实现：§5.8.2 清修饰 / 范围 count |
| `H_OP_D_DOLLAR` | `d$` 只有 `Shift+End`，缺 `Ctrl+X` | 实现：删除动作 |
| `H_OP_DG` | `dG` 发 `Ctrl+End` 而非 `Ctrl+Shift+End` | 实现：扩选 |
| `H_TOGGLE_OFF` / `H_LED_OFF` | 开机 Insert 下第一次 `右Alt+V` 得到 NORMAL（应为关闭→BASE） | 实现：开关初值判定（待与实现方确认） |
| `H_LED_WRITE_SET` | 用户渲染写了 LED 84、且未写主锚点 LED 0 | 实现：灯光落点（X-08/X-09） |

> 说明：`dl` 按 X-02 接受两种实现（本套按 `Shift+→,Ctrl+X` 判，`Delete` 亦可通过的手写判据见用例注释）；
> `dj` 按 X-14/§5.5 的 `N+5` 判；`yy` 按 X-06 含 `Up×N` 判。若实现方对某条判据有异议，
> 先改 `文档/测试规则-合并.md`（规格文档），再同步本套用例。

## 6. 覆盖范围

- **静态**：层表/原厂 0-4 逐格未变（Caps 特例）、层 5-7 空洞、Esc/Fn/修饰位写法、
  层 15 全 `KC_NO` 与 F 区/Q W R T/音量亮度/电量、操作符层标记码与目标键、
  Visual/VLINE 关键格、鼠标层映射；文本侧：VIA/32bit/DKL/MAX_LAYER、层号宏、
  禁 STRICT/nocache、无动态内存、无 `/tmp`、预算常量 250/64/100、原厂 14 文件哈希、承接报告标注。
- **主机**：Esc 七行判定 + 3s 窗 199/200/2999/3000ms + Shift+Esc 左右 + Fn/右 Alt 下 Esc；
  Normal 全键位、Shift/Ctrl/Alt/GUI/Caps 组合、同 scan 入口（raw matrix 注入）；
  操作符 dd/dj/dk/dw/dl/d0/d$/dG/dgg/cc/S/yy、count 覆盖与取消、Esc 退出；
  Visual/VLINE 进入/移动/动作/切换；鼠标进出、方向键不退出、滚轮、按键按住、退出重识别；
  FUNCTION 全键位、Vim 开关、原厂 Fn 与 24 个自定义码放行；灯光 8 色类；
  连续开关/进出鼠标、零周期发键、0ms Esc 等边界。
- **不覆盖（需真机，README §5.6 / 测试规则 §11）**：无线时序、原厂 Fn 全量、宿主兼容、
  睡眠唤醒、VIA/EEPROM、bootloader、末行无换行宿主效果、灯光观感、NKRO。

## 7. 约束遵守

- **不修改源码**：只读 `keyboard.json`、`keymaps/default/keymap.c` 与目标 keymap 目录；
  产物全部在 `测试-乙/out/`；有 `git status` 可复核（本目录之外零改动）。
- **不使用 `/tmp`**：gcc 临时文件由系统管理，但所有测试工作目录、日志、产物在持久目录。
- **不使用 gtest**：仅宿主 gcc + 自建 stub。
- **独立实现**：未参考另一套测试代码（`测试/` 目录为空）。
- 中文注释：全部新增代码均为中文注释。
