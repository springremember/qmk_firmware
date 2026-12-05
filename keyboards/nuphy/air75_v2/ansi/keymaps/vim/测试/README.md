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
make all                 # §5.2 六件套：selftest / static / host / compile / device / coverage
make static / host / selftest / compile
```

## 2. 目录与文件

| 路径 | 作用 |
|---|---|
| `run-all.sh` | 一键入口：自检 → 静态 → 主机 → raw → 矩阵 → 编译门禁（可选变异），输出 PASS/FAIL 与退出码 |
| `Makefile` | README §5.2 入口：`make all` = `selftest / static / host / compile / device / coverage`；另有 `all-matrix`、`all-mutation`、`all-full` |
| `门禁/真机清单.sh` | `make device`：从承接报告 §7 生成 V01-V20 的 UNVERIFIED 清单与状态文件 |
| `门禁/覆盖率.sh` | `make coverage`：gcc `--coverage` 构建 + 跑全部主机用例 + gcov 报告 |
| `验收/真机清单.md`、`验收/真机清单.status` | 真机清单与逐项状态（全部 UNVERIFIED） |
| `覆盖率/覆盖报告.md` | 主机测试行覆盖率报告（实现 .c 逐文件 + 加权总计） |
| `静态检查/static_check.py` | 解析 keymap 层表/配置/源码，逐项断言规格（`S-*` 规则） |
| `主机测试/stub/` | 自建 QMK stub 头（纯 C；键码由 QMK 源自动生成，`gen/` 可重生成） |
| `主机测试/harness/` | QMK 运行时 stub + 帧记录 + 帧级断言 + 矩阵注入（含同 scan 构造） |
| `主机测试/cases/` | 用例集（`H-*`，按 README 章节分文件；`cases_gaps.c` 为第 8 步补漏，`cases_matrix.c` 为组合矩阵） |
| `主机测试/harness/raw_off.c` | `-noraw` 变体：强符号覆盖 raw 钩子，模拟无矩阵几何 |
| `主机测试/harness/harness.c`（process_record_kb 桩） | 复刻原厂 `_kb → _user` 链：user 放行后 QK_KB 由原厂消费并记录 |
| `基线/组合矩阵.txt` | 组合矩阵基线（256 条：模式 × 修饰 × 键 × count，X-16） |
| `基线/基线更新记录.md` | 基线更新原因与差异逐条判定（评审修复导致的预期变化，非回归） |
| `门禁/变异测试.sh` | 变异门禁：实现副本上 ≥5 处独立破坏，要求被测试捕获并记录 |
| `变异/变异记录.md`、`变异/工作/` | 变异记录与持久工作副本（实现原文不动） |
| `主机测试/test_main.c` | 用例注册 / fork 隔离 / 统计 / 退出码 |
| `编译门禁/compile_gate.sh` | 真实 ARM 工具链编译指定 keymap（默认独立构建目录 `.build_atest`，避免与并行开发的主构建互相覆盖），断言产物大小、`keymaps` 16 层、`layer_state` 32 位、关键符号 |
| `日志/` | 运行日志（持久） |
| `主机测试/产物/` | 主机测试二进制（持久） |

## 3. Make 目标（README §5.2）

```bash
make all            # selftest / static / host / compile / device / coverage（§5.2 规定）
make all-matrix     # all + 组合矩阵基线（X-16）
make all-mutation   # all + 变异门禁（9 处破坏，要求全部变红）
make all-full       # all + matrix + mutation
make device         # 生成 验收/真机清单.md + .status（全部 UNVERIFIED，不得当 PASS）
make coverage       # 生成 覆盖率/覆盖报告.md（gcc --coverage + gcov）
```

说明：`device` 成功只代表「清单已生成」，不代表真机通过；`coverage` 成功要求覆盖率变体
用例全绿并产出报告。

## 4. 判定口径

- 静态检查：每条规则 PASS / FAIL / WARN；WARN 不计入 FAIL。
- 主机测试：每个用例在独立子进程中执行，逐帧断言「键码 + 修饰 + 顺序 + 帧数」；
  失败输出规则 ID、期望串、实际帧列表。
- 编译门禁：`make` 返回 0 + 产物大小 + 符号断言；宿主无 `arm-none-eabi-gcc` 时
  输出 **BLOCKED**（退出 3），**不得当成 PASS**。
- 功能套件要求 **0 FAIL**；编译门禁要求 PASS。
- 「零帧」= 该窗口内没有任何键/消费/鼠标动作帧（纯修饰帧允许）；
  `EXPECT_TOTAL_ZERO()` 才是字面零帧。

## 5. 主机夹具（stub）要点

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
- raw 缺失回退：`make raw` 编译 `-noraw` 变体。当前实现内部直接静态 `raw_scan()`、不走
  `vim_platform_raw_*` 弱钩子（建议实现恢复钩子路径），夹具改用 `-Wl,--wrap=vim_key_at`
  让候选修饰位不可观测，验证「顺序路径以影子为准、同 scan 退回顺序语义」。
- 原厂链：`-DHOST_TEST` 已从主机构建移除，实现走真实 `process_record_kb` 链（夹具提供桩）：
  QK_KB 的 press/release 成对交原厂（Mac F3=MAC_TASK 不残留按下）。
- 组合矩阵：`host-tests --matrix-check` 比对 `基线/组合矩阵.txt`，任何签名变化为 NEW-FAIL。
- 变异门禁：`./门禁/变异测试.sh`（或 `run-all.sh --with-mutation`）在副本上做 9 处破坏
  （5 处 keymap + 4 处 glue/状态机：重识别截断、Esc 判定、和弦丢修饰、鼠标不重识别），
  记录「破坏点 → 红掉规则」，实现原文哈希不变。
- 原厂链：主机夹具提供 `process_record_kb` 桩（先 user、后原厂 QK_KB 消费），
  `H-GAP-03` 走真实 `VIM_PASS → op_pass → vim_reparse`，`H-GAP-03b/04` 验证原厂码交回。
- 每个用例 fork 独立执行：实现内部静态状态天然隔离，单用例崩溃不拖垮套件。

## 6. 最近一次运行（2026-12-05，A 版门禁全绿）

| 套件 | 结果 | 说明 |
|---|---|---|
| 夹具自检 | PASS 7/7 | 夹具自身语义可信 |
| 静态检查 | PASS 124 / FAIL 0 / WARN 1 | 按 README §2.10.3 语义归一化；S-8-08 只扫被测实现（排除 测试/测试-乙/文档/备份/out/日志）；WARN 为「存在 matrix_scan_user，仅允许状态复位」 |
| 主机测试 | PASS 224 / FAIL 0 | 全绿；含第 8 步 11 条、复审-1 10 条、复审-3/4 13 条（QK_KB 成对/重识别、鼠标往返 Insert 会话保常、Visual 纵向/词动作后 y 回位、3dl 必须删 3 字符、Normal+count Esc、VLINE 4/6 与 $/^ 区分） |
| raw 回退 | PASS 2/2 | 无矩阵几何时顺序路径用影子、同 scan 退回顺序语义 |
| 组合矩阵 | PASS（256 条，NEW-FAIL=0） | 模式×修饰×键×count 交叉基线（X-16）；基线随复审-1 实现修复更新，6 条差异均为预期变化、非回归，详见 `基线/基线更新记录.md` |
| 变异门禁 | PASS 9/9（109 条用例变红） | 5 处 keymap + 4 处 glue/状态机破坏全部被捕获，见 `变异/变异记录.md` |
| 真机清单 | 生成 20 项，全部 UNVERIFIED | 不当作 PASS；交付前逐条实测或书面接受 |
| 覆盖率 | 加权行覆盖率 91.44%（1571/1718） | `覆盖率/覆盖报告.md`；见 `覆盖率/覆盖报告.md`（逐文件行覆盖率） |
| 编译门禁 | PASS 1/1 | 容器 `qmk-air75` 实测：`vim` 编译通过，bin 75784 B；`keymaps` 符号 3264 B（16 层）、`layer_state` 4 B（32 位）、`process_record_user`/`vim_*` 已链接（日志 `日志/compile-vim.log`） |

结论：`./run-all.sh --no-compile` 退出码 0（夹具自检 / 静态 / 主机全部 PASS），
容器内编译门禁 PASS；日志见 `日志/run-20261205-084*-vim.log`、`日志/compile-vim.log`。
（换实现可跑 `./run-all.sh --keymap vim-a` / `vim-b`。）

## 7. 当前状态与红灯说明

第 4 步要求「功能未实现时必须红灯」。本套件已实测过红灯阶段（功能缺失/行为不符时
静态与主机会逐条 FAIL），当前 `keymaps/vim` 实现补全后已全绿。红灯机制仍然是：


- 若 `keymap.c` 缺失或编译不过 → 主机测试**编译失败**，`run-all.sh` 汇总为 FAIL；
- 若层表/键位未按规格写 → 静态检查逐条 FAIL（精确到 `S-*` 规则）；
- 若行为未实现 → 主机用例逐条 FAIL（精确到 `H-*` 规则）。

这些红灯来自「功能不存在」，不是写错测试制造；实现补全后同一套测试应转绿。

## 8. 测试范围边界

- 主机测试只覆盖「按键事件 → 层 → 发键」链路；无线 UART 时序、侧灯、EEPROM、
  睡眠/唤醒、宿主真实剪贴板行为不在主机层（属真机清单，标 UNVERIFIED）。
- 同 scan 补判依赖实现读取 `raw_matrix`（`extern matrix_row_t raw_matrix[MATRIX_ROWS]`）；
  夹具提供该符号与 `matrix`/`raw_matrix` 双快照。
- 真机清单（README §5.6 / TESTING §11）不在本套件内，交付前须逐条勾选或标
  UNVERIFIED，不得默认为 PASS。

## 9. 宿主语义回放（P0-1，验收层）

> 2026-12-05 新增。A/B 主机测试仍是**实现级帧测试**；本节是**验收级语义测试**，两者都要过。

- 目录：`测试/语义/`（详见该目录 `README.md`）
- 链路：`trace_runner`（真实实现 + A 版夹具）导出 HID 帧 → `run.js` 在 Chromium `<textarea>` 中重放 → 断言最终文本 / 选区 / 剪贴板。
- 场景：12 个，覆盖 Visual 反向/纵向/词/行首/文档首、行级 `p`、Fn 层 Caps。
- 基线：HEAD（`fef72a6e8b`）为 **PASS=4 FAIL=8**，与第六轮 3 类真实缺陷一一对应（见 `语义/基线-HEAD.md`）。**红是预期**：它证明新验收层能捕获旧测试漏掉的行为错误；修复后必须转绿。
- 命令：
  ```bash
  make semantic                 # 断言模式（有 FAIL 退出 1）
  make -C 语义 trace            # 只编译追踪器
  node 语义/run.js --probe      # 只输出实测值
  ```
- 边界：仅 Chromium textarea；VS Code / macOS 原生控件 / 终端仍属真机清单；不替代 A/B 的 HID/层/预算测试。

## 10. P0 结构门禁（2026-12-05）

```bash
make snapshot        # 评审快照：实现源码 + 交付 bin 与 门禁/快照/HEAD.json 一致
make expectation     # 测试期望变更闸：改既有用例期望必须带 门禁/审批/*.json
make structure       # snapshot + expectation + semantic 三道一起跑
```

- 快照：`python3 门禁/snapshot_guard.py --create` 冻结；评审期间实现文件/交付 bin 变化即 FAIL。
- 审批：`python3 门禁/expectation_guard.py`；3dl 式“把红灯改绿”的改动会被拒绝。格式见 `门禁/审批/README.md`。
- 说明：`make structure` 当前会在 `semantic` 处红，这是已知基线，不是新故障；先修 P1 三个模型再转绿。

## 11. 测试规则 v2（规则框架 + 缺口登记）

- 主文档：`文档/测试规则-v2.md`（四层验证、287 条需求矩阵、44 个宿主场景、门禁/裁决/DoD）。
- 机器可读：`测试/规则/需求矩阵.csv`、`测试/规则/宿主场景.csv`；节汇总与场景目录见同目录 Markdown。
- 核心口径：**帧测试是必要非充分条件**；会改变文本/选区/剪贴板的命令必须有 SEM；`SEM 待补` 不是 PASS，旧矩阵的 ✅ 只代表帧/静态。
- 当前：287 条需求中 42 条 `SEM 部分`、40 条 `SEM 待补`；P0 12 场景 4 PASS / 8 FAIL。
- 变更：改既有测试期望必须带 `测试/门禁/审批/*.json`；README 变更后先重生成矩阵再改测试。
