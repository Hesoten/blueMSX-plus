// The Control Deck of the Windows version (Win32/ImGui/ControlDeck) as a row of buttons under the picture.
// Power and reset are omitted because the page has buttons for them elsewhere.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

class Deck {
  static ICONS = {
    run: '<path d="M8 5.5v13l10.5-6.5z"/>',
    pause: '<path d="M7 5.5h3.4v13H7zM13.6 5.5H17v13h-3.4z"/>',
    back: '<path d="M5.5 6H8v12H5.5zM18.5 6v12L9.5 12z"/>',
    on: '<path d="M16 6h2.5v12H16zM5.5 6v12l9-6z"/>',
    rewind: '<path d="M12 6v12l-8.5-6zM20.5 6v12L12 12z"/>',
    fast: '<path d="M12 6v12l8.5-6zM3.5 6v12l8.5-6z"/>',
    backTo: '<path d="M3 5h18v14H3zm1.8 1.8v10.4h14.4V6.8z" fill-rule="evenodd"/><path d="M14.5 8.3v7.4L8.7 12z"/>',
    onTo: '<path d="M3 5h18v14H3zm1.8 1.8v10.4h14.4V6.8z" fill-rule="evenodd"/><path d="M9.5 8.3v7.4l5.8-3.7z"/>'
  };
  static SPEEDS = [100, 25, 10];
  static percentToLog = percent => Math.round(50 + 15.0515 * Math.log2(percent / 100));    // same formula as EmulatorSpeed.c

  // act: callbacks run(), step(way, change), hold(which, on), speed(setting value) and say(text). way is -1 or 1,
  // and change steps to the next picture that differs.
  constructor(box, act) {
    Object.assign(this, { box, act, state: 2, now: {}, speed: 50, held: null, buttons: {}, why: {} });
    const add = (parent, tag, className) =>
      parent.appendChild(Object.assign(document.createElement(tag), { className }));
    const group = () => add(box, 'div', 'keys');
    const button = (parent, name, press) => {
      const element = this.buttons[name] = document.createElement('button');
      const icon = Deck.ICONS[name];
      element.innerHTML = icon ? `<svg viewBox="0 0 24 24" aria-hidden="true">${icon}</svg>` : '';
      element.onclick = e => {
        if (this.why[name]) act.say(this.why[name]);
        else press?.();
        if (e.detail) element.blur();
      };
      parent.append(element);
      return element;
    };
    const first = group(), second = group(), third = group();
    button(first, 'run', () => act.run());
    button(first, 'back', () => act.step(-1, false));
    button(first, 'on', () => act.step(1, false));
    button(first, 'backTo', () => act.step(-1, true));
    button(first, 'onTo', () => act.step(1, true));
    for (const name of ['rewind', 'fast']) this.holds(button(second, name), name);
    for (const percent of Deck.SPEEDS) {
      button(third, 'speed' + percent, () => act.speed(Deck.percentToLog(percent))).textContent = percent + '%';
    }
    this.read = add(box, 'p', 'read');
    this.word = this.read.appendChild(document.createElement('span'));
    this.frame = this.read.appendChild(document.createElement('span'));
    for (const type of ['blur', 'pagehide']) addEventListener(type, () => this.letGo());
    document.addEventListener('visibilitychange', () => this.letGo());
    this.show();
  }

  // Makes a button act only while it is held.
  holds(button, name) {
    const press = () => {
      if (this.why[name] || this.held) return;
      this.held = name;
      button.setAttribute('aria-pressed', true);
      this.act.hold(name, true);
    };
    const release = () => { if (this.held === name) this.letGo(); };
    button.onpointerdown = e => {
      if (e.button) return;
      button.setPointerCapture(e.pointerId);
      press();
    };
    button.onpointerup = button.onpointercancel = button.onlostpointercapture = release;
    button.oncontextmenu = e => e.preventDefault();
    button.onkeydown = e => { if (['Enter', 'Space'].includes(e.code) && !e.repeat) press(); };
    button.onkeyup = button.onblur = release;
  }

  letGo() {
    const name = this.held;
    if (!name) return;
    this.held = null;
    this.buttons[name].setAttribute('aria-pressed', false);
    this.act.hold(name, false);
  }

  // state: 0 running, 1 paused, 2 off. now: the latest deck message from the worker. speed: the speed setting.
  set({ state = this.state, now = this.now, speed = this.speed }) {
    if (state === 2) {
      this.letGo();
      now = {};
    }
    Object.assign(this, { state, now, speed });
    if (this.box.parentElement.hidden) return;
    const gave = now.gaveUp && !this.gave;
    this.gave = now.gaveUp;
    this.show();
    if (gave && !this.read.offsetWidth) this.act.say(this.word.textContent);      // the text is hidden in a narrow row
  }

  stateText() {
    const { state, now } = this;
    if (state === 2) return T('停止中');
    if (!state) return T('実行中');
    if (now.gaveUp === 1) return T('戻れません');
    if (now.gaveUp === 2) return T('更新なし');
    return T('一時停止');
  }

  show() {
    const { state, now, why } = this;
    // Reasons why buttons cannot be used, by the numbers in the deck message.
    const off = state === 2 && T('停止中は使用できません');
    const cannot = [, T('設定で巻き戻し再生が無効のため使用できません'),
      T('ネットワークの通信中または通信直後は使用できません'),
      T('別のビデオチップの画面を表示している間は使用できません'),
      T('次の起動から使用できます')];
    why.back = why.backTo = off || cannot[now.step];
    why.rewind = off || cannot[now.rewind];
    why.on = why.onTo = why.fast = off;
    const label = {
      run: state ? T('実行') : T('一時停止'),
      back: T('1 フレーム戻す'),
      on: T('1 フレーム進める'),
      backTo: T('前の画面更新まで戻す'),
      onTo: T('次の画面更新まで進める'),
      rewind: T('巻き戻し再生（押している間）'),
      fast: T('最高速度で実行（押している間）')
    };
    for (const percent of Deck.SPEEDS) label['speed' + percent] = T('{0}% の速度で実行', percent);
    for (const [name, button] of Object.entries(this.buttons)) {
      button.setAttribute('aria-label', label[name]);
      button.title = label[name] + (why[name] ? '\n' + why[name] : '');
      button.setAttribute('aria-disabled', !!why[name]);
    }
    this.buttons.run.firstChild.innerHTML = Deck.ICONS[state ? 'run' : 'pause'];
    this.buttons.backTo.setAttribute('aria-pressed', now.seeking < 0);
    this.buttons.onTo.setAttribute('aria-pressed', now.seeking > 0);
    for (const percent of Deck.SPEEDS) {
      this.buttons['speed' + percent].setAttribute('aria-pressed', this.speed === Deck.percentToLog(percent));
    }
    this.word.textContent = this.stateText();
    this.word.dataset.state = state;
    this.frame.textContent = now.frame === undefined ? '' : T('フレーム {0}', now.frame);
  }
}
