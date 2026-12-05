#!/usr/bin/env node
/*
 * 宿主语义回放器（P0-1）
 *
 * 输入：trace_runner 输出的固件 HID 帧（JSON）
 * 过程：在真实 Chromium <textarea> 中按帧重放 Shift+方向 / Home / End /
 *       Enter / Ctrl+C/X/V 等键；Ctrl+C/X/V 用页面内剪贴板模型拦截，
 *       其余按键交给 Chromium 原生文本编辑行为。
 * 输出：最终文本 / 选区 / 剪贴板，与 Vim 语义期望比对。
 *
 * 用法：
 *   node run.js           断言模式（有 FAIL 退出 1）
 *   node run.js --probe   只输出实测值，不断言
 *   node run.js --filter=vk_d
 *
 * 说明：这不是“真机”，而是把评审者手工做的 Chromium 验证固化成每次可跑的回归。
 *       真机差异（VS Code / macOS 原生控件 / 终端）仍由 device 清单负责。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const HERE = __dirname;
const OUT = path.join(HERE, 'out');
const TRACE = path.join(OUT, 'trace_runner');

/* Playwright：优先常规 require，找不到时用 DSH profile 内的安装。 */
function loadPlaywright() {
  try {
    return require('playwright');
  } catch (e) {
    return require('/home/springremember/.dsh/profiles/web/node_modules/playwright');
  }
}

const SCENARIOS = [
  /* id, 文本, 初始光标, 期望剪贴板, 期望最终文本 */
  { id: 'vhh_y',     text: 'abcdef',   caret: 5, clip: 'def',  value: 'abcdef' },
  { id: 'vhhh_y',    text: 'abcdef',   caret: 5, clip: 'cdef', value: 'abcdef' },
  { id: 'v3h_d',     text: 'abcdef',   caret: 5, value: 'ab' },
  { id: 'vk_d',      text: 'abc\ndef', caret: 4, value: 'ef' },
  { id: 'vb_d',      text: 'abc def',  caret: 6, value: 'abc ' },
  { id: 'v0_d',      text: 'abc def',  caret: 6, value: '' },
  { id: 'vgg_d',     text: 'abc\ndef', caret: 5, value: 'f' },
  { id: 'yy_p',      text: 'abc\ndef', caret: 1, value: 'abc\nabc\ndef' },
  { id: 'dd_p',      text: 'abc\ndef', caret: 1, value: 'def\nabc' }, /* 允许行尾一个换行 */
  { id: 'V_y_p',     text: 'abc\ndef', caret: 1, value: 'abc\nabc\ndef' },
  { id: 'fn_caps',   text: '',         caret: 0, noCtrl: true },
  { id: 'fn_caps_f1',text: '',         caret: 0, noCtrl: true },
];

/* HID usage -> Playwright 键名（仅覆盖本套场景用到的键）。 */
function hidToKey(u) {
  if (u >= 0x04 && u <= 0x1d) return String.fromCharCode('a'.charCodeAt(0) + (u - 0x04));
  if (u >= 0x1e && u <= 0x27) return String.fromCharCode('1'.charCodeAt(0) + (u - 0x1e)); // 1..9,0
  if (u >= 0x3a && u <= 0x45) return 'F' + (u - 0x39);
  const map = {
    0x28: 'Enter', 0x29: 'Escape', 0x2a: 'Backspace', 0x2b: 'Tab', 0x2c: ' ',
    0x2d: '-', 0x2e: '=', 0x2f: '[', 0x30: ']', 0x31: '\\', 0x33: ';', 0x34: "'",
    0x35: '`', 0x36: ',', 0x37: '.', 0x38: '/', 0x39: 'CapsLock',
    0x46: 'PrintScreen', 0x48: 'Pause', 0x49: 'Insert',
    0x4a: 'Home', 0x4b: 'PageUp', 0x4c: 'Delete', 0x4d: 'End', 0x4e: 'PageDown',
    0x4f: 'ArrowRight', 0x50: 'ArrowLeft', 0x51: 'ArrowDown', 0x52: 'ArrowUp',
    0xe0: 'Control', 0xe1: 'Shift', 0xe2: 'Alt', 0xe3: 'Meta',
    0xe4: 'Control', 0xe5: 'Shift', 0xe6: 'Alt', 0xe7: 'Meta',
  };
  return map[u] || null;
}

/* QMK 修饰位 -> Playwright 修饰键。bit0..7 对应 LCTRL..RGUI。 */
function modsToKeys(mods) {
  const names = ['Control', 'Shift', 'Alt', 'Meta', 'Control', 'Shift', 'Alt', 'Meta'];
  const out = [];
  for (let i = 0; i < 8; i++) if (mods & (1 << i)) out.push(names[i]);
  return out;
}

function trace(scenario) {
  const r = spawnSync(TRACE, [scenario], { encoding: 'utf8' });
  if (r.status !== 0) throw new Error(`trace_runner ${scenario} 失败: ${r.stderr || r.status}`);
  return JSON.parse(r.stdout.trim());
}

async function replay(browser, sc, frames) {
  const page = await browser.newPage();
  await page.setContent(`<!doctype html><meta charset="utf-8">
    <textarea id="t" spellcheck="false" style="width:80ch;height:20ch"></textarea>`);
  await page.evaluate(({ text, caret }) => {
    const ta = document.getElementById('t');
    ta.value = text;
    ta.focus();
    ta.setSelectionRange(caret, caret);
    window.__clip = '';
    ta.addEventListener('keydown', (e) => {
      if (!(e.ctrlKey || e.metaKey)) return;
      const k = (e.key || '').toLowerCase();
      const s = ta.selectionStart, en = ta.selectionEnd;
      if (k === 'c') {
        e.preventDefault();
        window.__clip = ta.value.slice(s, en);
      } else if (k === 'x') {
        e.preventDefault();
        window.__clip = ta.value.slice(s, en);
        ta.setRangeText('', s, en, 'start');
      } else if (k === 'v') {
        e.preventDefault();
        ta.setRangeText(window.__clip || '', s, en, 'end');
      }
    }, true);
  }, { text: sc.text, caret: sc.caret });

  for (const f of frames) {
    if (f.type !== 'kbd') continue;
    const mods = modsToKeys(f.mods);
    const keys = f.keys.map(hidToKey).filter(Boolean);
    if (!keys.length) continue;
    for (const m of mods) await page.keyboard.down(m);
    for (const k of keys) await page.keyboard.down(k);
    for (const k of keys.slice().reverse()) await page.keyboard.up(k);
    for (const m of mods.slice().reverse()) await page.keyboard.up(m);
  }
  await page.waitForTimeout(10);
  const got = await page.evaluate(() => {
    const ta = document.getElementById('t');
    return { value: ta.value, selStart: ta.selectionStart, selEnd: ta.selectionEnd, clip: window.__clip };
  });
  await page.close();
  return got;
}

function checkFrames(sc, frames) {
  // Fn 层 Caps 场景：不应出现 LCTL；更不应出现 LCTL + Caps/F1。
  const forbidden = [];
  for (const f of frames) {
    if (f.type !== 'kbd') continue;
    if (f.mods & 0x01) {
      const keys = f.keys || [];
      if (!keys.length || keys.includes(0x39) || keys.includes(0x3a)) {
        forbidden.push(f);
      }
    }
  }
  return forbidden;
}

function fmt(s) {
  return JSON.stringify(s);
}

(async () => {
  const probe = process.argv.includes('--probe');
  const filterArg = process.argv.find(a => a.startsWith('--filter='));
  const filter = filterArg ? filterArg.slice('--filter='.length) : null;
  fs.mkdirSync(OUT, { recursive: true });
  /* 浏览器临时目录放项目外（~/.cache），避免 NFS 上的 user-data-dir 让 Chromium 崩溃；
     仍不使用 /tmp。 */
  const browserTmp = path.join(process.env.HOME || '/home/springremember', '.cache', 'dsh-semantic-chrome', 'tmp');
  fs.mkdirSync(browserTmp, { recursive: true });
  process.env.TMPDIR = browserTmp;
  process.env.TMP = browserTmp;
  process.env.TEMP = browserTmp;

  const { chromium } = loadPlaywright();
  const browser = await chromium.launch({
    headless: true,
    executablePath: fs.existsSync('/usr/bin/chromium') ? '/usr/bin/chromium' : '/usr/bin/google-chrome',
    args: ['--no-sandbox', '--disable-gpu', '--disable-dev-shm-usage'],
  });

  const rows = [];
  let pass = 0, fail = 0;
  for (const sc of SCENARIOS) {
    if (filter && !sc.id.includes(filter)) continue;
    let t;
    try {
      t = trace(sc.id);
    } catch (e) {
      rows.push({ id: sc.id, ok: false, why: e.message });
      fail++;
      continue;
    }
    if (sc.noCtrl) {
      const bad = checkFrames(sc, t.frames);
      const ok = bad.length === 0;
      rows.push({ id: sc.id, ok, why: ok ? '' : `出现 ${bad.length} 个带 LCTL 的帧` });
      ok ? pass++ : fail++;
      continue;
    }
    const got = await replay(browser, sc, t.frames);
    const problems = [];
    const norm = (v) => (v.endsWith('\n') ? v.slice(0, -1) : v);
    if (sc.value !== undefined && norm(got.value) !== norm(sc.value))
      problems.push(`文本期望 ${fmt(sc.value)} 实际 ${fmt(got.value)}`);
    if (sc.clip !== undefined && got.clip !== sc.clip)
      problems.push(`剪贴板期望 ${fmt(sc.clip)} 实际 ${fmt(got.clip)}`);
    const ok = problems.length === 0;
    rows.push({
      id: sc.id, ok, why: problems.join('；'),
      expected: { text: sc.text, caret: sc.caret, value: sc.value, clip: sc.clip },
      actual: got,
    });
    ok ? pass++ : fail++;
  }
  await browser.close();

  const lines = [];
  lines.push('# 宿主语义回放结果');
  lines.push('');
  lines.push(`- 生成时间：${new Date().toISOString()}`);
  lines.push(`- 场景：PASS=${pass} FAIL=${fail}`);
  lines.push(`- 说明：帧来自 trace_runner（真实实现 + A 版夹具），键在 Chromium <textarea> 中重放；Ctrl+C/X/V 由页面内剪贴板模型处理。`);
  lines.push('');
  lines.push('| 场景 | 结果 | 实测文本 / 剪贴板 | 期望 / 原因 |');
  lines.push('|---|---|---|---|');
  for (const r of rows) {
    if (r.actual) {
      lines.push(`| ${r.id} | ${r.ok ? 'PASS' : '**FAIL**'} | value=${fmt(r.actual.value)} clip=${fmt(r.actual.clip)} sel=${r.actual.selStart}-${r.actual.selEnd} | ${r.ok ? '—' : r.why} |`);
    } else {
      lines.push(`| ${r.id} | ${r.ok ? 'PASS' : '**FAIL**'} | — | ${r.why || '无 LCTL 帧'} |`);
    }
  }
  lines.push('');
  const md = lines.join('\n') + '\n';
  fs.writeFileSync(path.join(OUT, '结果.md'), md);
  fs.writeFileSync(path.join(OUT, '结果.json'), JSON.stringify({ generated: new Date().toISOString(), pass, fail, rows }, null, 2));
  process.stdout.write(md);
  if (probe) {
    console.log('（--probe：仅输出实测值，不因 FAIL 退出）');
    process.exit(0);
  }
  process.exit(fail === 0 ? 0 : 1);
})().catch((e) => {
  console.error(e && e.stack ? e.stack : e);
  process.exit(2);
});
