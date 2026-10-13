# NUT65 Vim 固件

基于 `qmk-vim-fn` 共享层的 NUT65 键盘固件，在 QMK 固件层面模拟 Vim 绝大多数功能，纯固件实现、无需任何系统层软件。目标系统：Windows / Linux（Ctrl 方案，非 Mac）。

> **版本 V2.53（当前）**：**修复真机缺陷 D29：tap 的按下/抬起可能落在同一个 USB HID 轮询帧（1 ms）** —— `vim_emit()` 里 `register_code(basic); unregister_code(basic);` 背靠背，两次 `send_keyboard_report()` 可能被同一轮询帧合并、端点缓冲被后者覆盖，主机只收到其中一份：收到 down ⇒ 卡键自动重复；收到 up ⇒ 该键没按下（`4yy` 的 `Ctrl+C` 不复制，粘贴出上一次的 1 行剪贴板）。修法：按下与抬起之间插入 `wait_ms(VIM_TAP_GAP_MS)`（默认 5 ms，= QMK `TAP_CODE_DELAY`；引擎发射器绕过了 `tap_code()`）。门禁：engine 984 断言、glue 10 套件（2724 断言，modifiers 447）、矩阵 677 例（PASS 481 / XFAIL 196）exit 0、变异 39 条（CAUGHT 37 / EQUIVALENT 2 / SURVIVED 0，新增 `d29-no-tap-gap` CAUGHT）。真机复验见 `qmk/on-device-checklist.md` §12（A12）。**刷机请用 V2.53**。
> **版本 V2.52（上一版）**：**修复真实缺陷：`Ndd`/`Nyy`/`Ncc` 在末行少选一行**。根因：`kv_emit_line_op()` 把 `Shift+End/Shift+→` 放在下移**之前** ⇒ 光标被末行夹取到行首 ⇒ 计数超过剩余行数时**少选最后一行**。真实后果：**`99dd` 清文件会留下最后一行**、`99yy` 复制不到最后一行。修法：改为**先下移 (n−1) 次、再补 `Shift+End/→`**（`yy` 的 `Shift+Down×n` 改 `×(n−1)`；光标回位保持 `Up×n`，因 `Shift+→` 会落到下一行行首）。同时修好宿主模型三处缺陷（Tab 无选区插到行首、末行 `j` 到幻影行、undo 恢复选区锚点）—— 这两组 bug 此前**互相抵消**，导致 11 条矩阵用例长期"假绿"。门禁：engine 984 断言、glue 10 套件、矩阵 677 例 exit 0、变异 38 条（CAUGHT 36 / EQUIVALENT 2 / SURVIVED 0）。**刷机请用 V2.52**。
> **版本 V2.44（已作废，含数据损坏）**：共享层 e5ad4e5 → 3b5df58。**修复 D25：`.` 现在能重复插入类修改**（含行首 `I`、行尾 `A`）。此前 `.` 只能重复 `x`/`dw`/`dd` 这类普通模式修改，插入类改动**完全不回放**（用户报「重复指令失效」）。两个根因：① 回放是引擎内部循环、没有 glue 转发，插入文本靠 `kv_kbd()` 返回 PASSTHROUGH 的路径失效 ⇒ 改为回放时由引擎直接 `kv_emit_tap()` 发进队列；② glue 退出插入的顺序是 `kv_cancel(); kv_set_mode();`，而 `kv_cancel()` 会清录制 ⇒ 提交点同时挂到 `kv_cancel()` 上。实测：`AX<Esc>.` 与真实 Vim 完全一致；`iX<Esc>.` 缓冲区一致（仅光标差，属已登记 D18）；`x.`/`3x.`/`dd.`/`xyy.`/`xw.` 无回归。门禁：engine 790 断言、glue 10 套件、矩阵 exit 0、变异 19 条（CAUGHT 18 / EQUIVALENT 1 / SURVIVED 0）。**刷机请用 V2.44**。
> **版本 V2.43（上一版）**：共享层 e5ad4e5 → 1b78cbf。**新功能：长按 Esc 直接进普通模式**（design §4.13）。现状死角：`Normal --Esc--> Insert` 会开 3 s 宽限窗口，窗口内再按 Esc 仍是**真 Esc**（为了让离开 shell 提示符时连按不被吞），于是窗口内**没有任何办法立刻回 Normal**。现规范：阈值 **200 ms 固定不配**；**Insert 下任何长按都进 Normal**（不看窗口开没开）；触发时**宿主什么都收不到**（只切模式）并清窗口；窗口内**短按行为完全不变**（真 Esc + 重置窗口）；无窗口的短按也不延迟。实现要点：`vim_keymap_common_task()` 在出货键盘上无调用点 ⇒ 判定在 **release 事件**上用事件时间完成；窗口内 press 先**扣住**（否则宿主已收到 Esc down 无法撤回），release 再判长/短，两者**成对被吞**、无孤儿 release。测试红→绿 `738/22` → `760/0`；新增 3 条变异全 CAUGHT（门禁 19 条：CAUGHT 18 / EQUIVALENT 1 / SURVIVED 0）。**刷机请用 V2.43**。
> **版本 V2.42（上一版）**：共享层 7be99d1 → c18917b。**首个真实源码级体积收益**：环形下标 `% EMIT_CAP` 改 `& EMIT_MASK`（`push`/`send_one` 在**每个键的热路径**上）。Cortex-M0 上 `int % 256` 对带符号被除数要生成符号修正，`& 255` 只需一条 `uxtb`；两处被除数恒非负 ⇒ **严格等价**，并用编译期静态断言锁死「`EMIT_CAP` 是 2 的幂」。实测：NUT65 固件 **83308 → 83292 B（−16 B）**，QK61 **77548 → 77508 B（−40 B）**。**更正**：早先的效率审计称「LTO 下源码级优化收益为零（四个候选 `.text` 逐字节相同）」，我据此转述过 —— 独立文档审计复测**推翻了这一条**，现已在 `qmk/engineering-spec.md` §5.1/§5.2 更正并分区标注（已实测 / 未复验勿引用）。门禁不变：engine 778 断言、10 个 glue 套件、矩阵 exit 0。**刷机请用 V2.42**。
> **版本 V2.41（上一版）**：共享层 b84d09d → 7be99d1。把带计数命令的键码预算从「**静默丢键**」改为「**确定性截断**」。发送队列 256 格，`emit.c` 满格时直接 `return`（丢键），丢的是**命令尾部** ⇒ 会留下「范围已选中却发不出 `Ctrl+X`」的**半截执行**，文档被以难以复现的方式改错。实测：不排空连发 `99dd`+`.`×3 应发 412 键、实发 256（丢 156）。现所有带计数发射器按 `kv_emit_room() = 250 − kv_emit_pending()` 与**自身每次重复成本**截断计数，保证 ①整条命令一定发完（尤其是改文档的那个键）②队列绝不到顶。**`pending=0` 时行为逐键不变**：把改动前后两个探针在 **446 条命令**上逐键比对 ⇒ **445 条逐字节相同**，唯一变化是 `v99w`（修前 257 键、本就超 256 封顶在丢键，现 250 键且完整）。测试红→绿：`715/63` → **`778/0`**（既有 633 条断言原样通过）；变异 31 处 **CAUGHT 29**（2 处为等价变异）。残余：预填 `pending ≥ 248` 时最小命令仍可能顶到 256、丢尾部纯装饰键（改文档键不丢），真实 1 键/ms 排空下不可达。**刷机请用 V2.41**。
> **版本 V2.40（上一版）**：共享层 112ded2 → b84d09d。删除死代码 `kv_emit_yank_to_eol`/`_n`（**0 调用者**，`Y` 实际走行级路径）。**NUT65 未开 LTO**，`--gc-sections` 并未回收它 ⇒ 固件 **82860 → 82840 B（−20 B）**；同一改动在 QK61（`LTO_ENABLE=yes`）上链接结果**逐字节相同**，故 QK61 不重发版本。这不是行为改动（633 断言 / 10 个 glue 套件 / 矩阵 exit 0 全部保持），收益纯粹是可读性与 20 字节。**刷机请用 V2.40**。
> **版本 V2.39（上一版）**：共享层 826eadf → f249503。修 **D24**（上一版登记的 `VBLOCK` 前半）：宿主光标带 +1 列偏移，`k` 会**保持**该列 ⇒ 字符级可视选区**左端比 Vim 右一列**，`vky` 复制的内容、`vkd` 删除的内容都不符（**缓冲区/寄存器可见**）：`vky`@(1,3) 模型 `' five six\nsev'`、Vim `'r five six\nseve'`。现 `k` 之前先 `Esc, Shift+Left` 把锚点翻到右端、光标落到 Vim 所在列，再 `Shift+Up×n`（`j` 不需要 —— 向下时光标在右端，宿主的「末字符之后」约定正好等于 Vim 的闭区间）。先用手工键序列在探针上比对 Vim 确认「只对 `k` 翻、不对 `j` 翻」，实现后前后对照 255 个 `v*k*`/`v*j*` 用例 ⇒ **44 FIXED / 0 REGRESSED**；变异 CAUGHT。`TOTAL 598 PASS 405 XFAIL 193 KNOWN-FAIL 0 NEW-FAIL 0`。**仍开放**：`VPASTE`（Vim 可视 `p`/`P` 会把被替换文本写进无名寄存器）。**刷机请用 V2.39**。
> **版本 V2.38（上一版）**：共享层 c54f693 → 826eadf。修 **D23**：**行可视**（`V`）的 Esc 落点。Vim 把光标送到**选区起点的行首**（最上行、列 0），宿主停在活动端行的**行尾**，紧接 `x`/`s` 会删掉换行并**并行** —— `V<Esc>x`@L1 模型 `L1L2\n…`、Vim `1\nL2…`（**数据损坏**）。现 DOWN 态补 `Up×off`、两态都补 `Home`。前/后探针对照 56 个 `V*` 用例 ⇒ **10 FIXED / 0 REGRESSED**。同时复核了 XFAIL 引用语义，修正 3 处张冠李戴（`yk`→FAILMOT、`vl-s-x`→D23 等），并如实登记 2 个**仍未修**的缺陷：`VBLOCK`（纵向选区宽一列）、`VPASTE`（Vim 可视 `p` 会写被替换文本进寄存器）。`TOTAL 598 PASS 403 XFAIL 195 KNOWN-FAIL 0 NEW-FAIL 0`。engine 633 断言、10 个 glue 套件全绿。**刷机请用 V2.38**。
> **版本 V2.37（上一版）**：共享层 853e04d → c54f693。修**D22**：纵向/词动作之后的 Esc 落点。`j`/`k`/`w`/`e`/`$` 只让 lo/hi 偏移失效，而「宿主光标比 Vim 光标右一列」在列方向仍然成立 —— Esc 的补偿此前依赖偏移有效，于这类动作后**完全不补**，宿主光标右一列：`vj<Esc>x`@列2 模型删掉 `four` 的 `r`、Vim 删掉 `u`（**缓冲区可见**）。现把该 +1 拆成独立比特 `s_v_rt1`（`v` 置位；`0`/`^`/`G`/`gg` 与 `h`/`l` 清零；纵向与词动作保持），Esc 条件改为 `s_v_rt1 || (!s_v_abs && s_v_end_r)`。前/后探针对照 106 个 `v*<Esc>*`/`vy*` 用例 ⇒ **22 FIXED / 0 REGRESSED**；变异均 CAUGHT；`vis-jEsc-x` 现已完全通过，从 XFAIL 摘除。`TOTAL 598 PASS 400 XFAIL 198 KNOWN-FAIL 0 NEW-FAIL 0`。engine 631 断言、10 个 glue 套件全绿。**刷机请用 V2.37**。
> **版本 V2.36（上一版）**：共享层 69e9011 → 853e04d。修两个**缓冲区可见**的光标缺陷（与 D11 `y` 光标同源，此前只处理了 n=1）：**D21** `y` + **带计数**的字符级动作，如 `3yl` 的动作是 `3l`、宿主右移 3 格，而回位只发了 **1** 个 `←` ⇒ 光标停在 c+2：`3ylp`@列0 模型 `oneone two three`、Vim `oonene two three`（寄存器对、缓冲区不对）；现回位改为 `←×n`。**D20** 真实 Vim 里可视 `y` 与 `Esc` 的落点**不同** —— `y` 到**选区起点**（最左端），`Esc` 留在**活动端**（最后一个选中字符**上**）；宿主光标在其**后**，故 `y` 补 `←×w`、`Esc` 只补 **1** 个 `←`：不补时 `vlyp` 会粘到错位置、`vll<Esc>x` 会删到下一个字符。与「只含 D21」的探针逐例对照 60 个 `vy*`/`v<Esc>*` 用例 ⇒ **40 FIXED / 0 REGRESSED**；3 条变异全部 CAUGHT。矩阵棘轮基线剪 6 条、XFAIL 摘 6 条：`TOTAL 599 PASS 399 XFAIL 180 KNOWN-FAIL 20 NEW-FAIL 0`。engine 628 断言、10 个 glue 套件全绿。**刷机请用 V2.36**。
> **版本 V2.35（上一版）**：共享层 cc94d68 → 69e9011。修复 `cc`/`S` 的**无名寄存器类型**（独立审查 P1-1）：旧实现只把行内容（不含行尾换行）纳入选区再 `Ctrl+X`，寄存器因此是**字符级**，随后的 `p` 会当字符级往**行内**粘 —— `cc<Esc>p`@L2 模型得 `L1\n\nL2L3\nL4`、Vim 得 `L1\n\nL2\nL3\nL4`（**缓冲区可见**）；`ccp`/`Sp`/`2ccp` 的寄存器内容也与 Vim 不一致。现与 `dd` 一样先把**行尾换行**纳入选区（寄存器行级），再补 `Shift+Enter` 造出 Vim 要求的空行、补 `←` 把光标退回空行 —— 两个要求同时满足。前/后探针对照 30 个 `cc`/`S` 用例：**21 修好、0 回归**；`cc`/`2cc`/`S`/`2S`/`ccp`/`Sp`/`2ccp` 在首/中/末行的**缓冲区与寄存器**均与真实 Vim 一致（残留仅 `cc<Esc>p` 的光标位置差异，行级粘贴的光标偏差，已文档化）。矩阵棘轮基线剪掉 11 个已修用例：`TOTAL 599 PASS 387 XFAIL 48 KNOWN-FAIL 164 NEW-FAIL 0`。**刷机请用 V2.35**。
> **版本 V2.34（上一版）**：共享层 82098e5 → cc94d68。修复**字符级可视模式的后向词动作**（D19，数据损坏）：按 `v` 后立刻按 `b`/`B` 时，宿主光标在 `hi`、Vim 光标在 `hi−1`，当 Vim 光标恰在**词首**时 `Ctrl+Shift+Left` 会回到锚点 → 半开选区塌成空 → 随后的 `d`/`x` **剪切整行**（`vbd`@列4 模型删掉整行，Vim 只删 `one t`）。现先 `Esc, Shift+Left` 把锚点挪到右端、宿主光标落到 Vim 光标，再 `Ctrl+Shift+Left×n`：`vbd`/`vby`/`vbbd`/`v2bd`/`vbBd` 在全部列的**缓冲区与寄存器**均与真实 Vim 一致（前/后探针对照 85 用例：44 修好、0 回归）。残留：先向右扩选再按 `b`（`vlbd`/`vwbd`）Vim 会**缩小**选区，本实现以右端为锚重建，方向正确但边界不精确（读不到词边界，固有，已文档化）。矩阵棘轮基线相应剪掉 6 个已修用例：`TOTAL 599 PASS 376 XFAIL 48 KNOWN-FAIL 175 NEW-FAIL 0`。**刷机请用 V2.34**。
> **版本 V2.33（上一版）**：共享层 4d94173 → 82098e5。一次**独立对抗审查**（隔离 worktree 重建探针 + 宿主模型 + 真实 `vim.tiny`，20 个变异）驱动的大批修复，其中两项是早前修复引入的**回归**：
> ①**计数命令撑爆发送队列（回归，数据损坏）** —— `X`/行级 `p` 由 1 键变 3 键后，`99X`/`yy99p`/`dd99p`/`99J` 达 297/294 键、封顶 256 并**静默丢键**（命令只执行一部分）。现 `x`/`X`/`s` 一次选中 N 个字符（N+1 键）、`p`/`P` 只定位一次、`NJ` 超预算截断：`99X`=101、`yy99p`=107、`99J`=248。
> ②**`Nx`/`NX` 寄存器只剩最后一个字符**（`3x` 得 `e`、Vim 得 `ree`）—— 同修，现取全部 N 个。
> ③计数 `p`/`P` 曾把副本**交错插入**，现只定位一次，`yy2p`/`dd2p` 缓冲区与 Vim 一致。
> ④**`y`+动作的光标前提是错的**：实测真实 Vim 把光标留在**被复制区间的起点**（`yh`→列−1、`yb`→词首），旧实现按“Vim 的 `y` 不移动光标”发回位键 ⇒ `yhp`/`ybp` 粘错位置；现 `h`/`b`/`B`/`0`/`^` 不发键。
> ⑤可视模式**大写 `P`** 曾被吞（只匹配小写）；⑥`J` 光标差一导致 `Jx` 删错字符。
> 另含本轮 D1/D12 修复：**字符级可视模式偏移状态机**（向左/向右越过锚点时重锚，`vhd`/`vwd` 等不再塌成空选区进而剪切整行）、缩进恒为整行（D4）、缩进后取消残留选区并回位光标（D6）、`x`/`X`/`s` 写剪贴板与 `p`/`P` 按寄存器类型定位（D7）、`dd` 纳入行尾换行（**首行不再留空行**）、`c`+行选动作光标退回空行。并把独立审查的 **599 用例矩阵**固化为仓库内常驻测试（`engine && make matrix-test`）。
> 测试：engine 621 断言、10 个 glue 套件全绿。**刷机请用 V2.33**。
> **版本 V2.32（上一版）**：`task` 传 `timer_read32`（审核 P2-5）+ readme 鼠标文档修正；V2.30/V2.31 为子模块指针同步与小修。
> **版本 V2.29（上一版）**：修正 `V gg j d` 把两行拼接的**数据损坏** —— `abs`（`G`/`gg` 之后）状态按**活动端所在边界**收边：`gg` 之后活动端是上边界用 `Shift+Home`（旧版误用 `Shift+End`，`V gg j y` 只得到 `\nL3\n`、`V gg j d` 会把两行拼接）。反向越过锚行仍是固有限制（已文档化）。
> **版本 V2.28（上一版）**：可视行模式重写为方向无关的按行语义（修复 `V k d` 拼接两行、`V gg y` 丢首尾正文、`V d` 只清正文、`V s` 只删 1 字符、`V y` 非 linewise、`V j` 漏长行末字符、`h`/`l` 改行范围、`V y` 后残留选区、`v`/`V` 不能互切）；并加行选跨度上限 100 行。
> **版本 V2.27（上一版，行选缺陷，建议升级）**：可视行模式修复 —— ①动作锚点改 `Shift+Home`（原先裸 `Home` 折叠选区，`V j y` 只复制一行）；②行选移动补 `Shift+End`（原先 `Shift+↓` 只到原光标列，长行漏选）。
> **版本 V2.26**（行选缺陷，建议升级）
> **版本 V2.25**（含 P0，勿刷）
> **版本 V2.24**：修正发布 —— v2.23 的归档误用旧共享层代码（release 提交早于子模块 bump），已重编归档为 v2.24 并删除 v2.23 标签；**刷机请用 v2.24**（含第 3 轮对抗审核的全部 P0/P1 修复）。
> **版本 V2.22**：第 2/3 轮审计修复 —— 可视输入作废统一（透传/CAG/myfn 三路径）、`gG` 不再误判为 `gg`、`g` 后接非法键按规格吞掉、Caps 重入/溢出/物理 Ctrl 三项 P0 修复；子模块 URL 修正。
> **版本 V2.21（上一版）**：审计修复 —— Caps 卡键（重入/溢出）与发错键（物理 Ctrl/层键）已修；可视计数上限 2 位、`0` 续接、`gg` 已实现。
> **版本 V2.20（上一版）**：`Caps` 触发改为 —— **按下即进入 Caps 模式**（不等 200ms）；**裸 `Caps` 单击无任何效果**；**`Fn`+`Caps` 单击开关 Vim**。
> **版本 V2.19（上一版）**：`Visual-Line`（`V`）—— 灯色改为**洋红 rose** `#FF0080`（与 Visual 紫 `#800080` 区分）；进入即选中**整行**（`Home`→`Shift+End`）；`y`/`d` 等动作后**退出可视**。
> **版本 V2.18（上一版）**：`Visual-Line`（`V`）灯色独立为**紫红** `#FF00FF`（与 Visual 的紫 `#800080` 区分）；见第四节。
> **版本 V2.16（上一版）**：`Caps` 长按改为 **Caps 模式**（规格见 qmk-vim-fn `caps/` 模块）：`1`–`0`/`-`/`=` = `F1`–`F12`（不带 Ctrl），其余键 = `Ctrl+键`，松开退出；不再临时进入 Normal（见第一节）。
> **版本 V2.15（上一版）**：引擎 `qmk-vim-fn`（子模块 `9fa2a24`，含共享层 `vim_insert_flash()`）。**V2.15 行为变更**：`Normal` 空闲按 `Esc` 回到 `Insert` 后 **Esc 灯与底部电量灯条转橙 `#FF8000` 3s**（与 Esc 宽限窗口同一计时），随后自动回 Insert 绿（见第四节）。

> **版本 V1.0（冻结）**：引擎锁定 `qmk-vim` `v1.0`（共享层 `qmk-vim-fn` 的前身，子模块 commit `62bb338`），myfn 约定（现位于 `qmk-vim-fn/fn/`）锁定 `v1.0`。踩坑/问题记录见 **第十七节**；V1.0 固件另存 `output/leku_nut65_vim_v1.0.bin`（避免被后续重构覆盖）。

## 一、模式与开关

### Vim 永久开启

Vim 模式**默认开启**，开机即处于 **Insert（打字）模式**。可通过 **`Fn`+`Caps` 单击**关闭/开启 Vim（关闭后固件进入"透传"状态，指示灯变红，其余键位均按厂商行为使用）；裸 `Caps` 单击无任何效果。

### 模式切换

| 命令 | 效果 |
| :--- | :--- |
| `i` / `a` / `A` / `I` / `o` / `O` | 进入插入模式（`i` 光标处、`a` 后移一格、`I` 行首、`A` 行尾、`o` 下一行新行、`O` 上一行新行） |
| `v` / `V` | 进入可视模式 / 可视行模式 |
| `Fn` + `Caps` **单击** | **开关 Vim 模式**（开=回到 Insert；关=进入透传，指示灯变红） |
| `Caps` **单击**（裸按） | **无任何效果**（不开关 Vim，也不进入 Normal） |
| `Caps` **长按** | **按下即进入 Caps 模式**（momentary，规格 `qmk-vim-fn/caps/`）：`1`–`0`/`-`/`=` = `F1`–`F12`（不带 Ctrl）；**其余键** = `Ctrl+键`（修饰键即 `Ctrl+修饰`）；松开 `Caps` 退出。**不改变 Vim 开关与模式**，Vim 关闭时同样可用 |
| `Esc` | 见下方 Esc 行为表 |

### Caps 长按模式（`F1`–`F12` + `Ctrl`）

**按下 `Caps` 即进入**（无需等待 200ms；若按下期间未按其它键就抬起，则撤销本次进入），松开退出；模式内按键**不经过 Vim 引擎**（Vim 开关/模式不变，Vim 关闭亦可用）。
规格与用例见 qmk-vim-fn 的 [`caps/readme.md`](qmk-vim-fn/caps/readme.md)、[`caps/testcase.md`](qmk-vim-fn/caps/testcase.md)。

| 模式内按键 | 发出 |
| :--- | :--- |
| `1` `2` `3` `4` `5` `6` `7` `8` `9` `0` `-` `=` | `F1`…`F12`（**不带 Ctrl**，Ctrl 也不按住） |
| **其余全部键**（含 `Enter`/`Space`/`Tab`/`Backspace`/方向键/字母/符号/修饰键） | **`Ctrl` + 该键**（`Shift` 按下即 `Ctrl+Shift`）；Ctrl 在第一个非 F 键按下时按住、最后一个松开时释放 |

> 别名冲突自担：`Ctrl+M`=Enter、`Ctrl+I`=Tab、`Ctrl+H`=Backspace、`Ctrl+[`=Esc。
> 模式内 `Esc` 发的是 `Ctrl+Esc`，不会触发 Vim 的 Esc 切换；**裸 `Caps` 单击无任何效果**，`Fn`+`Caps` 单击才是 Vim 开关。

### Esc 行为

| 操作 | 效果 |
| :--- | :--- |
| `Esc`（Insert，非宽限） | **进入 Normal（不发送 Esc）** |
| `Esc`（Insert，3s 宽限内） | 发送真实 Esc，留在 Insert，并**重置 3s 宽限** |
| `Esc`（Normal 空闲） | 发送真实 Esc，**回到 Insert**，并**开启 3s 宽限**；同时 Esc 灯与底部电量灯条转**橙** `#FF8000` 提示「已回到打字」，3s 后自动回 Insert 绿（窗口内再按 `Esc` 续期） |
| 多键 pending 时 `Esc` | 仅取消 pending，不发送键 |
| Visual / Visual Line 中按 `Esc` | 退出可视并回 Normal（含取消选区，不发送 Esc） |

> **Esc 宽限（3s）**：只由「Normal 空闲按 Esc 回到 Insert」开启，窗口内再按 `Esc` 会重置计时；
> 其余进入 Insert 的路径（开机、`Fn+Caps` 开启 Vim、编辑命令）**没有宽限**，也**不亮橙**。进入 Normal 现**只由 `Esc`** 负责（`Caps` 长按已改为 Caps 模式）。

### 电源开关（休眠 / 唤醒）

按 `fn/readme` §1/§5 约定实现：`Fn` + `L` 短按休眠，`Fn` + 右上角键是唯一唤醒组合。

| 操作 | 效果 |
| :--- | :--- |
| `Fn` + `L` **短按** | 进入深睡（关闭/省电，近似关机）。前置：无物理模式开关（NUT65 无）+ **非 USB 有线**；USB 有线时 → 空跑（吞键、不输出） |
| `Fn` + **右上角键**（`_BL` 为 `Delete`、`_MBL` 为 `Insert`，矩阵 `[0,14]`） | 唤醒，恢复无线模式；此为**唯一**唤醒组合 |
| 深睡中按其它任意键 | 仅瞬时唤醒 MCU，随即自动重回深睡（不会误开机） |
| 拔掉 USB 线 | 自动回到“切到 USB 前正在使用的无线设备”（如蓝牙 1），而非默认 2.4G |
| 插上 USB 线 | 自动进入有线模式；深睡中插线立即恢复有线 |

> 唤醒路径与厂商自动睡眠/唤醒（`wls.c`）保留；插/拔线自动切换沿用并增强原厂行为。
> 注：V1.0 的手动深睡组合 `Ctrl` + 右`Alt` + `Delete` 已于 v2.11 移除。右`Alt` 位实为鼠标键（`[4,10]`，长按 ≥200ms 才合成右`Alt`），故运行中按住该键 ≥200ms 再配 `Ctrl`/`Delete` 会作为普通 `Ctrl+Alt+Delete` 发给宿主。
> 注：`Fn+右上角` 唤醒后仍按着的 `Fn` 不会激活 `_FN` 层（该键在深睡中被吞），需松开重按。
> 注：厂商 `LPWR_TIMEOUT`（5min）的**自动省电深睡**与模块休眠仍保留「按任意键唤醒」，属另一机制；上文「唯一唤醒」仅约束 `Fn+L` 手动深睡。

## 二、功能清单

### 移动（motions）

- `h` / `j` / `k` / `l` — 左 / 下 / 上 / 右（方向键）
- `w` / `b` — 跳词首（系统 Ctrl+→ / Ctrl+←；`b` 回上一词首）
- `e` — 与 `w` 近似（系统词跳只能到词首，无法精确到词尾）
- `0` / `$` — 行首 / 行尾（Home / End）
- `gg` / `G` — 文档首 / 文档末（Ctrl+Home / Ctrl+End）
- `Ctrl+F` / `Ctrl+B` — 下翻页 / 上翻页（PageDown / PageUp）
- `-` / `+` — 上一行行首 / 下一行行首
- `Backspace` / `Space` — 左移 / 右移一格

### 行首行尾细节

- `^`、`W` / `B` / `E` 等需要读取文本内容的移动不精确，详见"已知局限"。

### 编辑（actions）

- `x` / `X` — 删除光标处字符 / 删除光标前字符（Del / Backspace）
- `r` — **不提供**（共享引擎未实现替换单字符；按下即普通透传）
- `R` — **不提供**（共享引擎未实现替换模式，见 qmk-vim-fn `vim/readme.md` §11；按下即普通透传）
- `s` / `S` — 改写当前字符 / 改写整行（近似 vim 语义）
- `c` / `d` / `y` + motion — 改写 / 删除 / 复制并移动（`cw`、`d$`、`yw`…）
- `cc` / `dd` / `yy` — 改写 / 删除 / 复制整行
- `C` / `D` / `Y` — 改写到行尾 / 删到行尾 / 复制到行尾
- `p` / `P` — 粘贴到光标后 / 前
- `u` / `Ctrl+R` — 撤销 / 重做
- `J`（Shift+J）— 合并下一行到当前行（End + Delete，不插空格）
- `.` — 重复上一次操作（有限范围录制，见"已知局限"）

### 数字前缀（Normal 模式计数器）

- Normal 模式数字键作计数器（VIM_NUMBERED_JUMPS），可配合行操作使用（如 `3dd`）。

### 查找与定制键

- `/` / `?` — 调用宿主搜索（Ctrl+F）

### 鼠标模拟（右 `Alt` 短按进出）

由**右 `Alt` 短按**切换（Insert/Normal/Visual 均可进出；长按 ≥200ms 仍是普通 `RAlt`）。

| 键 | 行为 |
| :--- | :--- |
| `h` `j` `k` `l` | 移动鼠标指针（按住连续移动） |
| `Shift+J` / `Shift+K` | 滚轮下 / 上 |
| `Space` | 左键：短按单击、长按（≥200ms）拖动 |
| `Enter` | 右键 |
| `Shift` | **不退出**（供滚轮组合） |
| `Ctrl` / `Alt` / `Gui` / 其它非修饰键 | 按下即退出，自动松开所有鼠标键/指针/滚轮，回原模式并重新识别该键 |

> 完整映射与优先级见共享层文档 `qmk-vim-fn/vim/readme.md` §8。旧版本"物理方向键 + Space + End"的实现已移除。
>
> **无线链路门控**：仅当 USB 有线或无线模块已连接（`MD_STATE_CONNECTED`）时才会产生鼠标报告；蓝牙/2.4G 瞬断的瞬间，方向键/空格/End 自动回落为 vim 原生行为，键盘保持可用，连接恢复后鼠标功能自动恢复。此门控用于防止厂商无线栈在模块未连接时发送鼠标报告导致的 smsg 队列洪泛死机（症状：所有按键失效、必须拨无线物理开关）。

## 三、grave：Shift + Esc 组合键

按住 `Shift` 再按 `Esc`（其它任何按键组合下 `Shift` 仍是普通 Shift）：

| 组合 | 输出 |
| :--- | :--- |
| 左 `Shift` + `Esc` | `~` |
| 右 `Shift` + `Esc` | `` ` `` |

> **右 `Shift` 特例（仅 Vim 开启时）**：为避免孤立 Shift 触发宿主输入法切换，右 `Shift` **单独按下/抬起不发送任何键**；
> 当它按住期间有别的键时才**临时补上左 Shift**（`右Shift+a` = `A`，`右Shift+Ctrl+C` = `Ctrl+Shift+C`），松开右 Shift 即撤下。
> Vim 关闭时右 `Shift` 与普通修饰键无异。
> 原先的「右 `Shift` + `1`..`0`/`-`/`=` = F1..F12」**已移除**（F 区改由 `_FN` 层提供）。
> `Fn` + `1`..`0` = `F1`..`F10`；`Fn` + `-`/`=` = `F11`/`F12`；`Fn` + `[`/`]` = 音量减/增（myfn 约定）。
> Insert 模式下数字键普通输入即可（原有的「右 `Ctrl`+数字 = F1~F10」已移除；NUT65 也没有右 `Ctrl`）。
>
> 底排 Space 右侧为**鼠标模式键（轻按）/ 右`Alt`（长按）** 与 `Fn`：Win 层为 `… Space, 鼠标/右Alt, Fn, ←, ↓, →`；Mac 层为 `… Space, 鼠标/右Cmd, Fn, ←, ↓, →`。

## 四、Vim 状态指示（RGB）

模式色作用于**底部 80 灯条**（LED 71–150，亮度 6%）以及 **`Esc` 键**（LED 56，亮度 60%）；其余键位跟随全局灯效。底部灯条与 `Esc` 每帧强制写色，覆盖厂商灯效，不受 RGB_MOD / RL_MOD 切换影响：

| 模式 | 底部灯条颜色 |
| :--- | :--- |
| Normal | 蓝 |
| Insert | 绿 |
| Visual | 紫 `#800080` |
| **Visual-Line** | **洋红 rose `#FF0080`** |
| Vim 关闭（透传） | 红 |

**回到打字提示（橙）**：`Normal --Esc--> Insert` 后 **3s 内**，`Esc` 灯与底部电量灯条改显**橙** `#FF8000`（替换 Insert 绿），之后自动恢复。判据与 `0`=不覆盖 的裁决都在共享层 `vim_insert_flash_color()`（vim 开 + 模式 Insert + Esc 宽限窗口未过期；窗口用 32 位计时，不会因 16 位回绕复活）；只有这一条路径触发，开机 / `Caps` 开启 Vim / `i`/`a`/`o`/`s`/`c` 等进入 Insert 的方式**不亮橙**。亮度与灯数不变（Esc 60%、底条 6% / 按电量）。

**底部灯条 = 电量指示（第一优先级，亮度 6%）**：80 颗底部灯中亮起的颗数固定由电量决定——从左右两端向中间熄灭，只保留中央与电量等比的灯段（如 50% 电量亮中央 40 颗）。模式/状态只影响该段灯的颜色（见上表），不影响亮灯数量。USB 有线（插线）时视为满电，底部灯条**全亮**。
> 侧灯（底部灯条两端角落小灯 10/11/13/14）不参与电量显示，恒熄灭。
> `Esc` 显示模式色（LED 56，亮度 60%）；`Caps`、`Delete`（原 Insert 位）无固定灯，参与全局灯效。
> 左 `Ctrl` 键位灯：厂商原在充电（红）/充满（绿）/低电（红闪）时长亮占用该灯，现已禁用——该键灯始终跟随 RGB 动画（动态），无需任何设置。电量请看底部灯条（或 `Fn`+`Space` 数字区闪烁）。
> 全局灯效默认 **Solid Reactive Simple**（`keyboard.json`），颜色 `#ff4efd`（HSV 213/177）、speed 38、亮度 153（60%）。

## 五、与厂商固件的差异

键盘层定义（keymap）中：
- **新增 `_FN`（myfn 新 Fn 层）**：底排 `Fn` 键由 `MO(_FL)`/`MO(_MFL)` 改为 **`MO(_FN)`**。`_FN` 内容遵循 myfn 约定（`qmk-vim-fn/fn/`）：`1..0`=F1..F10、`-`/`=`=F11/F12、`[`/`]`=音量减/增、`Q/W/E`=蓝牙 1/2/3、`R`=2.4G、`T`=有线（`KC_USB`）、`L`=休眠（短按，见 §一）、`Space`=电量（`HS_BATQ`）、`Esc`=初始化（`EE_CLR`）；`Fn`+右上角键=唤醒；其余吞键。
- `_FL` / `_MFL`（原厂 Fn 层）**原样保留、仅无进入途径**；`_DEFA` 亦然（其 `QK_BOOT` 改由 `_FN` 上的 `Fn`+右`Shift`+`Esc` 组合触发，见第六节）。
- `_BL`（win Base 层）按用户要求改动键位（最右列，Delete 下方依次）：`row1→KC_WFWD`（浏览器前进）、`row2→KC_WBAK`（浏览器后退）、`row3→KC_END`（普通 End 键；**不是**鼠标右键），最右上 `Insert→Delete`，其余一致；右 `Shift` 组合键（grave）见上文
- `_BL` / `_MBL` 底排：Space 右侧依次为**鼠标模式键（轻按）/ 右`Alt`（长按）** 与 `Fn`——Win：`… Space, 鼠标/右Alt, Fn, ←, ↓, →`；Mac：`… Space, 鼠标/右Cmd, Fn, ←, ↓, →`

`Caps` 单击开关 Vim、`Fn+Esc` 初始化等由 keymap 处理；Vim 功能仍为键码拦截实现。

仅对 `keyboards/leku/nut65/nut65.c` 做了 4 处最小改动（为让出 keymap 级钩子 / 适配 `_FN`）：
1. `process_record_user` 重命名为 `hs_process_record_user`（RGB 录制逻辑，原样保留）
2. `housekeeping_task_user` 重命名为 `hs_housekeeping_task_user`（充电/矩阵循环逻辑，原样保留）
3. `rgb_matrix_indicators_advanced_kb` 末尾补调用 `rgb_matrix_indicators_advanced_user`
4. `enum layers` 末尾补 `_FN`，并把 RGB 录制里对 Fn 键的 `MO(_FL)/MO(_MFL)` 特判扩展到 `MO(_FN)`（否则录制中 `Fn` 被吞、且释放时 `_FN` 会卡住）

## 六、编译与刷写

```bash
# 环境（首次）：
export PATH=<nut65>/toolchain/usr/bin:$HOME/.local/bin:$PATH
export QMK_HOME=<qmk_firmware 目录>

# 编译
make leku/nut65:vim ALLOW_WARNINGS=yes

# 刷写（先进入 bootloader）
make leku/nut65:vim:flash
```

产物：`leku_nut65_vim.bin`（留档于仓库 `output/`，按版本另存为
`output/leku_nut65_vim_vX.Y.{bin,hex}`，配套 VIA 定义另存 `output/leku_nut65_vim_vX.Y_via.json`）。

进入 bootloader 方式（任选其一）：
- 按住 `Fn` + `Right Shift` + `Esc`（**厂商原厂组合键**，按 myfn 最高优先级约束保留；本 vim keymap 已实现：`_FN` 上 `Esc` 解析为 `EE_CLR`，keymap 拦截为 `eeconfig_disable()`+`bootloader_jump()`）
- 按住 `Esc` 插入 USB 线（同时擦除持久化设置）
- 按住底部 PCB 的 Reset 键插入 USB 线

刷写工具使用 wb32-dfu（QMK Toolbox 或命令行 `wb32-dfu-updater` 均可）。

> 刷入后如默认灯效/键位未生效，可在 `Fn` 层按左上 `EE_CLR` 恢复默认设置。
> 本分支的子模块内容（`lib/chibios` 等）已随代码直接提交在 `lib/` 下，离线即可编译；压缩包归档在远程 `submodule-pack` 分支（本地 `子模板包/` 目录已移除）。

## 七、已知局限

固件无法精确实现的功能（需读取文本内容/编辑器内部状态）：
- `e` 跳词尾：系统词跳只能到词首，与 `w` 近似
- `^` 行首非空白、`W`/`B`/`E` 大写词、`f`/`t`/`;`/`,` 行内查找：无对应系统键
- `%` 括号配对、`mark`/`` ` `` 跳转、`/pattern` 正则搜索（固件以宿主 Ctrl+F 替代）、`*`/`#` 词搜索
- 文本对象（`iw`/`aw` **不提供**：共享层已整体剔除）、块选（Ctrl+V）、寄存器 `"a`、宏 `q@`、`gv`：无法通过键码实现
- `~`、`gu`/`gU`、`zz`/`zt`/`zb`：无通用宿主命令（**缩进 `<`/`>` 已实现**：`>>`/`<<`/`>motion`/`>0`）
- 数字前缀对纯移动的乘算精度取决于宿主（行操作 `dd` 等可乘算）
- `R`/`r` 在中文输入法激活时，键入字母会进入输入法预编辑，需先切英文（与真实 vim 使用习惯一致）
- `J` 合并不插空格、不去下一行缩进（固件无法感知行尾/行首空白）
- `.` 重复仅覆盖经过 vim 引擎录制范围的按键序列，非完整操作记录

## 八、硬件规格

- 型号：nut65（LEKU）
- 厂家源码：https://github.com/hangshengkeji/qmk_firmware/tree/master/keyboards/leku/nut65
- MCU：WB32FQ95（ARM，`wb32-dfu` bootloader）
- 三模：USB / 蓝牙×3 / 2.4G；RGB Matrix（键位 82 灯 + 底部灯条 80 灯）；旋钮编码器；VIA（6 层动态键位）
- 矩阵 6×15，LAYOUT 82 键；默认 6 层：`_BL` / `_FL` / `_MBL` / `_MFL` / `_DEFA` / `_FN`

## 九、项目目标与约束

**目标**：产出一个 nut65 固件，实现 vim 绝大多数功能。

**约束**
1. 音量 / F 区等按 **myfn 约定**放在新增的 `_FN` 层（`Fn+1..0`=F1..F10、`Fn+-`/`Fn+=`=F11/F12、`Fn+[`/`Fn+]`=音量减/增）；厂商 `_FL`/`_MFL` 原样保留、无进入途径。原厂 `Fn`+右`Shift`+`Esc` 刷机组合键按 myfn 最高优先级约束保留。
2. 键位改动以 `_BL`（win Base 层）为准（2026-09-17 最新）：`Insert`(row0 col14)→`Delete`；`Delete` 位(row1 col14)→`KC_WFWD`；PageUp 位(row2 col14)→`KC_WBAK`；PageDown 位(row3 col14)→`KC_END`。（历史曾为 Alt+F4 / 真 PageUp/PageDown，均已被用户否决）
3. 目标系统：Windows / Linux（Ctrl 方案，非 Mac）。

## 十、实现细节

- 采用 `qmk-vim-fn` 共享层（全局状态机），所有 vim 功能为键码拦截实现；额外新增 `_FN` 层承载 myfn 约定键（F1-F12/音量/蓝牙/2.4G/有线/电量/初始化），原厂 `_FL/_MFL/_DEFA` 保留但无进入途径。保留 qmk-vim 原生 let-through（F 键/方向键/Ctrl/Alt 组合按默认透传）。
- 仅对 `keyboards/leku/nut65/nut65.c` 做 4 处最小改动：
  1. `process_record_user` 重命名 `hs_process_record_user`（RGB 录制逻辑原样保留）
  2. `housekeeping_task_user` 重命名 `hs_housekeeping_task_user`（充电/矩阵循环原样保留）
  3. `rgb_matrix_indicators_advanced_kb` 末尾补调 `rgb_matrix_indicators_advanced_user`
  4. `enum layers` 末尾补 `_FN`；RGB 录制里 Fn 键特判由 `MO(_FL)/MO(_MFL)` 扩展为含 `MO(_FN)`
- `keymaps/vim/keymap.c` 的 `process_record_user` 走共享 pipeline；键盘专属逻辑放在 `hook_pre`（`pr_boot_combo` + 深睡唤醒 `power_combo_process`）与 `myfn`（`Fn+L` 休眠）。V1.0 的手动电源组合（RALT/Ctrl/row0col14）已于 v2.11 删除，vim 引擎不收到裸修饰键事件。
- `keyboard.json` `dynamic_keymap.layer_count=6`；`encoder_map` 6 层，编码器旋钮 = 音量。
- 电源判定以 USB 主机活跃为主（`nut65.c hs_usb_active()`），充电引脚仅兜底；厂商 lpwr 的 `allow_timeout`/`allow_presleep` 钩子在"仍处 USB 档且无主机"时禁止/中止睡眠。工程改动位置：`keymaps/vim/keymap.c`（组合状态机、电量条、拔线恢复、RGB 恢复）+ `keyboards/leku/nut65/nut65.c`（`hs_usb_active`、lpwr 钩子否决）。

## 十一、Vim 功能宏（keymaps/vim/config.h）

> 说明：旧引擎的 `VIM_*` 功能宏（`VIM_I_TEXT_OBJECTS`、`BETTER_VISUAL_MODE` 等）**在当前共享层已不存在**；v2 引擎的键位与取舍见 `qmk-vim-fn/vim/readme.md`。

禁用：`VIM_COLON_CMDS`（冒号命令 `:w`/`:q` 完全删除）, `VIM_FOR_MAC`, `VIM_FOR_ALL`, `ONESHOT_VIM`, `VIM_W_BEGINNING_OF_WORD`

## 十二、构建环境补充

- 工具链：`<nut65>/toolchain/usr/bin`（gcc-arm-none-eabi 14.2，Debian trixie deb 解包）
- python 依赖：`~/.local/bin`（`pip install --user --break-system-packages`）
- 子模块版本：ChibiOS `2365f844`（HAL8.4）+ ChibiOS-Contrib `3ac181e4`（含 WB32FQ95xx）
- 编译：见"六、编译与刷写"，命令 `make leku/nut65:vim ALLOW_WARNINGS=yes`

## 十三、文件结构与产物

- `keyboards/leku/nut65/keymaps/vim/`（`keymap.c` / `config.h` / `rules.mk` / `readme.md` / `qmk-vim-fn/`（**子模块**：`git@github.com:springremember/qmk-vim-fn.git`））
- `output/`：`leku_nut65_default.bin`（基线）+ `leku_nut65_vim.bin`（vim 固件）

## 十四、修复历史（已知问题，均已修复）

- **dd（末行可删）**：`Home`×2 → `Shift+End`（选中本行文本）→ `Ctrl+X`（单次剪切，进剪贴板，`p` 可粘）→ `Backspace`（删掉残留空行的前换行）；`Ndd` 先按 count 扩展选区。**首行会留一个空行**。**一次 `u` 只恢复一半**（共享层已取消自动双撤销，`vim_extra_undos` 在新引擎不存在）。见 `qmk-vim-fn/vim/readme.md` 与 `qmk-vim-fn/engine/src/`。
- **dd 后 k 误删行**：dd 执行完必须调 `normal_mode()` 清 pending，否则 `process_func` 停在 `process_vim_action`、后续 motion 会再触发 delete。Esc 短按/长按在 Normal 模式也先 `normal_mode()` 取消 pending operator。
- **可视模式（Visual / Visual Line）Esc 退出**：可视模式下 Esc 直接落到 qmk-vim 原生处理（真实 Esc 退出）。
- **R 替换模式 Esc 无法退出 / 底条不恢复**（V1.0 旧引擎）：`normal_mode_user` 需用强符号覆盖（weak 会随机选中导致 `replace_active` 不清）。**V2.x 起替换模式已不提供**（见第二节），故本条仅作历史记录，橙色现用于「回到打字」提示。
- **dot repeat 多了 j**：Caps 切 Normal 后调 `add_repeat_keycode(KC_NO)` 停止记录。
- **开机（电源组合）后灯光不恢复**：`pw_boot` 显式 enable RGB + 走厂商 LPWR_WAKEUP 路径。
- **拔线回无线错误落到默认 2.4G**：冻结"切 USB 前"设备并在拔线后重试切回（如蓝牙1）。
- **Normal 模式 Alt+Tab 无任务视图（Alt 未保持）**：Tab 带 Alt 修饰时直接透传，不进 vim 引擎（否则 vim 会 tap 发出 LALT(Tab) 导致 Alt 松开）。**并用 `alt_tab_held` 记住这次透传**，使 Tab 的释放也总是放行——否则「先松 Alt、再松 Tab」时释放会被引擎吞掉，导致 **Tab 卡住/自动重复**；透传时若存在半途操作符（`d/y/c`）或 `g` 前缀则先 `normal_mode()` 取消。
- **无线模式死机（按键全无反应、必须拨无线物理开关）**：根因是鼠标报告在模块未连接时触发厂商 `wireless_send_mouse` 的 `devs_change` 假切换，洪泛 smsg 队列（40 槽 × 重试 40 次 + 阻塞 UART 写）导致 `wireless_send_keyboard` 的 `while(smsg_is_busy())` 自旋死锁。修复：keymap 侧 `mouse_link_ok()` 门控所有鼠标报告源头，厂商无线栈未动。
- **电源组合键演进**：`grave+Space` → `Ctrl+右Alt+原Insert`（V1.0–v2.10）→ **v2.11 删除**，改为 `Fn+L` 短按休眠 + `Fn+右上角` 唯一唤醒（`fn/readme` §1/§5；v2.12 起唤醒判定与按下顺序无关）；`ALT_TAB` 键已移除。
- **右键方案迭代**：右Alt右键 → 右Shift 单击右键 → 定稿 Normal 模式 `End` 键右键（非阻塞，housekeeping 40ms 自动释放）。
- **SQL 模板补全**：已删除（用户要求），`keymap.c` 中 `sql_*` 模块、`Ctrl+P` 触发、按键跟踪全部移除。

## 十五、协作规则

1. 禁止过度思考、冗长分析、长篇解释、自行猜测。
2. 需求不明确时，先直接向用户提问确认，再动手。
3. 响应必须简短直接，一句话能说清就不写两句。

## 十六、参考项目地址

- QMK：https://github.com/qmk/qmk_firmware
- 厂家：https://github.com/hangshengkeji/qmk_firmware
- 社区 QMK-VIM：https://github.com/andrewjrae/qmk-vim
- 本方案 qmk-vim（fork）：https://github.com/springremember/qmk-vim-fn
- 「新 Fn 层」myfn 约定：https://github.com/springremember/qmk-vim-fn (fn/ 目录)

## 十七、问题记录（V1.0）

> 为 V1.0 冻结整理的踩坑记录，供日后重构参考。引擎级细节见 `qmk-vim-fn/vim/changes.md` 的「V1.0 问题记录」。
> **V1.0 固件另存改名**：`output/leku_nut65_vim_v1.0.bin` / `.hex`（与 `output/leku_nut65_vim.bin` 内容一致，仅作版本留档，避免被后续重构覆盖）。

### 通用（引擎，两键盘共有）
- **E1 dd**：C1 的裸 `Ctrl+X` 只在 VSCode 类有效（Notepad 无效）；末行曾是难点。V1.0 定为 `Home×2 + Shift+End + Ctrl+X + Backspace`：**末行可删**、`p` 可粘；代价是**首行留空行**。
- **E2 卡 Shift**：引擎无条件回写修饰键会放大一次丢失的释放；触发点 `pr_boot_combo` 带 Shift 跳 bootloader → 修复为跳转前清报告。
- **E3 Alt+Tab 卡 Tab**：只处理按下、先松 Alt 时 Tab 释放被引擎吞 → 对称透传 + 取消半途操作符。
- **E4 双撤销**：dd 是两次编辑 → `u`/重做自动双步（间隔 50ms）。
- **E5 子模块错配**：bump 后必须重编并校验产物哈希。
- **E6 集成**：`layer_count` 5→6 需重导 VIA layout、重编 default/vim、注意 EEPROM；分支裁剪误删 `keyboards/linker/wireless` 已恢复。

### NUT65 特有
- Alt+Tab 透传从导入起就是**有条件**的（仅 Alt 按住时）→ 「先松 Alt」时 Tab 释放被引擎吞 → 卡 Tab 的**根源**；V1.0 用 `alt_tab_held` 修好。
- 刷机组合 **`Fn`+右`Shift`+`Esc`**（原厂层叠语义）由 `pr_boot_combo` 实现；**跳转前 `clear_keyboard()`**，否则把 Shift 卡在宿主（E2）。
- `_FN`：`-`/`=`=F11/F12、`[`/`]`=音量；`Fn+1..0`=F1..F10。
- 移除「`Shift`+数字/`-`/`=` 出 F 区」与「Insert 模式右 `Ctrl`+数字」（NUT65 **无右 Ctrl**）。
- rgbrec：厂商 `nut65.c` 的 Fn 特判必须含 `MO(_FN)`，否则 RGB 录制中 Fn 被吞、释放卡层。
- 厂商 `_FL`/`_MFL`/`_DEFA` 原样保留、无进入途径。
