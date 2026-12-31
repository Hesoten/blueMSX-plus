// Shows a message when the browser is too old for the page or a script fails to load. Uses only old syntax so that
// it runs in any browser.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
(function () {
  var shown = false;
  function tell(text) {
    if (shown) return;
    shown = true;
    document.documentElement.style.visibility = '';     // lang.js hides the page during translation
    var box = document.createElement('p');
    box.setAttribute('role', 'alert');
    box.style.cssText = 'position:fixed;z-index:99;left:8%;right:8%;top:12%;margin:0;padding:16px;border-radius:8px;'
      + 'background:#33363b;color:#f3f1ec;text-align:center';
    box.appendChild(document.createTextNode(text));
    document.body.appendChild(box);
  }
  // Both languages are written here because en.js may not have loaded.
  var ran = typeof T !== 'undefined';
  var english = ran ? document.documentElement.lang === 'en' : !/^ja/i.test(navigator.language || '');
  // Reading a property fails if the browser blocks cookies and site data.
  var blocked = false;
  function read(name) {
    try { return window[name]; } catch (err) { blocked = true; }
  }
  read('localStorage');
  var database = read('indexedDB');
  var old = english
    ? 'This browser is not supported. Use Safari 16.4 or later (iPadOS / iOS 16.4 or later), '
      + 'or a current version of Chrome, Edge or Firefox.'
    : 'このブラウザには対応していません。Safari 16.4 以降（iPadOS / iOS 16.4 以降）、または最新の Chrome、Edge、Firefox を使用してください。';
  if (blocked) {
    old = english
      ? 'This page cannot be used because cookies and site data are blocked. Allow cookies and site data for this '
        + 'site in the browser settings.'
      : 'Cookie とサイトデータがブロックされているため、使用できません。ブラウザの設定で、このサイトの Cookie とサイトデータを許可してください。';
  }
	var vrDevice = ('xr' in navigator) || /Pico/i.test(navigator.userAgent || '');
var fits = vrDevice ? Boolean(database && window.WebAssembly) : Boolean(window.DecompressionStream && database && window.WebAssembly && window.CSS && CSS.supports('height', '100dvh') && CSS.supports('selector(:has(a))'));
  var lost = english
    ? 'The page could not be loaded. Check the connection and reload. If you use an ad blocker or a similar '
      + 'extension, turn it off for this site.'
    : 'ページを読み込めませんでした。通信状態を確認して、もう一度読み込んでください。'
      + '広告ブロッカーなどの拡張機能を使用している場合は、このサイトを許可してください。';
  if (!fits) tell(old);
  else if (!ran) tell(lost);        // T is defined by lang.js, which is loaded before this file
  // app.js sets pageReady after it has started.
  window.addEventListener('error', function (e) {
    if (window.pageReady) return;
    tell(e.target && e.target.src ? lost : old);
  }, true);
})();

