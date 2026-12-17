# Stage 2: placement and naming, decided with the user

The functions without an owner file are taken run by run in address order (the table of runs is in
the coordinator's report of 2026-12-17; `build/apache-proto/cleanup/owners.py` prints it). For each
run the code is shown as typed code, then the user decides the owner and the names. This note
records the decisions; the rows are in `settled-pairs.tsv`.

## Row 1: 0x2031b0-0x203780, `zar_search.cpp` (2026-12-17)

`zar::CKey` gained a recursive release of its children. The destructor now calls it
(`Release(false)`), and `Release(true)` deletes the whole subtree; SOCOM 1 did neither. One level of
the recursion is inlined into the function itself. Eleven out-of-line copies of library inlines
follow it (allocator deallocate, one-word swaps, `for_each`, clear-and-free, `clear`), called by
nothing else.

Owner: in SOCOM 1 `CKey::InsertKey` and the two `CKey` constructors stand one after another in
`zar_search.cpp`, and `~CKey` is among `zar_main.cpp`'s code. In SOCOM 2 the new code and `~CKey`
stand between `InsertKey` (0x203170) and the constructors (0x203810, 0x203830). The user agreed:
all 14 new functions and `~CKey` belong to `zar_search.cpp`.

Names (the coordinator's, accepted by the user; the image has none): `zar::CKey::Release(bool)`
0x2031b0, `DeleteKey(CKey*)` 0x203710, `ReleaseKey(CKey*)` 0x203750. Whether the last two are
functors or static functions is not known.

```tsv
0x2031b0	new	zar::CKey::Release(bool) (name proposed by the coordinator, accepted by the user 2026-12-17): releases a key's children recursively, deleting them when the flag is set; one level of the recursion inlined (920 bytes; iterator helpers 0x1ff7e0..0x1ff880, the per-type vector helpers); callers 0x1fee40, 0x203710, 0x203750, ~CKey 0x203780	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203710	new	DeleteKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(true), then delete; caller 0x2031b0; the tool's pair with CKey::CKey() is wrong: the constructor is 0x203810	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203750	new	ReleaseKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(false); its address is passed to the for_each 0x203680 inside Release	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x2031b0-0x203780	-	the user's decision 2026-12-17: CKey::Release, its out-of-line helpers and CKey::~CKey stand between CKey::InsertKey and the CKey constructors, which are zar_search.cpp's in SOCOM 1 and adjacent there; ~CKey moved here from zar_main.cpp	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	
```
