#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""device 子目标：输出真机 V01-V20 UNVERIFIED 清单（README §5.6 / TESTING §11）"""
ITEMS = [
 ("V01","全命令宿主效果","未实现/未上机","macOS+Windows 逐条执行并录屏+帧日志"),
 ("V02","无线 6dd/9dd 时延","需真实 RF","BLE1/2.4G 各 10 次计时核对"),
 ("V03","250 动作耗时","需打点","逻辑分析仪/console 测帧间隔"),
 ("V04","睡眠唤醒一致性","未测","RF 6min/USB 挂起后查影子/栈/层/灯"),
 ("V05","链路切换/拨档/复位","未测","切 BLE/拨档/长按复位后查状态"),
 ("V06","8 色观感与优先级","未测","暗室拍照比对，84 号不亮"),
 ("V07","右 Alt+Q/W/R/T 副作用","未测","USB/无线两档，长按重配对"),
 ("V08","VIA 层隔离与 EEPROM","未测","DKL=8/MAX_LAYER=16 后 VIA 可见层数"),
 ("V09","Caps=Ctrl 宿主组合","未测","mac/win 组合键与 Fn+Caps"),
 ("V10","VIM_FN 与侧灯层 4","未测","Fn+M 进层 4 两种松开顺序"),
 ("V11","固件尺寸/RAM 余量","未测","size 输出 + 压测"),
 ("V12","Shift+Esc 左右差异","未测","左 ~ / 右 ` 且不残留"),
 ("V13","鼠标手感","未测","Space 拖动/方向键/滚轮"),
 ("V14","同 scan 场景","未测","每项 20 次 0 失败"),
 ("V15","250/100 边界","未测","100j/250x/246dd"),
 ("V16","断电/复位后层状态","未测","拔电池重连默认 Insert"),
 ("V17","第 85 颗 LED","未测","点亮确认被置黑无副作用"),
 ("V18","NKRO 档位差异","未测","Mac 6KRO / Win NKRO 6+ 键"),
 ("V19","Bootmagic 与 Esc","未测","插线长按 DFU 与短按 Vim 判定"),
 ("V20","EECONFIG_USER 9>8","未测","改侧灯设置重启验证"),
]
print("# 真机清单（device 子目标）—— 全部 UNVERIFIED，不得当 PASS")
print("# 生成时间：脚本运行时刻；判定：交付前逐条清零（README §5.6）")
for i,n,why,how in ITEMS:
    print("%s\tUNVERIFIED\t%s\t%s\t%s" % (i, n, why, how))
print("\n合计：20 项 UNVERIFIED")
