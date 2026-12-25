// The display language of the page. The source strings are Japanese, and en.js has the English for each of them.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

const Lang = (() => {
  const KEY = 'bluemsx.language';
  const ATTRIBUTES = ['aria-label', 'data-title', 'label', 'alt', 'title', 'placeholder'];
  const JAPANESE = /[\u3000-\u30ff\u4e00-\u9fff\uff00-\uffef]/;
  const own = /^ja\b/i.test(navigator.languages?.[0] ?? navigator.language) ? 'ja' : 'en';
  let words = {}, parts = [];
  const lang = { wanted: '', now: own, start, choose };
  try {
    const stored = localStorage.getItem(KEY);
    if (stored === 'ja' || stored === 'en') lang.wanted = lang.now = stored;
  } catch { /* storage may be blocked in private mode */ }

  function use() {
    document.documentElement.lang = lang.now;
    // Dates use the browser's own variant of English, such as en-GB.
    lang.locale = lang.now === 'ja' ? 'ja' : navigator.languages?.find(name => /^en\b/i.test(name)) ?? 'en';
  }
  use();
  // Hides the Japanese text of index.html until start() has translated it.
  if (lang.now !== 'ja') document.documentElement.style.visibility = 'hidden';

  // ja: the source string, with {0}, {1} and so on for the values. A "|note" suffix distinguishes strings that are the
  // same in Japanese and different in English.
  lang.text = (ja, ...values) => {
    const plain = ja.replace(/\|\w+$/, '');
    const text = lang.now === 'ja' ? plain : words[ja] ?? plain;
    return typeof text === 'function' ? text(...values) : text.replace(/\{(\d)\}/g, (_, i) => values[i]);
  };

  // Translates the text of index.html. Text that a script has changed since the last call is skipped.
  function apply() {
    for (const part of parts) {
      const { node, name, before, ja, after } = part, isText = node.nodeType === Node.TEXT_NODE;
      if ((isText ? node.data : node.getAttribute(name)) !== part.last) continue;
      part.last = before + lang.text(ja) + after;
      if (isText) node.data = part.last;
      else node.setAttribute(name, part.last);
    }
  }

  // english: the table of en.js.
  function start(english) {
    words = english;
    const add = (node, name, value) => {
      if (!JAPANESE.test(value)) return;
      const [, before, ja, after] = value.match(/^(\s*)(.*?)(\s*)$/s);
      parts.push({ node, name, before, ja, after, last: value });
    };
    const texts = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
    while (texts.nextNode()) add(texts.currentNode, '', texts.currentNode.data);
    for (const name of ATTRIBUTES) {
      for (const element of document.body.querySelectorAll(`[${name}]`)) add(element, name, element.getAttribute(name));
    }
    apply();
    document.documentElement.style.visibility = '';
  }

  // wanted: 'ja', 'en', or '' for the browser's language.
  function choose(wanted) {
    lang.wanted = wanted;
    try {
      localStorage.setItem(KEY, wanted);
    } catch { /* storage may be blocked in private mode */ }
    if (lang.now === (wanted || own)) return;
    lang.now = wanted || own;
    use();
    apply();
    dispatchEvent(new Event('language'));
  }
  return lang;
})();
const T = Lang.text;
