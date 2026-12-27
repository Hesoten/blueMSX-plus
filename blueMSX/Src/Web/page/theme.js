// The popup menu, and the frame around the MSX screen with the theme picture from the worker and a menu bar.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const Menu = (() => {
  let box;                      // the element
  let from = null;              // { x, y, side, focus } of the open menu
  let at = null;                // the button that opened the menu, or null
  let close = () => {};

  // items: { label, act, sub: items, on: checked, off: disabled }, or null for a separator.
  // back: { label, items, back } of the menu that a submenu was opened from, or null.
  function fill(items, back) {
    box.replaceChildren();
    if (back) add({ label: '‹ ' + back.label, act: () => fill(back.items, back.back), stay: true });
    for (const item of items) {
      if (!item) box.append(document.createElement('hr'));
      else if (!item.sub) add(item);
      else add({ ...item, act: () => fill(item.sub, { label: item.label, items, back }), stay: true });
    }
    place();
    if (from.focus) box.querySelector('button:not(:disabled)')?.focus({ preventScroll: true });
  }

  // stay: the menu stays open.
  function add({ label, act, sub, on, off, stay }) {
    const button = document.createElement('button');
    button.setAttribute('role', on === undefined ? 'menuitem' : 'menuitemcheckbox');
    if (on !== undefined) button.setAttribute('aria-checked', !!on);
    button.textContent = label;
    if (sub) button.className = 'sub';
    button.disabled = !!off;
    button.onclick = () => {
      if (!stay) close();
      act();
    };
    box.append(button);
  }

  // Moves the menu beside its button, or to its point, and into the window.
  function place() {
    const { width, height } = box.getBoundingClientRect();
    if (at?.isConnected) {
      const button = at.getBoundingClientRect();
      if (from.side === 'right') Object.assign(from, { x: button.right + 6, y: button.top });
      if (from.side === 'above') Object.assign(from, { x: button.left, y: button.top - height - 6 });
      if (from.side === 'below') Object.assign(from, { x: button.left, y: button.bottom + 4 });
    }
    box.style.left = Math.max(4, Math.min(innerWidth - width - 4, from.x)) + 'px';
    box.style.top = Math.max(4, Math.min(innerHeight - height - 4, from.y)) + 'px';
  }

  // way: 1 for the next item, -1 for the previous one.
  function moveFocus(way) {
    const all = [...box.querySelectorAll('button:not(:disabled)')], i = all.indexOf(document.activeElement);
    const first = way > 0 ? 0 : all.length - 1;
    all[i < 0 ? first : (i + way + all.length) % all.length]?.focus();
  }

  // Opens the menu at a point, or beside the button more.at. closed() is called when it closes.
  function open(items, x, y, closed, more = {}) {
    close();
    at = more.at ?? null;
    box ??= document.getElementById('menu');
    from = { x, y, side: more.side, focus: more.focus ?? true };
    box.hidden = false;
    fill(items, null);
    const away = e => { if (!box.contains(e.target) && !at?.contains(e.target)) close(); };
    const key = e => {
      if (e.key === 'Escape') {
        close();
        e.preventDefault();
        e.stopImmediatePropagation();
        return;
      }
      const way = { ArrowDown: 1, ArrowUp: -1 }[e.key];
      if (!way) return;
      moveFocus(way);
      e.preventDefault();
    };
    const turned = () => close();
    close = () => {
      close = () => {};
      box.hidden = true;
      removeEventListener('pointerdown', away, true);
      removeEventListener('keydown', key, true);
      removeEventListener('resize', turned);
      closed?.();
    };
    addEventListener('pointerdown', away, true);
    addEventListener('keydown', key, true);
    addEventListener('resize', turned);
  }

  // Opens the menu beside a button, or closes it if that button opened it. An item gets the focus only when the button
  // was pressed with a key (byKey), because a space typed for the game would otherwise select it.
  function toggle(button, items, side, byKey) {
    const same = at === button && !box.hidden;
    close();
    if (same) return;
    button.setAttribute('aria-expanded', 'true');
    open(items, 0, 0, () => {
      button.setAttribute('aria-expanded', 'false');
      if (byKey) button.focus({ preventScroll: true });
    }, { at: button, side, focus: byKey });
  }

  return {
    open,
    toggle,
    close: () => close(),
    get isOpen() { return !!box && !box.hidden; }
  };
})();

class Theme {
  // bar: [title, () => items] for each menu. point(x, y, button) sends a pointer event to the worker, with button 1 for
  // press, 0 for release and -1 for move.
  constructor(frame, bar, point) {
    this.frame = frame;
    this.skin = frame.querySelector('#skin');
    this.paint = this.skin.getContext('2d');
    this.bar = frame.querySelector('#bar');
    this.mon = frame.querySelector('#mon');
    this.tip = frame.querySelector('#tip');
    this.now = null;            // the layout in use, or null
    this.titles = bar.map(([title]) => title);
    for (const [title, items] of bar) this.addMenu(title, items);
    this.listen(point);
  }

  addMenu(title, items) {
    const button = document.createElement('button');
    button.textContent = T(title);
    button.setAttribute('role', 'menuitem');
    button.setAttribute('aria-haspopup', 'menu');
    // Pressing the button of the open menu only closes the menu.
    button.onpointerdown = () => { if (button.classList.contains('open')) button.dataset.was = 1; };
    button.onclick = () => {
      if (button.dataset.was) {
        delete button.dataset.was;
        return;
      }
      const { left, bottom } = button.getBoundingClientRect();
      button.classList.add('open');
      Menu.open(items(), left, bottom, () => button.classList.remove('open'));
    };
    this.bar.append(button);
  }

  listen(point) {
    let finger = null;          // id of the pressed pointer
    const send = (e, button) => {
      const { left, top, width, height } = this.skin.getBoundingClientRect();
      const x = e.clientX - left, y = e.clientY - top;
      if (this.now) point(Math.floor(x / width * this.now.w), Math.floor(y / height * this.now.h), button);
      this.tip.style.left = Math.min(width - 90, x + 12) + 'px';
      this.tip.style.top = Math.max(0, y - 34) + 'px';
    };
    const leave = () => {
      point(-1, -1, -1);
      this.hint('');
    };
    this.skin.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
    this.skin.addEventListener('contextmenu', e => e.preventDefault());
    this.skin.onpointerdown = e => {
      if (finger !== null || e.button) return;
      finger = e.pointerId;
      this.skin.setPointerCapture(finger);
      send(e, 1);
    };
    this.skin.onpointermove = e => { if (finger === null || finger === e.pointerId) send(e, -1); };
    this.skin.onpointerup = this.skin.onpointercancel = e => {
      if (e.pointerId !== finger) return;
      finger = null;
      send(e, 0);
      if (e.pointerType === 'touch') leave();
    };
    this.skin.onpointerleave = () => { if (finger === null) leave(); };
  }

  relabel() {
    this.titles.forEach((title, i) => { this.bar.children[i].textContent = T(title); });
  }

  // layout: from the worker, or null to show only the MSX screen. The theme has a size of w x h pixels, the screen is
  // at x, y with a size of ew x eh, and corners has the coordinates of the outline if the theme is not a rectangle.
  set(layout) {
    this.now = layout;
    this.frame.parentElement.parentElement.style.setProperty('--ratio', layout ? layout.w / layout.h : 4 / 3);
    this.skin.hidden = this.bar.hidden = !layout;
    if (!layout) {
      Object.assign(this.mon.style, { left: 0, top: 0, width: '100%', height: '100%' });
      this.frame.style.clipPath = '';
      return;
    }
    const { w, h, x, y, ew, eh, bar, colors, corners } = layout;
    const across = pixels => pixels / w * 100, down = pixels => pixels / h * 100;       // in percent
    const put = (element, left, top, width, height) => Object.assign(element.style, {
      left: across(left) + '%', top: down(top) + '%', width: across(width) + '%', height: down(height) + '%'
    });
    put(this.mon, x, y, ew, eh);
    const points = [];
    for (let i = 0; i < corners.length; i += 2) {
      points.push(`${across(corners[i]).toFixed(3)}% ${down(corners[i + 1]).toFixed(3)}%`);
    }
    this.frame.style.clipPath = points.length ? `polygon(${points.join(',')})` : '';
    if (this.skin.width !== w || this.skin.height !== h) {
      this.skin.width = w;
      this.skin.height = h;
    }
    put(this.bar, ...bar);
    ['--back', '--focus', '--text'].forEach((name, i) => this.bar.style.setProperty(name, Theme.color(colors[i])));
    this.bar.style.fontSize = `max(9px, ${across(14)}cqw)`;
  }

  // color: 0xBBGGRR.
  static color(color) {
    return `rgb(${color & 255} ${color >> 8 & 255} ${color >> 16 & 255})`;
  }

  draw({ skin, x, y, w, h, texts }) {
    if (!this.now) return;
    this.paint.putImageData(new ImageData(new Uint8ClampedArray(skin), w, h), x, y);
    for (const text of texts) this.write(text);
  }

  write({ x, y, w, h, color, right, text }) {
    const { paint } = this;
    paint.save();
    paint.beginPath();
    paint.rect(x, y, w, h);
    paint.clip();
    paint.font = `${Math.abs(h) * 0.8}px sans-serif`;
    paint.textBaseline = 'top';
    paint.textAlign = right ? 'right' : 'left';
    paint.fillStyle = Theme.color(color);
    paint.fillText(text, right ? x + w : x, y);
    paint.restore();
  }

  hint(text) {
    this.tip.textContent = text;
    this.tip.hidden = !text;
  }
}
