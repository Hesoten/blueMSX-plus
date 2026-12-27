// Positions of the MSX screen, the viewer and the mixer on the page.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

// A layout is a tree. A leaf is the name of a pane. A branch is { down, at, a, b }, with a above b if down is true and
// a left of b otherwise. at is the size of a in percent. Rectangles are { x, y, w, h }.
class Layout {
  static BAR = 4;               // thickness of the bars between the panes
  static MIN = 15;              // limits of "at"
  static MAX = 85;
  static PRESETS = (() => {     // T later
    const row = (a, b, at = 50) => ({ down: false, at, a, b });
    const col = (a, b, at = 50) => ({ down: true, at, a, b });
    return [
      ['右に縦並び', row('screen', col('viewer', 'mixer'), 45)],
      ['右に横並び', row('screen', row('mixer', 'viewer'), 42)],
      ['左右に配置', row('mixer', row('screen', 'viewer', 62), 28)],
      ['右にビューア、下にミキサー', col(row('screen', 'viewer'), 'mixer', 56)],
      ['下に横並び', col('screen', row('mixer', 'viewer'), 50)],
      ['縦に並べる', col('screen', col('viewer', 'mixer'), 45)],
      ['左に縦並び', row(col('viewer', 'mixer'), 'screen', 55)],
      ['左にビューア、下にミキサー', col(row('viewer', 'screen'), 'mixer', 56)],
      ['上にビューア、下にミキサー', col('viewer', col('screen', 'mixer', 62), 28)]
    ];
  })();

  // panes: elements by name. store: get() and set() for the saved trees, one for a wide page and one for a tall page.
  constructor(box, panes, store) {
    Object.assign(this, { box, panes, store, bars: [], thumbs: [] });
    this.tall = matchMedia('(max-aspect-ratio:1/1)');
    this.mark = document.createElement('div');
    this.mark.id = 'dropMark';
    this.mark.hidden = true;
    box.append(this.mark);
    this.tall.addEventListener('change', () => this.load());
    new ResizeObserver(() => this.place()).observe(box);
    this.load();
  }

  /* ---- the tree ---- */
  static isLeaf(tree) {
    return typeof tree === 'string';
  }

  // Returns the names of all panes in a tree. A stored tree can be damaged, so invalid branches are left out.
  static names(tree) {
    if (Layout.isLeaf(tree)) return [tree];
    if (!tree || !(tree.at >= Layout.MIN && tree.at <= Layout.MAX)) return [];
    return [...Layout.names(tree.a), ...Layout.names(tree.b)];
  }

  // Returns a text that is the same for trees that differ only in the sizes.
  static shape(tree) {
    return JSON.stringify(tree, (name, value) => name === 'at' ? undefined : value);
  }

  // Returns a copy with other leaves. change(name) returns the new subtree for a leaf, or null to remove it.
  static replace(tree, change) {
    if (Layout.isLeaf(tree)) return change(tree);
    const a = Layout.replace(tree.a, change), b = Layout.replace(tree.b, change);
    return a && b ? { ...tree, a, b } : a ?? b;
  }

  get key() {
    return this.tall.matches ? 'layoutTall' : 'layoutWide';
  }

  load() {
    let tree;
    try {
      tree = JSON.parse(this.store.get(this.key, 'null'));
    } catch { /* the preset below is used */ }
    const isComplete = Layout.names(tree).sort().join() === Object.keys(this.panes).sort().join();
    this.tree = isComplete ? tree : structuredClone(Layout.PRESETS[this.tall.matches ? 5 : 0][1]);
    this.place();
  }

  save(tree = this.tree) {
    this.tree = tree;
    this.store.set(this.key, JSON.stringify(tree));
    this.place();
  }

  /* ---- positions ---- */
  static setPosition(element, { x, y, w, h }) {
    Object.assign(element.style, { left: x + 'px', top: y + 'px', width: w + 'px', height: h + 'px' });
  }

  // A hidden pane keeps its place in the tree, and its neighbour fills the space.
  place() {
    let bars = 0;
    const isShown = tree => Layout.isLeaf(tree) ? !this.panes[tree].hidden : isShown(tree.a) || isShown(tree.b);
    const put = (tree, room) => {
      if (Layout.isLeaf(tree)) {
        Layout.setPosition(this.panes[tree], room);
        return;
      }
      if (!isShown(tree.a) || !isShown(tree.b)) {
        put(isShown(tree.a) ? tree.a : tree.b, room);
        return;
      }
      const [at, size] = tree.down ? ['y', 'h'] : ['x', 'w'];
      const first = Math.round((room[size] - Layout.BAR) * tree.at / 100);
      const bar = this.bars[bars] ??= this.bar();
      bars++;
      bar.hidden = false;
      bar.classList.toggle('down', tree.down);
      bar.setAttribute('aria-orientation', tree.down ? 'horizontal' : 'vertical');
      Object.assign(bar, { branch: tree, room });
      Layout.setPosition(bar, { ...room, [at]: room[at] + first, [size]: Layout.BAR });
      put(tree.a, { ...room, [size]: first });
      put(tree.b, { ...room, [at]: room[at] + first + Layout.BAR, [size]: room[size] - first - Layout.BAR });
    };
    put(this.tree, { x: 0, y: 0, w: this.box.clientWidth, h: this.box.clientHeight });
    for (const bar of this.bars.slice(bars)) bar.hidden = true;
    const shape = Layout.shape(this.tree);
    for (const [button, tree] of this.thumbs) button.setAttribute('aria-pressed', Layout.shape(tree) === shape);
  }

  // Adds a bar for changing the sizes. A double tap makes both sides equal.
  bar() {
    const bar = document.createElement('div');
    bar.className = 'bar';
    bar.setAttribute('role', 'separator');
    bar.setAttribute('aria-label', T('サイズを変更'));
    bar.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
    let last = 0;
    bar.onpointerdown = e => {
      bar.setPointerCapture(e.pointerId);
      bar.classList.add('held');
      if (e.timeStamp - last < 350) {
        bar.branch.at = 50;
        this.save();
      }
      last = e.timeStamp;
      bar.from = bar.branch.down ? e.clientY - bar.offsetTop : e.clientX - bar.offsetLeft;
    };
    bar.onlostpointercapture = () => bar.classList.remove('held');
    bar.onpointermove = e => {
      if (!bar.hasPointerCapture(e.pointerId) || Math.abs(e.movementX) + Math.abs(e.movementY) === 0) return;
      const { branch, room, from } = bar;
      const at = branch.down
        ? (e.clientY - from - room.y) / (room.h - Layout.BAR)
        : (e.clientX - from - room.x) / (room.w - Layout.BAR);
      branch.at = Math.max(Layout.MIN, Math.min(Layout.MAX, +(at * 100).toFixed(1)));
      this.save();
    };
    this.box.append(bar);
    return bar;
  }

  /* ---- pane dragging ---- */
  // Starts dragging a pane from a point of the window. to(x, y) updates the frame that marks the drop position, and
  // end(true) drops the pane there. The frame starts around the pane itself to show that the drag has started.
  grab(name, fromX, fromY) {
    const pane = this.panes[name];
    const own = { x: pane.offsetLeft, y: pane.offsetTop, w: pane.offsetWidth, h: pane.offsetHeight };
    let drop = null, far = false;
    const show = room => {
      this.mark.hidden = false;
      Layout.setPosition(this.mark, room);
    };
    show(own);
    pane.classList.add('dragged');
    return {
      to: (x, y) => {
        far ||= Math.hypot(x - fromX, y - fromY) > 12;
        if (!far) return;
        drop = this.target(name, x, y);
        show(drop ?? own);
      },
      end: good => {
        this.mark.hidden = true;
        pane.classList.remove('dragged');
        if (good && drop) this.move(name, drop);
      }
    };
  }

  // Returns the part of a rectangle at one of its sides.
  static partAt(room, side, part) {
    const { x, y, w, h } = room;
    if (side === 'left') return { ...room, w: w * part };
    if (side === 'right') return { ...room, x: x + w * (1 - part), w: w * part };
    if (side === 'up') return { ...room, h: h * part };
    return { ...room, y: y + h * (1 - part), h: h * part };
  }

  // Returns [side, distance] for the side of a rectangle that is nearest to a point inside. The distance is in units of
  // the width and height given.
  static nearestSide(room, x, y, width, height) {
    return [
      ['left', (x - room.x) / width],
      ['right', (room.x + room.w - x) / width],
      ['up', (y - room.y) / height],
      ['down', (room.y + room.h - y) / height]
    ].sort((a, b) => a[1] - b[1])[0];
  }

  // Returns the drop position for a point of the window, or null. Near an edge of the page the pane gets that whole
  // side, in the middle of another pane the two are swapped, and elsewhere the pane goes beside the other one.
  target(name, clientX, clientY) {
    const box = this.box.getBoundingClientRect(), x = clientX - box.left, y = clientY - box.top;
    const isInside = room => x >= room.x && x <= room.x + room.w && y >= room.y && y <= room.y + room.h;
    const all = { x: 0, y: 0, w: box.width, h: box.height };
    if (!isInside(all)) return null;
    const [edge, pixels] = Layout.nearestSide(all, x, y, 1, 1);
    if (pixels < 28) return { of: '', side: edge, ...Layout.partAt(all, edge, 0.4) };
    for (const [other, pane] of Object.entries(this.panes)) {
      if (other === name || pane.hidden) continue;
      const { left, top, width, height } = pane.getBoundingClientRect();
      const room = { x: left - box.left, y: top - box.top, w: width, h: height };
      if (!isInside(room)) continue;
      const [side, far] = Layout.nearestSide(room, x, y, width, height);
      if (far > 0.32) return { of: other, side: 'swap', ...room };
      return { of: other, side, ...Layout.partAt(room, side, 0.5) };
    }
    return null;
  }

  // Moves a pane to a result of target().
  move(name, { of, side }) {
    if (side === 'swap') {
      const swapped = { [name]: of, [of]: name };
      this.save(Layout.replace(this.tree, leaf => swapped[leaf] ?? leaf));
      return;
    }
    const isFirst = side === 'left' || side === 'up', down = side === 'up' || side === 'down';
    const beside = (tree, share) => isFirst
      ? { down, at: share, a: name, b: tree }
      : { down, at: 100 - share, a: tree, b: name };
    const rest = Layout.replace(this.tree, leaf => leaf === name ? null : leaf);
    this.save(of ? Layout.replace(rest, leaf => leaf === of ? beside(leaf, 50) : leaf) : beside(rest, 40));
  }

  /* ---- buttons for the presets ---- */
  // Returns the SVG elements for a tree in a rectangle: a filled screen, a wave for the viewer, faders for the mixer.
  static thumbnail(tree, x, y, w, h) {
    if (!Layout.isLeaf(tree)) {
      const first = (tree.down ? h : w) * tree.at / 100;
      if (tree.down) {
        return Layout.thumbnail(tree.a, x, y, w, first) + Layout.thumbnail(tree.b, x, y + first, w, h - first);
      }
      return Layout.thumbnail(tree.a, x, y, first, h) + Layout.thumbnail(tree.b, x + first, y, w - first, h);
    }
    const box = `x="${x + 1}" y="${y + 1}" width="${w - 2}" height="${h - 2}" rx="1.5"`;
    if (tree === 'screen') return `<rect ${box} fill="currentColor"/>`;
    const cx = x + w / 2, cy = y + h / 2;
    const path = tree === 'viewer'
      ? `M${cx - 6} ${cy}q2-5 4 0t4 0 4 0`
      : `M${cx - 4} ${cy - 3}v6M${cx} ${cy - 3}v6M${cx + 4} ${cy - 3}v6`;
    return `<rect ${box}/><path d="${path}"/>`;
  }

  // Adds a button with a thumbnail of each preset to parent. picked() is called after a preset is applied.
  fill(parent, picked) {
    for (const [label, tree] of Layout.PRESETS) {
      const button = document.createElement('button');
      button.dataset.label = label;
      button.innerHTML =
        `<svg viewBox="0 0 54 38" aria-hidden="true">${Layout.thumbnail(tree, 0, 0, 54, 38)}</svg>`;
      button.onclick = () => {
        this.save(structuredClone(tree));
        picked?.();
      };
      this.thumbs.push([button, tree]);
      parent.append(button);
    }
    this.relabel();
    this.place();
  }

  relabel() {
    for (const [button] of this.thumbs) {
      button.title = T(button.dataset.label);
      button.setAttribute('aria-label', button.title);
    }
    for (const bar of this.bars) bar.setAttribute('aria-label', T('サイズを変更'));
  }
}
