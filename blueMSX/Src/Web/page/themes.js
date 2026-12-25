// The choice of the theme. theme.js draws it, and the worker loads it.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
import { $, store } from './common.js';
import { send } from './emu.js';
import { theme } from './menus.js';

// The themes of the site. The worker sends the names of all themes when the machine starts.
const BUNDLED = ['Classic', 'Classic Dark', 'DIGIblue SUITE-X2'];
const list = $('themeName'), none = list.options[0];
let chosen = store.get('theme', '');    // kept if the list does not have it
const pageKey = name => 'themePage.' + name;

// Returns the selected theme and the page of it that was shown last.
export function themeWanted() {
  return { name: chosen, page: +store.get(pageKey(chosen), 0) };
}

// The names are stored, so that the imported themes are also listed before the machine starts.
export function listThemes(names) {
  store.set('themes', names.join('\n'));
  list.replaceChildren(none, ...names.map(name => new Option(name, name)));
  list.value = names.includes(chosen) ? chosen : '';
}
listThemes(store.get('themes', BUNDLED.join('\n')).split('\n'));

function chooseTheme(name) {
  list.value = chosen = name;
  store.set('theme', name);
  theme.hint('');
  send({ do: 'theme', ...themeWanted() });
}
list.onchange = () => chooseTheme(list.value);

// Called when the imported themes have been deleted.
export function themesDeleted() {
  listThemes(BUNDLED);
  if (list.value !== chosen) chooseTheme('');
}

export function themePageShown(page) {
  store.set(pageKey(list.value), page);
}

export function nextTheme() {
  const names = [...list.options].map(option => option.value).filter(Boolean);
  chooseTheme(names[(names.indexOf(list.value) + 1) % names.length]);
}

export const themeMenu = () => [...list.options].map(({ text, selected, value }) =>
  ({ label: text, on: selected, act: () => chooseTheme(value) }));
