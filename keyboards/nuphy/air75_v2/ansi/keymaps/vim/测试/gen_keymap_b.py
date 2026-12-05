# 生成 vim-b/keymap.c：按 84 个物理位置输出，避免 LAYOUT 参数计数错误。
# order 与 keyboard.json LAYOUT_ansi_84 的条目顺序一致。
order = [(0,0)]+[(0,c) for c in range(1,13)]+[(2,14),(0,15),(0,14)]
order += [(1,0)]+[(1,c) for c in range(1,11)]+[(1,11),(1,12),(1,13),(1,16)]
order += [(2,0)]+[(2,c) for c in range(1,14)]+[(2,16)]
order += [(3,0)]+[(3,c) for c in range(1,12)]+[(3,13),(1,15)]
order += [(4,0)]+[(4,c) for c in range(2,12)]+[(4,13),(4,14),(2,15)]
order += [(5,0),(5,1),(5,2),(5,6),(5,9),(5,10),(3,14),(5,13),(5,14),(5,15)]
assert len(order)==84, len(order)
TR='_______'; NO='KC_NO'; PS='VIM_PASS'
L={}
def fill(k,default,ov): 
    m={p:default for p in order}
    for p,v in ov.items():
        assert p in m,(k,p); m[p]=v
    L[k]=m
# 0 Mac BASE
o={(0,0):'KC_ESC',(0,1):'KC_BRID',(0,2):'KC_BRIU',(0,3):'MAC_TASK',(0,4):'MAC_SEARCH',(0,5):'MAC_VOICE',
   (0,6):'MAC_DND',(0,7):'KC_MPRV',(0,8):'KC_MPLY',(0,9):'KC_MNXT',(0,10):'KC_MUTE',(0,11):'KC_VOLD',
   (0,12):'KC_VOLU',(2,14):'MAC_PRTA',(0,15):'KC_INS',(0,14):'KC_DEL',
   (1,0):'KC_GRV',(1,11):'KC_MINS',(1,12):'KC_EQL',(1,13):'KC_BSPC',(1,16):'KC_PGUP',
   (2,0):'KC_TAB',(2,1):'KC_Q',(2,2):'KC_W',(2,3):'KC_E',(2,4):'KC_R',(2,5):'KC_T',(2,6):'KC_Y',
   (2,7):'KC_U',(2,8):'KC_I',(2,9):'KC_O',(2,10):'KC_P',(2,11):'KC_LBRC',(2,12):'KC_RBRC',(2,13):'KC_BSLS',(2,16):'KC_PGDN',
   (3,0):'KC_LCTL',(3,1):'KC_A',(3,2):'KC_S',(3,3):'KC_D',(3,4):'KC_F',(3,5):'KC_G',(3,6):'KC_H',
   (3,7):'KC_J',(3,8):'KC_K',(3,9):'KC_L',(3,10):'KC_SCLN',(3,11):'KC_QUOT',(3,13):'KC_ENT',(1,15):'KC_HOME',
   (4,0):'KC_LSFT',(4,2):'KC_Z',(4,3):'KC_X',(4,4):'KC_C',(4,5):'KC_V',(4,6):'KC_B',(4,7):'KC_N',
   (4,8):'KC_M',(4,9):'KC_COMM',(4,10):'KC_DOT',(4,11):'KC_SLSH',(4,13):'KC_RSFT',(4,14):'KC_UP',(2,15):'KC_END',
   (5,0):'KC_LCTL',(5,1):'KC_LALT',(5,2):'KC_LGUI',(5,6):'KC_SPC',(5,9):'KC_RGUI',(5,10):'MO(VIM_LAYER_MAC_FN)',
   (3,14):'KC_RCTL',(5,13):'KC_LEFT',(5,14):'KC_DOWN',(5,15):'KC_RGHT'}
for i,t in enumerate(['KC_1','KC_2','KC_3','KC_4','KC_5','KC_6','KC_7','KC_8','KC_9','KC_0']): o[(1,i+1)]=t
fill('VIM_LAYER_MAC_BASE',TR,o)
# 1 Mac Fn
f={(0,1):'KC_F1',(0,2):'KC_F2',(0,3):'KC_F3',(0,4):'KC_F4',(0,5):'KC_F5',(0,6):'KC_F6',(0,7):'KC_F7',
   (0,8):'KC_F8',(0,9):'KC_F9',(0,10):'KC_F10',(0,11):'KC_F11',(0,12):'KC_F12',(2,14):'MAC_PRT',
   (1,1):'LNK_BLE1',(1,2):'LNK_BLE2',(1,3):'LNK_BLE3',(1,4):'LNK_RF',(2,11):'DEV_RESET',(2,12):'SLEEP_MODE',
   (2,13):'BAT_SHOW',(4,4):'RGB_TEST',(4,6):'BAT_NUM',(4,8):'MO(VIM_LAYER_SIDE)',(4,9):'RGB_SPD',
   (4,10):'RGB_SPI',(4,14):'RGB_VAI',(5,10):'MO(VIM_LAYER_MAC_FN)',(5,13):'RGB_MOD',(5,14):'RGB_VAD',
   (5,15):'RGB_HUI',(3,0):'KC_CAPS'}
fill('VIM_LAYER_MAC_FN',TR,f)
# 2 Win BASE
o2=dict(o)
o2.update({(5,1):'KC_LGUI',(5,2):'KC_LALT',(5,9):'KC_RALT',(5,10):'MO(VIM_LAYER_WIN_FN)'})
for i in range(1,13): o2[(0,i)]='KC_F%d'%i
o2[(2,14)]='KC_PSCR'
fill('VIM_LAYER_WIN_BASE',TR,o2)
# 3 Win Fn
f3={(0,1):'KC_BRID',(0,2):'KC_BRIU',(0,7):'KC_MPRV',(0,8):'KC_MPLY',(0,9):'KC_MNXT',(0,10):'KC_MUTE',
    (0,11):'KC_VOLD',(0,12):'KC_VOLU',(1,1):'LNK_BLE1',(1,2):'LNK_BLE2',(1,3):'LNK_BLE3',(1,4):'LNK_RF',
    (2,11):'DEV_RESET',(2,12):'SLEEP_MODE',(2,13):'BAT_SHOW',(4,4):'RGB_TEST',(4,6):'BAT_NUM',
    (4,8):'MO(VIM_LAYER_SIDE)',(4,9):'RGB_SPD',(4,10):'RGB_SPI',(4,14):'RGB_VAI',(5,10):'MO(VIM_LAYER_WIN_FN)',
    (5,13):'RGB_MOD',(5,14):'RGB_VAD',(5,15):'RGB_HUI',(3,0):'KC_CAPS'}
fill('VIM_LAYER_WIN_FN',TR,f3)
# 4 侧灯
fill('VIM_LAYER_SIDE',TR,{(4,9):'SIDE_SPD',(4,10):'SIDE_SPI',(4,14):'SIDE_VAI',(5,10):'MO(VIM_LAYER_SIDE)',
                          (5,13):'SIDE_MOD',(5,14):'SIDE_VAD',(5,15):'SIDE_HUI'})
for i in (5,6,7): fill(i,TR,{})
# 8 NORMAL
n={(0,0):'VIM_ESC',(1,0):NO,(1,10):'VIM_0',(1,11):'KC_MINS',(1,12):'KC_EQL',(1,13):'KC_BSPC',(1,16):TR,
   (2,0):TR,(2,1):NO,(2,2):'VIM_W',(2,3):'VIM_E',(2,4):NO,(2,5):NO,(2,6):'VIM_Y',(2,7):'VIM_U',(2,8):'VIM_I',
   (2,9):'VIM_O',(2,10):'VIM_P',(2,11):NO,(2,12):NO,(2,13):NO,(2,16):TR,
   (3,0):TR,(3,1):'VIM_A',(3,2):'VIM_S',(3,3):'VIM_D',(3,4):NO,(3,5):'VIM_G',(3,6):'KC_LEFT',(3,7):'KC_DOWN',
   (3,8):'KC_UP',(3,9):'KC_RGHT',(3,10):NO,(3,11):NO,(3,13):TR,(1,15):TR,
   (4,0):TR,(4,2):NO,(4,3):'VIM_X',(4,4):'VIM_C',(4,5):'VIM_V',(4,6):'VIM_B',(4,7):NO,(4,8):NO,
   (4,9):'VIM_COMM',(4,10):'VIM_DOT',(4,11):'VIM_SLSH',(4,13):TR,(4,14):TR,(2,15):TR,
   (5,0):TR,(5,1):TR,(5,2):TR,(5,6):'VIM_SPACE',(5,9):TR,(5,10):'VIM_FN',(3,14):TR,(5,13):TR,(5,14):TR,(5,15):TR}
for c in range(1,10): n[(1,c)]='VIM_COUNT'
fill('VIM_LAYER_NORMAL',TR,n)
# 9/10/11 操作符
def op(name,selfp,selfc):
    ov={p:PS for p in order}
    ov.update({(0,0):'VIM_ESC',(2,2):'VIM_W',(2,3):'VIM_E',(3,7):'VIM_J',(3,8):'VIM_K',(3,9):'VIM_L',
               (3,5):'VIM_G',(1,4):'VIM_DOLLAR',(1,10):'VIM_0',(4,6):'VIM_B',selfp:selfc,
               (4,14):TR,(5,13):TR,(5,14):TR,(5,15):TR})
    fill(name,PS,ov)
op('VIM_LAYER_D_OP',(3,3),'VIM_D'); op('VIM_LAYER_C_OP',(4,4),'VIM_C'); op('VIM_LAYER_Y_OP',(2,6),'VIM_Y')
# 12 VISUAL
v={p:NO for p in order}
v.update({(0,0):'VIM_ESC',(1,4):'VIM_DOLLAR',(1,6):'VIM_CARET',(1,10):'VIM_0',(2,2):'VIM_W',(2,3):'VIM_E',
          (3,2):'VIM_S',(3,3):'VIM_D',(3,5):'VIM_G',(3,6):'VIM_H',(3,7):'VIM_J',(3,8):'VIM_K',(3,9):'VIM_L',(2,6):'VIM_Y',(2,10):'VIM_P',
          (4,3):'VIM_X',(4,4):'VIM_C',(4,5):'VIM_V',(4,6):'VIM_B',(5,10):'VIM_FN'})
for c in range(1,10):
    if c not in (4,6): v[(1,c)]='VIM_COUNT'
for p in [(4,0),(4,13),(5,0),(5,1),(5,2),(3,0),(3,14),(5,9)]: v[p]=TR
fill('VIM_LAYER_VISUAL',NO,v)
# 13 VLINE
q={p:NO for p in order}
q.update({(0,0):'VIM_ESC',(1,1):'VIM_COUNT',(1,2):'VIM_COUNT',(1,3):'VIM_COUNT',(1,5):'VIM_COUNT',
          (1,7):'VIM_COUNT',(1,8):'VIM_COUNT',(1,9):'VIM_COUNT',(2,2):'VIM_W',(2,3):'VIM_E',
          (3,2):'VIM_S',(3,3):'VIM_D',(3,5):'VIM_G',(3,7):'VIM_J',(3,8):'VIM_K',(2,6):'VIM_Y',(2,10):'VIM_P',
          (4,3):'VIM_X',(4,4):'VIM_C',(4,5):'VIM_V',(4,6):'VIM_B',(5,10):'VIM_FN'})
for p in [(4,0),(4,13),(5,0),(5,1),(5,2),(3,0),(3,14),(5,9)]: q[p]=TR
fill('VIM_LAYER_VLINE',NO,q)
# 14 MOUSE
m={p:TR for p in order}
m.update({(3,6):'MS_LEFT',(3,7):'MS_DOWN',(3,8):'MS_UP',(3,9):'MS_RGHT',(3,13):'MS_BTN2',(5,6):'MS_BTN1',(5,10):'VIM_FN'})
fill('VIM_LAYER_MOUSE',TR,m)
# 15 FUNCTION
u={p:NO for p in order}
for i in range(1,11): u[(1,i)]='KC_F%d'%i
u.update({(1,11):'KC_F11',(1,12):'KC_F12',(2,1):'LNK_BLE1',(2,2):'LNK_BLE2',(2,4):'LNK_BLE3',(2,5):'LNK_RF',
          (4,5):'VIM_TOGGLE',(4,8):'VIM_MOUSE_ENTER',(4,14):'KC_BRIU',(5,14):'KC_BRID',(5,13):'KC_VOLD',
          (5,15):'KC_VOLU',(5,6):'BAT_SHOW'})
fill('VIM_LAYER_FUNCTION',NO,u)

comments={'VIM_LAYER_MAC_BASE':'层 0：Mac BASE（原厂；Caps 位=KC_LCTL）',
 'VIM_LAYER_MAC_FN':'层 1：Mac Fn（原厂；Caps 位显式 KC_CAPS）',
 'VIM_LAYER_WIN_BASE':'层 2：Win BASE（原厂；Caps 位=KC_LCTL）',
 'VIM_LAYER_WIN_FN':'层 3：Win Fn（原厂；Caps 位显式 KC_CAPS）',
 'VIM_LAYER_SIDE':'层 4：侧灯层（原厂）','5':'层 5：VIA 空层','6':'层 6：VIA 空层','7':'层 7：VIA 空层',
 'VIM_LAYER_NORMAL':'层 8：NORMAL','VIM_LAYER_D_OP':'层 9：D_OP（d 操作符目标层）',
 'VIM_LAYER_C_OP':'层 10：C_OP（c 操作符目标层；自叠位 C(4,4)）',
 'VIM_LAYER_Y_OP':'层 11：Y_OP（y 操作符目标层；自叠位 Y(2,6)）',
 'VIM_LAYER_VISUAL':'层 12：VISUAL（字符选）','VIM_LAYER_VLINE':'层 13：VLINE（行选）',
 'VIM_LAYER_MOUSE':'层 14：MOUSE（鼠标模式）',
 'VIM_LAYER_FUNCTION':'层 15：FUNCTION（右 Alt 按住；除功能键外全部显式 KC_NO）'}
names=['VIM_LAYER_MAC_BASE','VIM_LAYER_MAC_FN','VIM_LAYER_WIN_BASE','VIM_LAYER_WIN_FN','VIM_LAYER_SIDE',
 '5','6','7','VIM_LAYER_NORMAL','VIM_LAYER_D_OP','VIM_LAYER_C_OP','VIM_LAYER_Y_OP',
 'VIM_LAYER_VISUAL','VIM_LAYER_VLINE','VIM_LAYER_MOUSE','VIM_LAYER_FUNCTION']
key=lambda n: int(n) if n.isdigit() else n
hdr='''/* Air75 V2 Vim 键图（B 版）——16 层键图（由 测试/gen_keymap_b.py 生成，勿手改参数顺序）
 *
 * 0-4：原厂层；Caps 改动：BASE 0/2 的 (3,0)=KC_LCTL、原厂 Fn 1/3 的 (3,0)=KC_CAPS（D-04）。
 * 5-7：VIA 空层。8-15：Vim 层（逐格按规格与测试规则 B 静态表）。
 * LAYOUT_ansi_84 顺序：r0 16 + r1 15 + r2 15 + r3 14 + r4 14 + 底排 10 = 84。
 * 原厂驱动源码不改动。
 */
#include QMK_KEYBOARD_H

#include "vim_config.h"

#define OP_PASS VIM_PASS

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
'''
body=[]
for n in names:
    m=L[key(n)]; toks=[m[p] for p in order]; i=0
    body.append("    /* ===== %s ===== */"%comments[n])
    body.append("    [%s] = LAYOUT_ansi_84("%n)
    for rl in (16,15,15,14,14,10):
        body.append("        "+", ".join(toks[i:i+rl])+("," if i+rl<84 else "),"))
        i+=rl
    body.append("")
tail='''};

bool rgb_matrix_indicators_user(void) {
    vim_indicators();
    return true; /* 必须 true：否则原厂 BAT_NUM 与 84 号灯置黑被短路（D-18） */
}

void keyboard_post_init_user(void) {
    vim_init();
}
'''
open('../../../keymaps/vim-b/keymap.c','w').write(hdr+"\n".join(body)+tail)
print("wrote keymap.c")
