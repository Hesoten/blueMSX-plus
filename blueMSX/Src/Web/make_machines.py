#!/usr/bin/env python3
"""Write machines.zip with the built-in machines and the shared ROMs.
make_machines.py <Machines folder> <zip> <machine>...    Run by the Makefile. The same files give the same zip."""
# Copyright (C) 2026 Hesoten
# SPDX-License-Identifier: BSD-3-Clause
import sys, zipfile
from pathlib import Path

folder, target, names = Path(sys.argv[1]), sys.argv[2], sys.argv[3:]
for name in names:
    if not (folder / name / 'config.ini').is_file():
        sys.exit(f'{folder / name}: no config.ini')
files = {f'{name}/{f.name}': f for name in [*names, 'Shared Roms'] for f in (folder / name).iterdir()}
with zipfile.ZipFile(target, 'w') as z:
    for path in sorted(files):
        entry = zipfile.ZipInfo(path)       # dated 1980-01-01
        entry.create_system, entry.external_attr = 3, 0o644 << 16
        z.writestr(entry, files[path].read_bytes(), zipfile.ZIP_DEFLATED, 9)
