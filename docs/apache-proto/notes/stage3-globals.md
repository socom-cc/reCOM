# Stage 3: class tables and globals

## Class names from the game's own RTTI strings

Applied on 2026-12-22 with `tools/release/rttinames.py --lane apache-proto`: 285 class records and
264 primary vtables got their labels (673) and plates (549); saved and confirmed. The reader was
proved on `socom.elf` (469 record symbols, nothing missed or added). 57 classes do not exist in the
SOCOM 1 release. The comparison with the function names of the vtable slots: 1,254 functions agree;
14 showed that SOCOM 2 names eight classes otherwise (`class-names.tsv`, the user's decision of
2026-12-22; `CSMGetServerList` replaces an invented name and is in `approved-names.tsv`).

## Settings of the program, made by the user in the Ghidra window on 2026-12-22

- Memory Map: `.bss`, 0x559000 to 0x6191ff, read and write, uninitialised (the zero-filled part of
  the first PT_LOAD: base 0x100000, file size 0x459000, memory size 0x519200).
- Set Register Values: `gp` = 0x55f9f0 (what the entry function moves into gp) over 0x100000 to
  0x558fff.

Checked against a baseline taken before: functions, labels, data items and bookmarks unchanged, the
block the only new segment; 75 sampled functions of the 1,857 that use gp show no raw gp variable.

## The data map

`datapair.py --lane apache-proto` pairs 5,567 objects, 1,969 of them named. Of the class records and
vtables it pairs, 392 carry the class the game's own string gives, three are classes SOCOM 2 renamed
and three were wrong (withheld in `settled-data.tsv`).
