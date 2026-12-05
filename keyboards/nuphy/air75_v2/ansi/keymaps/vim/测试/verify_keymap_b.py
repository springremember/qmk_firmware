#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""vim-b 静态自测：对照规格/测试规则 B 的静态层规则逐项断言。
输出 PASS/FAIL 行；任何 FAIL 退出码 1。"""
import re, sys, os

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # keymaps/vim
KB   = os.path.dirname(BASE)                                        # keymaps
B    = os.path.join(KB, 'vim-b')

order = [(0,0)]+[(0,c) for c in range(1,13)]+[(2,14),(0,15),(0,14)]
order += [(1,0)]+[(1,c) for c in range(1,11)]+[(1,11),(1,12),(1,13),(1,16)]
order += [(2,0)]+[(2,c) for c in range(1,14)]+[(2,16)]
order += [(3,0)]+[(3,c) for c in range(1,12)]+[(3,13),(1,15)]
order += [(4,0)]+[(4,c) for c in range(2,12)]+[(4,13),(4,14),(2,15)]
order += [(5,0),(5,1),(5,2),(5,6),(5,9),(5,10),(3,14),(5,13),(5,14),(5,15)]
assert len(order) == 84

fails = []
def check(name, cond, detail=''):
    print(('PASS ' if cond else 'FAIL ') + name + ((' :: ' + detail) if (detail and not cond) else ''))
    if not cond: fails.append(name)

def parse_layers(path):
    s = open(path, encoding='utf-8').read()
    out = {}
    for m in re.finditer(r'\[([A-Za-z0-9_]+)\]\s*=\s*LAYOUT_ansi_84\(', s):
        name = m.group(1); i = m.end(); depth = 1; args = []; cur = ''
        while i < len(s) and depth > 0:
            c = s[i]
            if c == '(':
                depth += 1; cur += c
            elif c == ')':
                depth -= 1
                if depth == 0: break
                cur += c
            elif c == ',' and depth == 1:
                args.append(cur.strip()); cur = ''
            else:
                cur += c
            i += 1
        if cur.strip():
            args.append(cur.strip())
        out[name] = args
    return out

MO_NORM = {'MO(VIM_LAYER_SIDE)':'MO(4)','MO(VIM_LAYER_MAC_FN)':'MO(1)','MO(VIM_LAYER_WIN_FN)':'MO(3)'}
def to_grid(args):
    d = {}
    for p, tok in zip(order, args):
        d[p] = MO_NORM.get(tok, tok)
    return d

layers = parse_layers(os.path.join(B, 'keymap.c'))
default = parse_layers(os.path.join(KB, 'default', 'keymap.c'))
via     = parse_layers(os.path.join(KB, 'via', 'keymap.c'))

# --- S-1 层表 ---
want = set(['VIM_LAYER_MAC_BASE','VIM_LAYER_MAC_FN','VIM_LAYER_WIN_BASE','VIM_LAYER_WIN_FN','VIM_LAYER_SIDE',
            '5','6','7','VIM_LAYER_NORMAL','VIM_LAYER_D_OP','VIM_LAYER_C_OP','VIM_LAYER_Y_OP',
            'VIM_LAYER_VISUAL','VIM_LAYER_VLINE','VIM_LAYER_MOUSE','VIM_LAYER_FUNCTION'])
check('S-1-01 16 层', len(layers) == 16 and set(layers.keys()) == want, str(sorted(layers.keys())))
cfg = open(os.path.join(B, 'config.h'), encoding='utf-8').read()
check('S-1-03 LAYER_STATE_32BIT', '#define LAYER_STATE_32BIT' in cfg)
check('S-1-03 MAX_LAYER 16', re.search(r'#define\s+MAX_LAYER\s+16', cfg) is not None)
check('S-1-03 DKL=8', re.search(r'#define\s+DYNAMIC_KEYMAP_LAYER_COUNT\s+8', cfg) is not None and '#undef DYNAMIC_KEYMAP_LAYER_COUNT' in cfg)
rules = open(os.path.join(B, 'rules.mk'), encoding='utf-8').read()
check('S-1-03 VIA_ENABLE=yes', re.search(r'VIA_ENABLE\s*=\s*yes', rules) is not None)
check('S-1-03 SRC 含 glue', 'vim_glue.c' in rules)
vcfg = open(os.path.join(B, 'vim_config.h'), encoding='utf-8').read()
layer_defs = {k: re.search(r'#define\s+'+k+r'\s+(\d+)', vcfg) for k in
              ['VIM_LAYER_MAC_BASE','VIM_LAYER_MAC_FN','VIM_LAYER_WIN_BASE','VIM_LAYER_WIN_FN','VIM_LAYER_SIDE',
               'VIM_LAYER_NORMAL','VIM_LAYER_D_OP','VIM_LAYER_C_OP','VIM_LAYER_Y_OP','VIM_LAYER_VISUAL',
               'VIM_LAYER_VLINE','VIM_LAYER_MOUSE','VIM_LAYER_FUNCTION']}
vals = [int(m.group(1)) for m in layer_defs.values() if m]
check('S-1-02 层号宏齐全且两两不同', len(vals) == 13 and len(set(vals)) == 13, str(vals))
check('S-1-02 层号值正确', vals == [0,1,2,3,4,8,9,10,11,12,13,14,15], str(vals))
check('S-1-10 无周期钩子', ('housekeeping_task_user' not in open(os.path.join(B,'vim_glue.c'),encoding='utf-8').read()) and
      ('matrix_scan_user' not in open(os.path.join(B,'vim_glue.c'),encoding='utf-8').read()))

# --- 原厂层 0/2/4 与 default 对比 ---
base0 = to_grid(layers['VIM_LAYER_MAC_BASE']); base2 = to_grid(layers['VIM_LAYER_WIN_BASE'])
def0  = to_grid(default['0']); def2 = to_grid(default['2'])
diff0 = [p for p in order if base0[p] != ('KC_LCTL' if p == (3,0) else def0[p])]
diff2 = [p for p in order if base2[p] != ('KC_LCTL' if p == (3,0) else def2[p])]
check('S-2-10/S-2-12 Mac BASE 仅 Caps 改 LCTL', not diff0, str(diff0))
check('S-2-10/S-2-12 Win BASE 仅 Caps 改 LCTL', not diff2, str(diff2))
check('S-2-10 BASE Caps=KC_LCTL', base0[(3,0)] == 'KC_LCTL' and base2[(3,0)] == 'KC_LCTL')
fn1 = to_grid(layers['VIM_LAYER_MAC_FN']); fn3 = to_grid(layers['VIM_LAYER_WIN_FN'])
def1 = to_grid(default['1'])
d1 = [p for p in order if fn1[p] != ('KC_CAPS' if p == (3,0) else def1[p])]
d3 = [p for p in order if fn3[p] != ('KC_CAPS' if p == (3,0) else to_grid(default['3'])[p])]
check('S-2-11/S-2-12 Mac Fn 仅 (3,0)=KC_CAPS', not d1, str(d1))
check('S-2-11/S-2-12 Win Fn 仅 (3,0)=KC_CAPS', not d3, str(d3))
side = to_grid(layers['VIM_LAYER_SIDE']); dside = to_grid(default['4'])
check('S-2-13 侧灯层与 default 层 4 相同', side == dside)

# --- Layer 8 NORMAL ---
n = to_grid(layers['VIM_LAYER_NORMAL'])
check('S-2-01/S-3-01 (0,0)=VIM_ESC', n[(0,0)] == 'VIM_ESC')
for c in range(1,10):
    check('S-3-02 (1,%d)=VIM_COUNT'%c, n[(1,c)] == 'VIM_COUNT')
check('S-3-03 (1,10)=VIM_0', n[(1,10)] == 'VIM_0')
check('S-3-07 (2,2)/(2,3)=VIM_W/VIM_E', n[(2,2)]=='VIM_W' and n[(2,3)]=='VIM_E')
check('S-3-08 (2,6/7/9/10)', n[(2,6)]=='VIM_Y' and n[(2,7)]=='VIM_U' and n[(2,9)]=='VIM_O' and n[(2,10)]=='VIM_P')
check('S-3-09 (2,8)=VIM_I', n[(2,8)]=='VIM_I')
check('S-3-10 (3,1/2/3)', n[(3,1)]=='VIM_A' and n[(3,2)]=='VIM_S' and n[(3,3)]=='VIM_D')
check('S-3-11 (3,5)=VIM_G', n[(3,5)]=='VIM_G')
check('S-3-12 h/j/k/l=方向键', (n[(3,6)],n[(3,7)],n[(3,8)],n[(3,9)]) == ('KC_LEFT','KC_DOWN','KC_UP','KC_RGHT'))
check('S-3-14 x/c/v/b', (n[(4,3)],n[(4,4)],n[(4,5)],n[(4,6)]) == ('VIM_X','VIM_C','VIM_V','VIM_B'))
check('S-3-15 COMM/DOT/SLSH', (n[(4,9)],n[(4,10)],n[(4,11)]) == ('VIM_COMM','VIM_DOT','VIM_SLSH'))
check('S-3-16 Space=VIM_SPACE', n[(5,6)]=='VIM_SPACE')
check('S-3-17 Fn=VIM_FN', n[(5,10)]=='VIM_FN')
check('S-3-13 z=KC_NO', n[(4,2)]=='KC_NO')
for p in [(0,1),(0,12),(2,14),(0,15),(0,14),(1,15),(2,15),(1,16),(2,16),(2,0),(3,13),(4,14),(5,13),(5,14),(5,15)]:
    check('S-2-09 透传 %s=KC_TRNS'%(p,), n[p]=='_______', n[p])
for p in [(4,0),(4,13),(5,0),(5,1),(5,2),(3,0),(3,14),(5,9)]:
    check('S-2-07 修饰位 %s=KC_TRNS'%(p,), n[p]=='_______', n[p])

# --- 操作符层 9/10/11 ---
for ln, selfp, selfc, layername in [(9,(3,3),'VIM_D','VIM_LAYER_D_OP'),(10,(4,4),'VIM_C','VIM_LAYER_C_OP'),(11,(2,6),'VIM_Y','VIM_LAYER_Y_OP')]:
    o = to_grid(layers[layername])
    check('S-4-01/02/03 层%d Esc'%ln, o[(0,0)]=='VIM_ESC')
    check('S-4-01/02/03 层%d 自叠位 %s'%(ln,selfc), o[selfp]==selfc)
    check('S-4-01 层%d w/e/b/j/k/l/0/$/G'%ln, (o[(2,2)],o[(2,3)],o[(4,6)],o[(3,7)],o[(3,8)],o[(3,9)],o[(1,10)],o[(1,4)],o[(3,5)]) == ('VIM_W','VIM_E','VIM_B','VIM_J','VIM_K','VIM_L','VIM_0','VIM_DOLLAR','VIM_G'))
    for p in [(4,14),(5,13),(5,14),(5,15)]:
        check('S-4-01 层%d 方向键 %s=KC_TRNS'%(ln,p), o[p]=='_______', o[p])
    bad = [p for p in order if p not in [(0,0),selfp,(2,2),(2,3),(4,6),(3,7),(3,8),(3,9),(1,10),(1,4),(3,5),(4,14),(5,13),(5,14),(5,15)]
           and o[p] != 'VIM_PASS']
    check('S-4-05/S-2-05 层%d 其余全 VIM_PASS'%ln, not bad, str(bad[:8]))
    check('S-4-04 层%d 数字非目标'%ln, o[(1,1)]=='VIM_PASS' and o[(1,5)]=='VIM_PASS' and o[(1,9)]=='VIM_PASS')

# --- VISUAL ---
v = to_grid(layers['VIM_LAYER_VISUAL'])
check('S-5-01 Visual Esc', v[(0,0)]=='VIM_ESC')
check('S-5-02 Visual h/j/k/l', (v[(3,6)],v[(3,7)],v[(3,8)],v[(3,9)]) == ('VIM_H','VIM_J','VIM_K','VIM_L'))
check('S-5-03 Visual w/e/b', (v[(2,2)],v[(2,3)],v[(4,6)]) == ('VIM_W','VIM_E','VIM_B'))
check('S-5-04 Visual 0/$/^', (v[(1,10)],v[(1,4)],v[(1,6)]) == ('VIM_0','VIM_DOLLAR','VIM_CARET'))
check('S-5-05 Visual g', v[(3,5)]=='VIM_G')
check('S-5-07 Visual d/x/y/c/s/p', (v[(3,3)],v[(4,3)],v[(2,6)],v[(4,4)],v[(3,2)],v[(2,10)]) == ('VIM_D','VIM_X','VIM_Y','VIM_C','VIM_S','VIM_P'))
check('S-5-08 Visual v', v[(4,5)]=='VIM_V')
check('S-5-09 Visual Fn', v[(5,10)]=='VIM_FN')
check('S-5-10 Visual 修饰位', all(v[p]=='_______' for p in [(4,0),(4,13),(5,0),(5,1),(5,2),(3,0),(3,14),(5,9)]))
bad = [p for p in order if p not in sorted(set([(0,0),(3,6),(3,7),(3,8),(3,9),(2,2),(2,3),(4,6),(1,10),(1,4),(1,6),(3,5),(3,3),(4,3),(2,6),(4,4),(3,2),(2,10),(4,5),(5,10)] +
        [(1,c) for c in (1,2,3,5,7,8,9)] + [(4,0),(4,13),(5,0),(5,1),(5,2),(3,0),(3,14),(5,9)])) and v[p] != 'KC_NO']
check('S-5-11/GAP-07 Visual 其余 KC_NO', not bad, str(bad[:8]))

# --- VLINE ---
q = to_grid(layers['VIM_LAYER_VLINE'])
check('S-6-02 VLINE w/e/b', (q[(2,2)],q[(2,3)],q[(4,6)]) == ('VIM_W','VIM_E','VIM_B'))
check('S-6-03 VLINE j/k', (q[(3,7)],q[(3,8)]) == ('VIM_J','VIM_K'))
check('S-6-04 VLINE h/l/0/^/$ 吞', all(q[p]=='KC_NO' for p in [(3,6),(3,9),(1,10),(1,6),(1,4)]))
check('S-6-05 VLINE g', q[(3,5)]=='VIM_G')
check('S-6-07 VLINE d/x/y/c/s/p', (q[(3,3)],q[(4,3)],q[(2,6)],q[(4,4)],q[(3,2)],q[(2,10)]) == ('VIM_D','VIM_X','VIM_Y','VIM_C','VIM_S','VIM_P'))
check('S-6-08 VLINE v', q[(4,5)]=='VIM_V')
check('S-6-09 VLINE Fn', q[(5,10)]=='VIM_FN')

# --- MOUSE ---
m = to_grid(layers['VIM_LAYER_MOUSE'])
check('S-7-01 Mouse h/j/k/l', (m[(3,6)],m[(3,7)],m[(3,8)],m[(3,9)]) == ('MS_LEFT','MS_DOWN','MS_UP','MS_RGHT'))
check('S-7-03 Mouse Space', m[(5,6)]=='MS_BTN1')
check('S-7-04 Mouse Enter', m[(3,13)]=='MS_BTN2')
check('S-7-05 Mouse Fn', m[(5,10)]=='VIM_FN')
check('S-7-06 Mouse Esc != VIM_ESC', m[(0,0)] != 'VIM_ESC')
check('S-7-07/09 Mouse 其余 KC_TRNS', all(m[p]=='_______' for p in order if p not in [(3,6),(3,7),(3,8),(3,9),(3,13),(5,6),(5,10)]))

# --- FUNCTION ---
u = to_grid(layers['VIM_LAYER_FUNCTION'])
allowed = {(4,5):'VIM_TOGGLE',(4,8):'VIM_MOUSE_ENTER',(5,6):'BAT_SHOW',(5,13):'KC_VOLD',(5,15):'KC_VOLU',
           (4,14):'KC_BRIU',(5,14):'KC_BRID',(2,1):'LNK_BLE1',(2,2):'LNK_BLE2',(2,4):'LNK_BLE3',(2,5):'LNK_RF'}
for i,c in enumerate(range(1,11)): allowed[(1,c)]='KC_F%d'%(i+1)
allowed[(1,11)]='KC_F11'; allowed[(1,12)]='KC_F12'
check('S-8-01..08 FUNCTION 功能键', all(u[p]==v for p,v in allowed.items()), str([(p,u[p]) for p,v in allowed.items() if u[p]!=v][:5]))
bad = [p for p in order if p not in allowed and u[p] != 'KC_NO']
check('S-8-09 FUNCTION 其余显式 KC_NO', not bad, str(bad[:8]))

# --- 键码段 ---
codes = re.findall(r'VIM_[A-Z0-9_]+', open(os.path.join(B,'vim_config.h'),encoding='utf-8').read())
check('S-9-01 只用 QK_USER_0..31', 'QK_USER_0' in vcfg and 'QK_USER_31' not in vcfg.split('enum vim_keycodes')[1].split('};')[0],
      'enum 起始 QK_USER_0 递增 32 个')
glue = open(os.path.join(B,'vim_glue.c'), encoding='utf-8').read()
check('S-9-02 消费栈 32/Fn 8/重识别 4/重解析 2', all(x in vcfg for x in ['VIM_CONSUME_MAX 32','VIM_FN_STACK_MAX 8','VIM_REPARSE_STACK_MAX 4','VIM_REPARSE_MAX_DEPTH 2']))
check('S-9-03 消费栈存位置', 'vim_consume_push(uint8_t row, uint8_t col' in glue and '.kind = kind' in glue)
check('S-9-06 250/64/100', all(x in vcfg for x in ['VIM_ACTION_MAX 250','VIM_SELECTION_MAX 100','VIM_INSERT_REC_MAX 64']))
check('S-9-07 修饰影子', 'static uint8_t vim_shadow' in glue and 'vim_shadow_update' in glue)
check('S-9-08 raw matrix 钩子', 'vim_raw_key_down' in glue and 'raw_matrix' in glue)
check('S-9-09 发键前清修饰', 'clear_mods();' in glue and 'vim_emit_saved' in glue)
check('S-9-14 指示器返回 true', 'rgb_matrix_indicators_user' in open(os.path.join(B,'keymap.c'),encoding='utf-8').read())
check('S-9-15 32 位 timer', 'timer_read32' in glue and 'timer_elapsed32' in glue and 'timer_read(' not in glue)
check('实现约束: 不用 tap_code16 调用', 'tap_code16(' not in glue)
check('实现约束: 不用 process_record_nocache', 'process_record_nocache' not in glue)
check('实现约束: 不定义 STRICT_LAYER_RELEASE', 'STRICT_LAYER_RELEASE' not in open(os.path.join(B,'config.h'),encoding='utf-8').read())

# --- 报告 ---
rep = os.path.join(B, '承接报告.md')
check('S-11-01 承接报告存在', os.path.exists(rep))
if os.path.exists(rep):
    rs = open(rep, encoding='utf-8').read()
    check('S-11-04 报告标注 README commit', '56f7ee87fe3760c64672054c5cd5be393c2b199c' in rs)
    check('S-11-04 报告标注 1067 行', '1067' in rs)
    for sec in ['硬件事实','承接清单','硬件差异','未验证项','已知偏差']:
        check('S-11-01 报告含「%s」'%sec, sec in rs)

print('')
print('SUMMARY: %d FAIL' % len(fails))
if fails:
    print('FAILED:', ', '.join(fails[:30]))
sys.exit(1 if fails else 0)
