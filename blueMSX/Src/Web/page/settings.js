// The emulator settings. They have the same names as in the Windows version. name is the name of the setting in
// WebSettings.c.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

// [title, items] of each tab. An item is a heading [text], { press } for a button of the page, { own } for another
// control of the page, { version } for the version, or a setting with check, list or range for its control.
const SETTINGS = (() => {       // T later
  const list = (...labels) => labels.map((label, i) => [i, label]);
  const percent = v => v + '%', times = v => (v / 100).toFixed(2);
  const boot = true;            // the setting takes effect at the next start
  // Returns a checkbox for each engine and a list that selects the audible one. The audible one cannot be off.
  const engines = (active, all) => {
    const isOn = (v, number) => !!v[all.find(engine => engine[0] === number)[2] + 'On'];
    return [
      ...all.map(([number, label, name]) => ({ name, label, check: true, boot, when: v => v[active] !== number })),
      { name: active, label: '出音バックエンド', list: all, offered: isOn }
    ];
  };
  // The scanline presets, as values of scanDepth and scanShape.
  const SCANLINES = [[30, 25], [0, 50], [0, 75], [0, 100]];
  const scanPreset = v => {
    const i = SCANLINES.findIndex(([depth, shape]) => v.scanDepth === depth && v.scanShape === shape);
    return i < 0 ? SCANLINES.length : i;
  };
  const putScanPreset = i => {
    if (i >= SCANLINES.length) return {};
    const [scanDepth, scanShape] = SCANLINES[i];
    return { scanDepth, scanShape };
  };
  const speedText = v => {
    const factor = 2 ** ((v - 50) / 15.0515);
    return `${(3.579545 * factor).toFixed(3)}MHz (${Math.round(factor * 100)}%)`;
  };
  return [
    ['ビデオ', [
      ['一般'],
      { name: 'scaling', label: '拡大フィルタ', when: v => !v.filter,
        list: list('ニアレスト', 'シャープバイリニア', 'バイリニア(2xプリスケール)', 'バイリニア') },
      { name: 'aspect', label: 'アスペクト比', list: list('自動', '引き伸ばし', 'PAL', 'NTSC', '1:1') },
      { name: 'border', label: 'ボーダー色を拡張', check: true },
      { name: 'crop', label: 'クロッピング種別', list: list('なし', 'MSX1', 'MSX1+8', 'MSX2', 'MSX2+8', 'カスタム') },
      ...[['cropLeft', '左'], ['cropRight', '右'], ['cropTop', '上'], ['cropBottom', '下']]
        .map(([name, label]) => ({ name, label, range: [0, 100], usual: 0, text: String, only: v => v.crop === 5 })),
      ['スキャンライン'],
      { name: 'scanlines', label: 'スキャンライン', check: true },
      { label: 'プリセット', list: list('穏やか', '標準', '鋭い', 'トリニトロン', 'カスタム'), only: v => v.scanlines,
        get: scanPreset, put: putScanPreset },
      { name: 'scanDepth', label: '深さ', range: [0, 100], usual: 100, text: percent, only: v => v.scanlines,
        get: v => 100 - v.scanDepth, put: depth => ({ scanDepth: 100 - depth }) },
      { name: 'scanShape', label: '鋭さ', range: [0, 100], usual: 50, only: v => v.scanlines,
        text: v => 'p=' + (v / 25).toFixed(2) },
      { name: 'scanAuto', label: '輝度補正: 自動', check: true, only: v => v.scanlines },
      { name: 'scanBright', label: '輝度補正', range: [100, 200], usual: 100, text: times,
        only: v => v.scanlines && !v.scanAuto },
      ['モニター'],
      { name: 'monitor', label: 'モニターの種類', list: list('カラー', 'モノクロ', 'グリーン', 'アンバー') },
      { name: 'filter', label: 'モニターエミュレーション',
        list: list('なし', 'モニター', 'Y/Cケーブル (鮮明)', 'Y/Cケーブル＋ノイズ (鮮明)', 'コンポジット (不鮮明)', 'コンポジット＋ノイズ (不鮮明)') },
      ...[['gamma', 'ガンマ'], ['brightness', '明るさ'], ['contrast', 'コントラスト'], ['saturation', '彩度']]
        .map(([name, label]) => ({ name, label, range: [0, 200], usual: 100, text: times })),
      ['エフェクト'],
      { name: 'deinterlace', label: 'インターレース除去', check: true },
      { name: 'blend', label: '前後フレームを合成表示', check: true },
      { name: 'ghost', label: 'RFモジュレータ', check: true },
      { name: 'ghostWidth', label: '強度', range: [0, 4], usual: 2, text: v => (v / 2).toFixed(1), only: v => v.ghost }
    ]],
    ['サウンド', [
      ['一般'],
      { own: 'buffer', label: 'サウンドバッファ' },
      { name: 'stereo', label: 'ステレオ', check: true },
      ['サウンドのエミュレーション'],
      { name: 'useMusic', label: 'MSX-MUSIC', check: true, boot },
      { name: 'useAudio', label: 'MSX-AUDIO', check: true, boot },
      { name: 'useMoon', label: 'MoonSound', check: true, boot },
      ['MSX-MUSIC バックエンド'],
      ...engines('music', [
        [2, 'emu2413', 'musicEmu'], [3, 'Nuked OPLL', 'musicNuked'], [1, 'original blueMSX', 'musicBlue']
      ]),
      { name: 'opllFilter', label: 'アナログフィルタ',
        list: list('オフ', 'ブライト (LPF 12 kHz)', 'クリア (LPF 8 kHz)', '標準 (LPF 5 kHz)', 'ソフト (LPF 3.5 kHz)',
          'メロウ (LPF 2.3 kHz)', 'カスタム') },
      { name: 'opllLow', label: 'LPF カットオフ', range: [1000, 15000, 100], usual: 5000, text: v => v + ' Hz',
        only: v => v.opllFilter === 6 },
      ['MSX-AUDIO バックエンド'],
      ...engines('audio', [
        [1, 'emu8950', 'audioEmu'], [2, 'openMSX', 'audioOpen'], [0, 'original blueMSX', 'audioBlue']
      ])
    ]],
    ['エミュレーション', [
      ['一般'],
      { name: 'vdpSync', label: 'ビデオ周波数', list: list('自動', '50 Hz', '60 Hz'), boot },
      { name: 'reverse', label: '巻き戻し再生を有効化', check: true, boot },
      { name: 'noLimits', label: 'スプライト数制限を解除', check: true },
      { name: 'rensha', label: '連射', range: [0, 10], usual: 0, text: v => v ? String(v) : T('オフ') },
      { name: 'quirk', label: 'MSX キーボードの癖をエミュレート', check: true },
      ['エミュレーションスピード'],
      { name: 'speed', label: 'エミュレータコア', range: [0, 100], usual: 50, text: speedText },
      { name: 'vdpCommand', label: 'VDPコマンド待ち時間', range: [0, 100], usual: 100, text: percent },
      { name: 'fdcTiming', label: 'FDD アクセス時に高速化', check: true, invert: true },
      { name: 'hddBoost', label: 'HDD/SD カードアクセス時に高速化', check: true },
      { name: 'casBoost', label: 'カセットテープアクセス時に高速化', check: true },
      ['パナソニックスイッチ'],
      { name: 'front', label: '前面[内蔵ソフト]スイッチ', check: true },
      { name: 'pauseSwitch', label: 'ポーズスイッチ', check: true },
      { name: 'audioSwitch', label: 'MSX-AUDIO カートリッジスイッチ', check: true }
    ]],
    ['その他', [
      ['言語 (Language)'],
      { own: 'language', label: '表示言語' },
      ['スリープとバックグラウンド'],
      { own: 'awake', label: '動作中は画面をスリープさせない', only: () => 'wakeLock' in navigator },
      { own: 'behind', label: 'バックグラウンドで再生を続ける' },
      ['パラレルポート'],
      { name: 'printer', label: 'ポート', list: list('なし', 'SiMPL / Covox DAC') },
      ['ドラッグ＆ドロップ'],
      { own: 'dropSlot', label: 'ROM を挿入するスロット' },
      { own: 'dropDrive', label: 'ディスクを挿入するドライブ' },
      ['VR モード'],
      { own: 'webxr', label: 'VR モード (WebXR)', only: () => !!window.msxVrSupported },
      ['情報'],
      { press: 'about', label: '使い方とライセンス' },
      { version: true, label: 'バージョン' }
    ]]
  ];
})();

class SettingsPanel {
  // box: the settings panel. own: functions by name that return a select, checkbox or button of the page.
  // change(name, value) applies a setting to the running machine, and restart() restarts it.
  constructor(box, own, change, restart) {
    Object.assign(this, { box, own, change, values: {}, tab: 0 });
    this.live = false;          // a machine is running
    this.stale = false;         // a changed setting takes effect at the next start
    this.touched = -Infinity;   // time of the last change by the user
    this.rows = new Map();      // rows by the element that contains them
    this.tabs = box.querySelector('[role=tablist]');
    this.body = box.querySelector('[role=tabpanel]');
    this.again = box.querySelector('[data-again]');
    this.again.onclick = () => restart();
    SETTINGS.forEach(([title], i) => {
      const button = document.createElement('button');
      button.textContent = T(title);
      button.setAttribute('role', 'tab');
      button.onclick = () => this.show(i);
      this.tabs.append(button);
    });
    this.show(0);
  }

  show(tab) {
    this.tab = tab;
    [...this.tabs.children].forEach((button, i) => button.setAttribute('aria-selected', i === tab));
    this.fill(this.body, SETTINGS[tab][1]);
    this.box.scrollTop = 0;
  }

  relabel() {
    const at = this.box.scrollTop, own = document.activeElement?.dataset.own;
    [...this.tabs.children].forEach((button, i) => { button.textContent = T(SETTINGS[i][0]); });
    this.show(this.tab);
    this.box.scrollTop = at;
    if (own) this.body.querySelector(`[data-own=${own}]`)?.focus();
  }

  // Replaces the contents of body with a row for each item. update() refreshes the rows.
  fill(body, items) {
    const rows = [];
    this.rows.set(body, rows);
    body.replaceChildren();
    // The rows after each heading are grouped in a card, except in a body outside this panel.
    const add = (parent, tag, properties) =>
      parent.appendChild(Object.assign(document.createElement(tag), properties));
    let group = body === this.body ? null : body;
    for (const item of items) {
      if (Array.isArray(item)) {
        add(body, 'h3', { textContent: T(item[0]) });
        if (body === this.body) group = null;
        continue;
      }
      group ??= add(body, 'div', { className: 'group' });
      const row = add(group, 'label', { className: 'set' });
      add(row, 'span', { textContent: T(item.label) });
      const control = this.control(item);
      row.append(...control.elements ?? [control.input]);
      if (!item.press) rows.push({ item, row, input: control.input, text: control.text });
    }
    this.update();
  }

  // Creates the control of an item. Returns { input, text, elements }. text is the output beside the input, if any, and
  // elements is missing if there is only the input.
  control(item) {
    if (item.press) return this.pressControl(item);
    if (item.version) return this.versionControl();
    if (item.own) return this.ownControl(item);
    if (item.list) return this.listControl(item);
    return item.check ? this.checkControl(item) : this.rangeControl(item);
  }

  pressControl(item) {
    const input = document.createElement('button');
    input.textContent = T('開く');
    input.onclick = () => this.own[item.press]().click();
    return { input };
  }

  // window.pageVersion is set by site/install.js and is missing in a build without it.
  versionControl() {
    const text = document.createElement('output'), input = document.createElement('button');
    input.textContent = T('再起動して更新');
    input.onclick = () => window.pageVersion.update();
    const line = document.createElement('span');
    line.className = 'line';
    line.append(text, input);
    return { input, text, elements: [line] };
  }

  // A copy of a control of the page, which passes its changes on.
  ownControl(item) {
    const input = this.own[item.own]().cloneNode(true);
    input.removeAttribute('id');
    input.dataset.own = item.own;
    input.onchange = () => {
      const real = this.own[item.own]();
      real.value = input.value;
      real.checked = input.checked;
      real.dispatchEvent(new Event('change'));
    };
    return { input };
  }

  listControl(item) {
    const input = document.createElement('select');
    for (const [value, label] of item.list) input.add(new Option(T(label), value));
    input.onchange = () => this.set(item, +input.value);
    return { input };
  }

  checkControl(item) {
    const input = document.createElement('input');
    input.type = 'checkbox';
    input.setAttribute('switch', '');
    input.onchange = () => this.set(item, +input.checked ^ +!!item.invert);
    return { input };
  }

  rangeControl(item) {
    const text = document.createElement('output'), input = document.createElement('input');
    input.type = 'range';
    [input.min, input.max, input.step] = [...item.range, 1];
    input.oninput = () => this.set(item, +input.value);
    // A swipe that starts on the slider and scrolls the panel ends with pointercancel, and the value is restored.
    let before = 0;
    input.onpointerdown = () => { before = this.valueOf(item); };
    input.onpointercancel = () => this.set(item, before);
    input.ondblclick = () => this.set(item, item.usual);
    input.setAttribute('aria-label', T(item.label));
    return { input, text, elements: [text, input] };
  }

  valueOf(item) {
    return item.get ? item.get(this.values) : this.values[item.name];
  }

  // values: the current settings of the machine. They arrive late, so they are ignored while the user changes a value.
  took(values) {
    if (performance.now() - this.touched < 300) return;
    this.values = { ...values };
    this.update();
  }

  set(item, value) {
    this.touched = performance.now();
    const changes = item.put ? item.put(value) : { [item.name]: value };
    for (const [name, changed] of Object.entries(changes)) {
      this.values[name] = changed;
      this.change(name, changed);
    }
    if (item.boot && this.live) this.stale = true;
    this.update();
  }

  update() {
    this.again.hidden = !this.stale;
    for (const row of [...this.rows.values()].flat()) {
      if (row.item.version) this.updateVersion(row);
      else if (row.item.own) this.updateOwn(row);
      else this.updateSetting(row);
    }
    for (const h3 of this.body.querySelectorAll('h3')) {
      const group = h3.nextElementSibling;
      h3.hidden = !group || !group.classList.contains('group') || [...group.children].every(el => el.hidden);
    }
  }

  updateVersion({ row, input, text }) {
    const version = window.pageVersion;
    row.hidden = !version;
    text.value = version?.name() ?? '';
    input.hidden = !version?.waiting;
  }

  updateOwn({ item, row, input }) {
    const real = this.own[item.own]();
    input.value = real.value;
    input.checked = real.checked;
    row.hidden = !!item.only && !item.only();
  }

  updateSetting({ item, row, input, text }) {
    const { values } = this, value = this.valueOf(item);
    if (item.offered) {
      for (const option of input.options) option.hidden = option.disabled = !item.offered(values, +option.value);
    }
    if (item.check) input.checked = !!value !== !!item.invert;
    else input.value = value;
    if (text) text.textContent = item.text(value);
    input.disabled = values.speed === undefined || !!item.when && !item.when(values);
    row.classList.toggle('off', input.disabled);
    row.hidden = !!item.only && !item.only(values);
  }
}
