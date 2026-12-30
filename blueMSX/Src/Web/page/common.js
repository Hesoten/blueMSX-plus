// Small helpers for the scripts of the page: elements, stored preferences and messages to the user.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause

export const $ = id => document.getElementById(id);

// Preferences in localStorage, which can be unavailable in private mode.
export const store = {
  get(name, usual) {
    try {
      return localStorage.getItem('bluemsx.' + name) ?? usual;
    } catch {
      return usual;
    }
  },
  set(name, value) {
    try {
      localStorage.setItem('bluemsx.' + name, value);
    } catch { /* the preference lasts until the page closes */ }
  }
};

// Shows a message over the page for a number of milliseconds.
let sayTimer;
export function say(text, time = 5000) {
  $('say').textContent = text;
  $('say').hidden = false;
  clearTimeout(sayTimer);
  sayTimer = setTimeout(() => { $('say').hidden = true; }, time);
}

// Joins the texts that are not empty.
export const lines = (...texts) => texts.filter(Boolean).join('\n');

export const twoDigits = n => String(n).padStart(2, '0');

export const dialogOpen = () => !!document.querySelector('dialog[open]');

// Chrome on tablets may request the desktop site, and the user agent then does not contain "Android".
export const onAndroid = /Android/.test(navigator.userAgent)
  || /^Linux (arm|aarch)/.test(navigator.platform) && navigator.maxTouchPoints > 0;

// Safari on an iPad requests the desktop site by default.
export const onApple = /iP(ad|hone)/.test(navigator.userAgent)
  || navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1;

// Whether the page was opened from the home screen of iOS.
export const inHomeApp = onApple && !!navigator.standalone;
