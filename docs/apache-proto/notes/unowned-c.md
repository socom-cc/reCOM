# Stage 2: unowned list c, the command menu and the HUD tail (2026-12-17)

List `unowned-c` (`build/apache-proto/wave10/unowned-c.md`): 190 SOCOM 2 functions in
0x4ed770..0x4fee50 that the map gives no owner file, all `new`. Checked by `apache-proto-check-g35`
at HEAD 77b43971; the checker did not write the tool. Nothing in the list was settled before.
Of the 190 rows, 188 are confirmed new, one is a missed pair (0x4fee50) and one pairs with a
settled `removed` row (0x4f9210, under "Conflicts"). The list has no deviating or `below-line`
rows, so the line-accuracy table does not apply. 27 rows get an owner.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is
the SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first.
Class and member names marked "invented" have no string or RTTI behind them.

## What the list covers

The list is the tail of the SOCOM 2 game code, up to the zmalloc pools. The paired functions in
the same stretch (st_reboot's `Reboot` 0x4ed6e0, `SetupAmmoCount` 0x4f5740, the radio icons
0x4f6bf0-0x4f71d0, the reco functions 0x4f80e0-0x4f8940, 0x4f8da0, the zmalloc pairs from
0x4feea0) and the new 0x4fd2e0 and 0x4fe590 are settled already.

| block | SOCOM 2 range | rows | initialiser | what |
|---|---|---|---|---|
| command callbacks | 0x4ed770-0x4eec30 | 34 | 0x552840 (guess) | 30 callbacks of the command tables, 4 helpers that step in and out of items |
| command cache | 0x4eec40-0x4eedc0 | 3 | 0x552890 (guess) | find, destroy and add of a named list of commands |
| menu drawing | 0x4eef50-0x4effa0 | 7 | 0x5528e0 | layout and colours of the menu columns and the explanation box |
| menu item | 0x4effc0-0x4f0c00 | 24 | 0x552990 (guess) | the item class; cites `ordersmenu_item.cpp` |
| menu sounds | 0x4f0e30-0x4f0f70 | 4 | CSTable-only (guess) | ".TCM_SLIDE" / ".TCM_SELECT" sound set |
| menu set-up | 0x4f0f90-0x4f33f4 | 3 | CSTable-only (guess) | builds the item tree and the command tables |
| menu input | 0x4f3400-0x4f43e0 | 11 | CSTable-only (guess) | open, close, navigation, voice commands |
| menu global | 0x4f4520-0x4f5560 | 15 | 0x552ad0 | the menu object 0x606ca0 and its caches |
| ammo display | 0x4f5740-0x4f61c0 | 8 | 0x552be0 | ammo and fire-mode panel of the HUD |
| info box | 0x4f6230-0x4f7348 | 8 | 0x552c70 | CMPInfoBox, CWhosTalking, CRadioIcon_* |
| team rating | 0x4f7350-0x4f7ea0 | 12 | none | Elo-style team rating for the multiplayer exit |
| reco | 0x4f7ec0-0x4f8cb0 | 4 | 0x552d60 | reco_ver2 printer and the reco object |
| weapon slots | 0x4f8da0-0x4fd290 | 40 | 0x552dd0 | SelectedSlot, CWeaponSlot, CategorySlot, SlotList |
| CHealthBar | 0x4fd2e0-0x4fdc6c | 6 | 0x552f90 | the health bar used by the HUD, reticule and names |
| CSpectatorInfo | 0x4fdc70-0x4fe500 | 8 | 0x553060 | spectator panel |
| mem_overload | 0x4fe590-0x4fee50 | 3 | 0x553180 | debug free, pool allocator, one zmalloc constructor |

Units were cut by the data each function uses: .bss blocks and the initialiser table at 0x553200
follow code order, the .sdata, .sbss and rodata pools are per unit and concatenated in link order,
and a string or jump table that sits in one pool ties its users to one unit. MetroWerks emits
out-of-line inline copies right after their first user in that unit, and (checked on SOCOM 1) the
element constructor that a unit's initialiser passes to `__construct_array` sits at the end of
the unit.

## Findings

### One missed pair

- **0x4fee50 = SOCOM 1 0x1422c0 `_zmalloc<four>::_zmalloc(unsigned)`.** The same body (element size
  4, a1 stored at +0x10, the fields zeroed, then `init_page<four>` 0x4feea0, itself a settled pair
  whose row already calls 0x4fee50 its constructor) with two more zeroed words (+0x20, +0x24). Its
  caller moved from `__sinit_main.cpp` to the mem_overload initialiser 0x553180, as the
  `_zmalloc<twenty>` constructor 0x4ff260 did. Owner left empty like its sibling pairs.

No other row has a SOCOM 1 counterpart. Every row string was looked up in SOCOM 1: only
"TCM.tif" (SOCOM 1 `OrdersMenu::LoadTextures`), "TEAM", "AMMO", "Enable_*" (see the conflict) and
"unknown" occur there. The callee profile of every row was compared with every unpaired SOCOM 1
function; apart from 0x4f9210 the matches are generic (destructor shapes). The SOCOM 1
`OrdersMenu` functions stay removed: no SOCOM 2 row has the body of one of them (the weak
call-place matches are under "Still unsure").

### The command menu (0x4ed770-0x4f5560)

The old `OrdersMenu` of `orders.cpp` was replaced by a tree menu. None of its units has RTTI or a
vtable; its classes are plain structures.

**The strings asked about.** `tcm` is loaded by `CNodeAction::Open` 0x22d510 and `Tcm` by
`CMission::Read` 0x2237f0 (both paired, outside this list); neither string is in SOCOM 1. The
reader string `mission.rdr, 'tcm::nodeaction_root'` (0x5486a0) is used by the set-up 0x4f1160 alone,
together with "NODEACTION ROOT" and `actions.rdr, 'descriptor'`. "TCM" naming predates SOCOM 2:
SOCOM 1's `OrdersMenu::LoadTextures` loads "TCM.tif" and "TCMArrow.tif" and shows "EXPLANATION OF
THE HIGHLIGHTED TCM ELEMENT IS HERE", and `CMission::Open` uses "TCM_ECHO".

**The units, in link order.**

1. *Callbacks, 0x4ed770-0x4eec30.* 30 callbacks reached only through the table builder 0x4f29a0,
   then 0x4ee9b0 (step back), 0x4eeac0 (step in), 0x4eec20 / 0x4eec30 (clear / set the current
   item). Rodata 0x548510-0x5485e4 (the callbacks' strings, then the jump table 0x5485b0 of
   0x4ee270); .sbss 0x559fd8 (current item, a `TcmItem*` whose label the callbacks set),
   0x559fdc (argument stored by 0x4ee920), 0x559fe4 (seal found by 0x4edf70). Initialiser by
   order 0x552840. 0x4ee9b0 and 0x4eeac0 also write the drawing unit's slots 0x606b50, so either
   they or that array cross the unit line through a global.
2. *Cache, 0x4eec40-0x4eedc0.* Find by name, destructor, add ("No Cache Name" 0x5485e8). The
   destructor is out of line and registered for both caches by 0x552ad0, so it is a real member
   defined here. Initialiser by order 0x552890.
3. *Drawing, 0x4eef50-0x4effa0.* Initialiser 0x5528e0; .bss 0x606b10-0x606ba0 (CSTable 0x606b20,
   floats 0x606b40 = {160, 250, 250, 100}, eight 8-byte slots 0x606b50 built by
   `__construct_array` with the element constructor 0x4effa0, words 0x606b90-0x606b98); .sbss
   0x559fec / 0x559ff0 computed by 0x5528e0; .sdata 0x558dbc-0x558e24; jump table 0x548600.
   0x4effa0 closes the unit. So 0x5528e0 is not the item file's initialiser, and the unit is
   0x4eef50-0x4effa0, not "0x4ee9b0-0x4f4700" as the settled 0x5528e0 row says (the row stays
   right: new, owner empty).
4. *Item file, 0x4effc0-0x4f0c00.* Direct: 0x4f0690 (lines 145, 147) and the destructor 0x4f0a30
   (line 61) cite "ordersmenu_item.cpp" (0x548620). The out-of-line vector copies 0x4f0360,
   0x4f0380 and 0x4f0390 are used by both 0x4f0130 and 0x4f0800, so 0x4f0130-0x4f0a30 is one unit
   and belongs to that file (22 rows given the owner). 0x4effc0 (the only function between the
   drawing unit's last function and 0x4f0130) and the constructor 0x4f0c00 (right after the
   destructor) are members by their use of the item but are not enclosed; left empty.
5. *Sounds, 0x4f0e30-0x4f0f70.* The sound set; its strings ".TCM_SLIDE" / ".TCM_SELECT"
   (0x548638 / 0x548648) follow the item file's file-name string.
6. *Set-up, 0x4f0f90-0x4f33f4.* 0x4f0f90, 0x4f1160 (6196 bytes) and the table builder 0x4f29a0
   (2644 bytes, ends at 0x4f33f4) share one string pool 0x548658-0x548e80 (first "NODEACTION
   ROOT" 0x548690, "TCM.tif" 0x548e70, "action_talk.tif"); .sdata 0x558e28 / 0x558e2c.
7. *Input, 0x4f3400-0x4f43e0.* .sdata 0x558e30-0x558e40 shared by 0x4f3400, 0x4f3600, 0x4f3ac0,
   0x4f3d70, 0x4f4100 and 0x4f43e0; .sbss 0x559ffc-0x55a008; 0x4f43e0's jump table 0x548e90 sits
   between the set-up pool and the menu pool.
8. *Menu global, 0x4f4520-0x4f5560.* Initialiser 0x552ad0; .bss from 0x606c60 (menu 0x606ca0,
   caches 0x608050 "mpCache" and 0x6080b0 "spCache"); pool from 0x548eb0 ("NODEACTION ROOT" a
   second time, "No Cache Available", "TCM.tif" a second time, "TCMarrow.tif", "mpCache",
   "spCache"); .sdata 0x558e44-0x558e70, used in turn by 0x4f4700, 0x4f5380 and 0x4f4b10, so these
   are one unit; .sbss 0x55a00c-0x55a018.

Between the drawing initialiser 0x5528e0 and the menu initialiser 0x552ad0 stand four CSTable-only
initialisers (from 0x552990 to 0x552a80), which fits four units: item, sounds, set-up and input.
The menu unit starts at 0x4f4520 or 0x4f4530 (both use the menu's data and state), not at 0x4f4d10
as option (a) of A11 guessed.

**Typed sketches.** Offsets are from the constructors and the accessors; names are invented
unless a string gives them.

```cpp
struct TcmCommand {                     // 0x70 bytes, built by 0x4eedc0 (name shorter than 0x60)
    char  m_name[0x60];                 // +0x00
    int   m_60;                         // +0x60
    int (*m_test)(...);                 // +0x64 availability test, called by 0x4effc0 with m_arg
    int   m_68;                         // +0x68
    int   m_arg;                        // +0x6c
};

struct TcmCache {                       // 0x60 bytes; globals 0x608050 "mpCache", 0x6080b0 "spCache"
    std::vector<TcmCommand*> m_cmds;    // +0x00 Find 0x4eec40, Add 0x4eedc0, destructor 0x4eed00
    char  m_name[0x54];                 // +0x0c
};

struct TcmItem {                        // 0x740 bytes; ctor 0x4f0c00, dtor 0x4f0a30 (ordersmenu_item.cpp)
    std::vector<TcmItem*> m_children;   // +0x000 (+0x04 count, +0x08 data); AddChild 0x4f0510,
                                        //   RemoveChild 0x4f05c0, DeleteChildren 0x4f0560,
                                        //   FindByLabel 0x4f03d0 (recursive)
    TcmItem*    m_parent;               // +0x00c set by 0x4f0510
    TcmCommand* m_command;              // +0x010 SetCommand 0x4f07d0
    C2D         m_group;                // +0x014 (0x1c; child list +0x18, vtable +0x20); 0x4f0370
    C2DBitmapPoly m_back;               // +0x030 "TCM.tif"
    C2DBitmapPoly m_highlight;          // +0x220 "TCM.tif", colour (0.7, 0, 0.3)
    C2DBitmapPoly m_arrow;              // +0x410 "TCMarrow.tif"
    C2DString   m_label;                // +0x600 SetLabel 0x4f0710 (cut with '-'); scale +0x640 = 0.9
    char*       m_name;                 // +0x694 SetName 0x4f0690 (pooled strdup 0x4fe590, free 0x4fe630)
    C2DString   m_text;                 // +0x698 SetText 0x4f0670; scale +0x6d8 = 0.9
    int         m_index;                // +0x72c = -1
    bool        m_unavailable;          // +0x730 = 1; set by 0x4effc0 (recursive); skipped by 0x4f3b40 / 0x4f3c50
    float       m_timer;                // +0x734 = 0; raised by 0x4f07e0, counted down by 0x4f0800
    bool        m_timerDone;            // +0x738 = 1
    bool        m_hidden;               // +0x739 = 0; last argument of 0x4f4d10; skipped by the navigation
    int         m_73c;                  // +0x73c = 0
};
// out-of-line copies: 0x4f0360 / 0x4f0390 / 0x4f03b0 size, 0x4f0380 / 0x4f03a0 / 0x4f03c0
// operator[], 0x4f0a00 / 0x4f0a20 empty, 0x4f0a10 timer running

struct TcmSounds {                      // 16 bytes at menu +0xda8; ctor 0x4f0f70, reset 0x4f0ef0,
    bool  m_loaded;                     //   Load 0x4f0f10 (".TCM_SLIDE", ".TCM_SELECT"),
    CSnd* m_slide;                      //   Play(kind) 0x4f0e30 (0 slide, 1 and 2 select)
    CSnd* m_select;
    CSnd* m_select2;
};

struct TcmSlot { float m_scale; int m_state; };   // 0x606b50[8], element ctor 0x4effa0 {1.0f, 0}
// drawing globals: float s_box[4] = {160, 250, 250, 100} at 0x606b40, CSTable at 0x606b20

struct TcmMenu {                        // global 0x606ca0, 0x13a0 bytes; ctor 0x4f5380, dtor 0x4f5560
    TcmItem   m_root;                   // +0x000 (base or member; built by 0x4f0c00)
    char      m_state;                  // +0x740 (4 at start; setter 0x4f4520, cases in 0x4f43e0)
    std::vector<unsigned> m_path;       // +0x744 (+0x748 count, +0x74c data); reserve 5 in 0x4f5340,
                                        //   push 0x4eeac0, pop 0x4ee9b0, walk 0x4f4a90 / 0x4f4b10
    TcmCache* m_cache;                  // +0x750 SetCache 0x4f4c90
    char      m_cacheName[0x6c];        // +0x754 "No Cache Available"
    C2DBitmapPoly m_poly[3];            // +0x7c0, +0x9b0, +0xba0
    float     m_d90, m_d94, m_d98, m_d9c, m_da0, m_da4; // 0, 1.0, ?, ?, 1.0, -1.0 (clamped by 0x4f4a40)
    TcmSounds m_sounds;                 // +0xda8
    int       m_db8;
    bool      m_dbc, m_dbd, m_dbe;
    int       m_dc0, m_dc4;
    float     m_dc8;                    // = 0.2 (.sdata 0x558e50)
    C2DBitmapPoly m_poly2[3];           // +0xdd0, +0xfc0, +0x11b0 (2D list +0xdd4, 0x4f5300 / 0x4f50c0)
};
```

What the menu does: 0x4f5340 (from `CMission::Init`) builds the command tables (0x4f29a0 fills the
caches with the callbacks) and reserves the path; `CHUD::Init` calls 0x4f1160, which picks a cache
(0x4f4c90) and builds the item tree (0x4f4ff0 finds a command by name, 0x4f4d10 adds an item under
every item with a given label); `CHUD::Tick` calls 0x4f43e0 (input by state) and 0x4f4700 (update
and draw); `cbrecoResult` calls 0x4f3400 for a recognised voice command; `CHUD::ReInit_Init`,
`ReInit_Uninit` and `~CHUD` call 0x4f5190, 0x4f5300 / 0x4f3730 and 0x4f50c0.

### The rest of the HUD tail

- **Ammo display, 0x4f5740-0x4f61c0** (initialiser 0x552be0; .sdata 0x558e74-0x558e98, .sbss
  0x55a01c-0x55a030; "newweapnbkrnd.tif", "firemode.tif", "%d/%d", "%d MAG%c", "AMMO", "MAGS").
  One object, built by 0x4f61c0 in CHUD's constructor: a C2DBitmapPoly base, C2DBitmap +0x1f0,
  C2D group +0x270, C2DStrings +0x288 and +0x31c, four C2DBitmaps from +0x3b0. The unit opens with
  SOCOM 1's `SetupAmmoCount` (settled pair 0x4f5740); the fire-mode loading of SOCOM 1's removed
  `SetupFiremode` is now 0x4f59f0.
- **Info box, 0x4f6230-0x4f7348** (initialiser 0x552c70; .sdata 0x558e9c-0x558efc, .sbss
  0x55a034-0x55a068). CMPInfoBox's Off, On and Tick (vtable 0x557500; its RTTI 0x548f50 sits just
  before this unit's "newweapnbkrnd.tif" 0x548f90), the CHUD ReInit and Init helpers 0x4f6410,
  0x4f64c0 and 0x4f6620, `CWhosTalking::Tick` 0x4f6810, 0x4f69c0, and the settled radio icons. RTTI
  CWhosTalking, CRadioIcon_Dynamic and CRadioIcon_Static at 0x5490e0-0x5491d4.
- **Weapon slots, 0x4f8da0-0x4fd290** (initialiser 0x552dd0; .bss 0x6081d8-0x6082f0; RTTI
  SelectedSlot 0x549418, CWeaponSlot, CategorySlot 0x5499e0, SlotList 0x549a20; "Enable_*", "ALL
  PRIMARY", "WEAPON EXCHANGE"). Vtables: SelectedSlot 0x5576c0 (+0xc 0x4f8ef0, +0x70 0x4f8de0,
  +0x74 0x4f8db0, +0x78 0x4f8da0), CategorySlot 0x557740 (+0xc 0x4f90a0, +0x70 0x4f8f50, +0x74
  0x4f9130, +0x78 0x4f9120), CWeaponSlot 0x5577c0 (+0x8 0x4fd230, +0xc 0x4f9200, +0x70 0x4f91f0,
  +0x74 0x4f91d0), SlotList 0x557840 (+0xc 0x4fa1a0). SlotList replaces SOCOM 1's
  `CInGameWeaponSel` tick in `CHUD::Tick`; CInGameWeaponSel itself survives (0x4e7360-0x4e82c0).
- **CHealthBar, 0x4fd2e0-0x4fdc6c** (initialiser 0x552f90, .bss 0x6082f0, RTTI 0x549a58, vtable
  0x5578b0): SetTrans 0x4fd2e0 (settled), position 0x4fd350, size 0x4fd360, update from a seal
  0x4fd370, Tick 0x4fd700, destructor, constructor. CHUD, BitmapReticule and CTeamNames each own
  one.
- **CSpectatorInfo, 0x4fdc70-0x4fe500** (initialiser 0x553060; "newweapnbkrnd.tif" a third time at
  0x549aa0, through .sdata 0x558fb8; RTTI 0x549ab8, vtable 0x557920): Tick ("Kill Count :"), Off,
  On, the two ReInit helpers, Init ("SPECTATOR INFO"), destructor, constructor.

### Team rating, 0x4f7350-0x4f7ea0

Twelve functions with no data at all (no strings, no globals, no initialiser), used only by
0x4e53c0 in st_mpexit's code. An object of 0x14 bytes (two team pointers, +8 flag, +9 done, +0xc
mode) holds two team records of 0x24 bytes (player list, +0xc team id, +0x10 rating,
+0x14, +0x18 bool, +0x1c weight sum, +0x20), created by 0x4f7d50 with 1118.0 and 982.0, and player
records of 0x18 bytes added by 0x4f7c10. 0x4f73d0 is an Elo step (expected score
1 / (1 + 10^(d / 400)) through `pow`, ratings floored at 200); 0x4f7920 picks a factor from 0.05
to 0.35 by the mode (11, 9, 7, 5, 3) and shares the change among the players (0x4f7560). File
unknown.

### Reco and mem_overload

- 0x4f7ed0 prints a speech result ("final", "premature", "timeout", "rejected" through the table
  0x549270, "%d%c"); its strings sit inside reco_ver2's pool 0x5491d8-0x549400, and its callers
  are `cbrecoNotify` and `cbrecoResult`. 0x4f8c60 / 0x4f8cb0 are the reco object's destructor and
  constructor (0xdeadbeef marks), used only by `__sinit_reco.cpp` 0x552d60. All three get the reco
  file's owner. 0x4f7ec0 (the float at 0x6081a0 + 0x2c, called by the menu's 0x4f4700) is left
  empty: it reads the reco object but stands between the rating unit and 0x4f7ed0.
- 0x4fe630 (free with file and line; it took `_free`'s call places) and 0x4fe940 (pool allocator
  citing "mem_overload.cpp") get `src/Apps/FTS/mem_overload.cpp`, the path proposed in
  fts-game-root's open question 3; 0x4fe590 (settled, owner empty) sits before them.

## Still unsure

- **Call-place matches with removed `OrdersMenu` functions.** `cbrecoResult` calls 0x4f3400 where
  SOCOM 1 called `OrdersMenu::OnRecoCmd` (settled removed, as is `HandleRecoCmd`); `CHUD::Tick`
  calls 0x4f43e0 / 0x4f4700 where SOCOM 1 reached `OrdersMenu::HandlePad` / `Tick`; `CHUD::Init`
  calls 0x4f1160 where SOCOM 1 called `Load` and `LoadTextures`. The bodies share nothing but
  "TCM.tif" ("TCMArrow.tif" became "TCMarrow.tif", and moved to 0x4f4d10). Kept new; the old
  removed rows stay right.
- **0x4f9bf0 and `CInGameWeaponSel::GetNextItem` / `GetPrevItem`** (settled removed). Both old
  functions recurse and call `GetHUDOwner`, `CanSelectWeapon`, `GetWeaponByIndex` and `GetName`;
  0x4f9bf0 takes a direction, recurses, and calls `GetHUDOwner`, 0x4f9210 (see the conflict) and
  `GetWeaponByIndex`. It may be the two merged, but the bodies differ. Kept new with `guess`.
- **0x4f0c00 and 0x4effc0** are item functions by use, but no string or enclosure proves their
  file.
- **0x4f8da0's settled exact pair with `C2DString::SetFadeTimeMaxMin`** looks like a byte
  coincidence: in SOCOM 2 it is reached only from SelectedSlot's vtable (+0x78, the twin of
  CategorySlot's 0x4f9120) inside the weapon-slot unit. Not re-settled here; see the hints.

## Conflicts

- **0x4f9210 = SOCOM 1 0x3fecf0 `CInGameWeaponSel::CanSelectWeapon`**, settled `removed` by
  `apache-proto-check-g17` (reasoned from its only caller `HudTick`, which is gone). The bodies
  match: the same if-chain from weapon id to `CValve::GetByName("Enable_...")` and a value test;
  39 of SOCOM 1's 41 valve names are kept in the same order (`Enable_remington870` became
  `Enable_870`, `Enable_jackhammer` became `Enable_jack`) and SOCOM 2 adds about 24. SOCOM 2's
  version (2528 bytes, SOCOM 1 1224) takes the weapon, a slot class and a mode, tests
  `IsPrimary` / `IsSecondary`, and masks the value with 1 or 8 (0x239ee0). Callee profile against
  all unpaired SOCOM 1 functions: 0.56 with 41 common callees, the next one 0.03. Callers 0x4f9bf0
  and 0x4f9d30, inside the weapon-slot unit. Proposed row, left out of the block below: release
  0x4f9210, prototype 0x3fecf0, basis "CanSelectWeapon, moved from CInGameWeaponSel into the
  weapon-slot unit (same Enable_* chain)", owner empty, no flag; the `removed 0x3fecf0` row would
  go.

## Open questions

Each with its range and a best guess. `tcm_*` names below are invented from the strings; the one
direct file name of the menu is `ordersmenu_item.cpp`. Fireteam Bravo 1 names (`hud/hmod_tcm_menu.cpp`)
come from a later game and are weaker than both.

1. **Item file directory and extent**, 0x4effc0-0x4f0c00 (initialiser 0x552990 by guess): given
   `src/Apps/FTS/game/ordersmenu_item.cpp` after A11 option (a) and fts-game-root's question 1
   (SOCOM 1's menu lived in `game/orders.cpp`). Best guess: 0x4effc0 and 0x4f0c00 belong too.
2. **Menu sounds**, 0x4f0e30-0x4f0f70: own small file (one of the four CSTable-only units) or the
   item file (its strings follow the item file's name). Best guess: its own file, name unknown.
3. **Command callbacks**, 0x4ed770-0x4eec30 (initialiser 0x552840 by guess): best guess an own file
   of command actions (`tcm_actions.cpp`, invented), not the menu file.
4. **Command cache**, 0x4eec40-0x4eedc0 (initialiser 0x552890 by guess): best guess an own small
   file (`tcm_cache.cpp`, invented).
5. **Menu drawing**, 0x4eef50-0x4effa0 (initialiser 0x5528e0): best guess an own file
   (`tcm_draw.cpp`, invented).
6. **Menu set-up**, 0x4f0f90-0x4f33f4: own file, best guess (`tcm_setup.cpp`, invented).
7. **Menu input**, 0x4f3400-0x4f43e0: own file or the head of the menu file; best guess own file.
8. **Menu file**, 0x4f4520-0x4f5560 (initialiser 0x552ad0, global 0x606ca0): best guess
   `src/Apps/FTS/game/ordersmenu.cpp` (the parent the item file's name implies); otherwise
   `tcm_menu.cpp`; FTB1's `hud/hmod_tcm_menu.cpp` is weaker.
9. **Ammo display**, 0x4f5740-0x4f61c0 (initialiser 0x552be0): its own initialiser rules out
   `hud_main.cpp`; best guess a new HUD file named after its class (no RTTI; `hud_ammo.cpp`,
   invented).
10. **Info box**, 0x4f6230-0x4f7348 (initialiser 0x552c70): one file for CMPInfoBox, CWhosTalking
    and the radio icons; best guess `src/Apps/FTS/hud/hud_mpinfobox.cpp` (first class in the unit)
    over `hud_whostalking.cpp` or `hud_actionbitmap.cpp`.
11. **Team rating**, 0x4f7350-0x4f7ea0: no data, no initialiser; best guess an own file in
    `Apps/FTS/state` or `game` (name unknown); st_mpexit is its only user.
12. **0x4f7ec0**: best guess the reco file (it reads the reco object 0x6081a0).
13. **Weapon slots**, 0x4f8da0-0x4fd290 (initialiser 0x552dd0): best guess
    `src/Apps/FTS/hud/hud_weaponslot.cpp` (named after the base class CWeaponSlot); the conflict
    shows that code of `hud_ingame_weaponsel.cpp` moved here.
14. **CHealthBar**, 0x4fd2e0-0x4fdc6c: best guess `src/Apps/FTS/hud/hud_healthbar.cpp`.
15. **CSpectatorInfo**, 0x4fdc70-0x4fe500: best guess `src/Apps/FTS/hud/hud_spectatorinfo.cpp`.
16. **mem_overload and reco paths**: `src/Apps/FTS/mem_overload.cpp` (fts-game-root question 3; the
    settled 0x4fe590 and the zmalloc pairs 0x4fee50-0x4ff2b0 could take it too) and `reco.cpp`
    versus `reco_ver2.cpp` (fts-game-root question 2).

## Hints for other checkers

- **0x4f8da0** (settled exact with `C2DString::SetFadeTimeMaxMin`): a SelectedSlot virtual in
  SOCOM 2; check SOCOM 1's callers of `SetFadeTimeMaxMin` for what SOCOM 2 calls at their places.
- **`CInGameWeaponSel`** (0x4e7360-0x4e82c0 and the removed rows 0x3fec40-0x402800): see the
  0x4f9210 conflict; `IsSelected`, `GetNextItem` and `GetPrevItem` may have successors in the
  weapon-slot unit too.
- **The settled 0x5528e0 row** says "file whose code is 0x4ee9b0-0x4f4700"; its unit is the
  drawing code 0x4eef50-0x4effa0. 0x552840 and 0x552890 fit the callback and cache units.
- **hud-b open question 1** (one file for 0x4f50c0..0x4f7348?): no, three units, the end of the
  menu file (to 0x4f5560), the ammo display (0x552be0) and the info box (0x552c70).
- **CHealthBar** 0x4fd370 / 0x4fd350 are new calls in `BitmapReticule::UpdateColor`,
  `CTeamNames::Tick` and the reticule and names `Init`: expect them when comparing those pairs.
- **st_reboot**: `Reboot` 0x4ed6e0 shares st_reboot's strings (placement sheet G4), so st_reboot's
  code ends right before the command callbacks.

## Settled rows

```
release	prototype	basis	checker	date	owner	flags
0x4ed770	new	command callback (only user: the table builder 0x4f29a0): plays the music mood "MUS_ALG_MOOD_6" (CSnd::GetSoundByName, CSndJukebox::Play)	apache-proto-check-g35	2026-12-17		
0x4ed7b0	new	command callback (only user: the table builder 0x4f29a0): a unit response through 0x31fc20 for the player's unit (GetUnitByTeam)	apache-proto-check-g35	2026-12-17		
0x4ed7e0	new	command callback (only user: the table builder 0x4f29a0): CSealUnit::PlayUnitResponse for the player's unit	apache-proto-check-g35	2026-12-17		
0x4ed820	new	command callback (only user: the table builder 0x4f29a0): calls virtual +0xc of the object 0x34b3f0 returns	apache-proto-check-g35	2026-12-17		
0x4ed870	new	command callback (only user: the table builder 0x4f29a0): "COMPLIMENT" message (C2DMessage_Q::Add_Message) and a unit response	apache-proto-check-g35	2026-12-17		
0x4ed8d0	new	command callback (only user: the table builder 0x4f29a0): the reticule node action (GetReticuleAction, CanPerformAction, 0x22ce60)	apache-proto-check-g35	2026-12-17		
0x4ed9c0	new	command callback (only user: the table builder 0x4f29a0): CanPerformAction, then CNodeAction::ExecuteAction	apache-proto-check-g35	2026-12-17		
0x4eda50	new	command callback (only user: the table builder 0x4f29a0): spectator vote over the seal list 0x583764 (persona accessors 0x23a770 / 0x23a7c0, sender 0x2319a0)	apache-proto-check-g35	2026-12-17		
0x4edb60	new	command callback (only user: the table builder 0x4f29a0): labels "VOTE ALL RETAIN" / "VOTE ALL REMOVE" from the seal list	apache-proto-check-g35	2026-12-17		
0x4edc70	new	command callback (only user: the table builder 0x4f29a0): sends a vote (SendVoteMessage)	apache-proto-check-g35	2026-12-17		
0x4edcf0	new	command callback (only user: the table builder 0x4f29a0): labels "VOTE RETAIN" / "VOTE REMOVE"	apache-proto-check-g35	2026-12-17		
0x4edd60	new	command callback (only user: the table builder 0x4f29a0): toggles a client's mute byte (0x393300 / 0x393330)	apache-proto-check-g35	2026-12-17		
0x4eddc0	new	command callback (only user: the table builder 0x4f29a0): labels "MUTE ON" / "MUTE OFF"	apache-proto-check-g35	2026-12-17		
0x4ede40	new	command callback (only user: the table builder 0x4f29a0): picks a seal from the list 0x583764 by team (0x239e00)	apache-proto-check-g35	2026-12-17		
0x4edf70	new	command callback (only user: the table builder 0x4f29a0): finds the n-th teammate in the seal list and puts its name on the current item (0x559fd8)	apache-proto-check-g35	2026-12-17		
0x4ee0a0	new	command callback (only user: the table builder 0x4f29a0): valve test 0x239dd0 and the byte 0x5d8cf1	apache-proto-check-g35	2026-12-17		
0x4ee110	new	command callback (only user: the table builder 0x4f29a0): returns 0	apache-proto-check-g35	2026-12-17		
0x4ee120	new	command callback (only user: the table builder 0x4f29a0): labels "RADIO OFF" from the channel state 0x3932f0	apache-proto-check-g35	2026-12-17		
0x4ee170	new	command callback (only user: the table builder 0x4f29a0): 0x239a70 and the byte 0x5d8cf1	apache-proto-check-g35	2026-12-17		
0x4ee1b0	new	command callback (only user: the table builder 0x4f29a0): sends a random taunt (rand, SendMessageMessage, 0x31d1a0) and starts the item timer 0x4f07e0	apache-proto-check-g35	2026-12-17		
0x4ee270	new	command callback (only user: the table builder 0x4f29a0): labels the custom messages (0x23a900, GetSOUPString, "<NONE>") through 0x4f0710	apache-proto-check-g35	2026-12-17		
0x4ee3f0	new	command callback (only user: the table builder 0x4f29a0): sends a team message (0x239ff0 / 0x239ee0, SendMessageMessage, 0x31d1a0) and starts the item timer	apache-proto-check-g35	2026-12-17		
0x4ee4f0	new	command callback (only user: the table builder 0x4f29a0): calls virtual +0x24 of the body's +0xc0 object when a bit of +0xdd is set	apache-proto-check-g35	2026-12-17		
0x4ee540	new	command callback (only user: the table builder 0x4f29a0): event radius 0x1b0810 and the FindSealInRange wrapper 0x2a8cd0	apache-proto-check-g35	2026-12-17		
0x4ee5a0	new	command callback (only user: the table builder 0x4f29a0): CSealUnit::ConfirmCommand for the player's unit	apache-proto-check-g35	2026-12-17		
0x4ee650	new	command callback (only user: the table builder 0x4f29a0): a unit test through GetUnitByTeam	apache-proto-check-g35	2026-12-17		
0x4ee6f0	new	command callback (only user: the table builder 0x4f29a0): 0x2c9b80, then CSealUnit::ConfirmCommand	apache-proto-check-g35	2026-12-17		
0x4ee7b0	new	command callback (only user: the table builder 0x4f29a0): labels a node action (CNodeAction::GetUIString) through 0x4f0710 / 0x4f0670	apache-proto-check-g35	2026-12-17		
0x4ee920	new	command callback (only user: the table builder 0x4f29a0): stores its argument in the small-data word 0x559fdc, returns 1	apache-proto-check-g35	2026-12-17		
0x4ee930	new	command callback (only user: the table builder 0x4f29a0): a unit test (GetUnitByTeam) with 0x559fdc	apache-proto-check-g35	2026-12-17		
0x4ee9b0	new	command menu: steps back one level (children off through 0x4f0130, greys the item's polys, pops the path, resets its slot in 0x606b50); caller 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4eeac0	new	command menu: steps into an item (pushes its index on the path 0x6073e4, sets its slot in 0x606b50, children on, sound 0x4f0e30); callers 0x4f3400, 0x4f3d70, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4eec20	new	command menu: clears the current-item word 0x559fd8 that the callbacks read; callers 0x4effc0, 0x4f3400, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4eec30	new	command menu: sets the current-item word 0x559fd8; callers 0x4effc0, 0x4f3400, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4eec40	new	command cache: finds a command record by name (strcasecmp); caller 0x4f4ff0	apache-proto-check-g35	2026-12-17		
0x4eed00	new	command cache destructor (deletes the records and the vector); registered for the caches 0x608050 "mpCache" and 0x6080b0 "spCache" by 0x552ad0	apache-proto-check-g35	2026-12-17		
0x4eedc0	new	command cache: adds a 0x70-byte command record (name, callbacks, argument; "No Cache Name"); caller 0x4f29a0	apache-proto-check-g35	2026-12-17		
0x4eef50	new	command menu drawing: lays out one column of items (SetPos, SetColor, SetFont; slots 0x606b50, words 0x606b90-0x606b98); callers 0x4ef6f0, 0x4ef7d0, 0x4efcb0	apache-proto-check-g35	2026-12-17		
0x4ef6f0	new	command menu drawing: a column through 0x4eef50 (0x4f4a90 for the item at a depth); caller 0x4efcb0	apache-proto-check-g35	2026-12-17		
0x4ef7d0	new	command menu drawing: a column with the scales 0x559fec / 0x559ff0 that 0x5528e0 computes; caller 0x4efcb0	apache-proto-check-g35	2026-12-17		
0x4ef970	new	command menu drawing: the explanation box from the floats 0x606b40-0x606b4c (160, 250, 250, 100); callers 0x4efb60, 0x4efcb0	apache-proto-check-g35	2026-12-17		
0x4efb60	new	command menu drawing: fades the box (GetTrans, 0x358810), then 0x4ef970; caller 0x4efcb0	apache-proto-check-g35	2026-12-17		
0x4efcb0	new	command menu drawing: redraws by menu state (jump table 0x548600); callers 0x4f3840, 0x4f3950, 0x4f4100, 0x4f4700	apache-proto-check-g35	2026-12-17		
0x4effa0	new	element constructor ({1.0f, 0}) of the eight slots 0x606b50 that 0x5528e0 builds with __construct_array; last function of that initialiser's unit (guess, as in SOCOM 1)	apache-proto-check-g35	2026-12-17		guess
0x4effc0	new	menu item: recursive availability test (sets 0x559fd8, calls the command record's +0x64 with +0x6c, clears it; result in +0x730); caller 0x4f3840	apache-proto-check-g35	2026-12-17		
0x4f0130	new	menu item: switches a three-level item tree off (C2D Off on each group); it shares the vector copies 0x4f0360-0x4f0390 with 0x4f0800, so it is in the unit of 0x4f0690 / 0x4f0a30; callers 0x4ee9b0, 0x4efcb0	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0360	new	vector<item*>::size, out-of-line copy used by 0x4f0130 and 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0370	new	returns item + 0x14 (the item's C2D group); used by 0x4f0130	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0380	new	vector<item*>::operator[], out-of-line copy used by 0x4f0130 and 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0390	new	vector<item*>::size, out-of-line copy used by 0x4f0130 and 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f03a0	new	vector<item*>::operator[], out-of-line copy used by 0x4f0130	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f03b0	new	vector<item*>::size, out-of-line copy used by 0x4f0130	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f03c0	new	vector<item*>::operator[], out-of-line copy used by 0x4f0130	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f03d0	new	menu item: collects the children with a given label (strcasecmp), optionally recursive; callers 0x4f1160, 0x4f4530, 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0510	new	menu item: adds a child (push, child +0xc = parent); caller 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0560	new	menu item: deletes all children through 0x4f0a30; caller 0x4f50c0	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f05c0	new	menu item: removes a child; caller 0x4f0a30	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0670	new	menu item: sets the text of the string at +0x698 (vtable +0x70); callers 0x4ee7b0, 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0690	new	menu item: sets the name at +0x694 (pooled strdup and free citing "ordersmenu_item.cpp", lines 145 and 147); caller 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0710	new	menu item: sets the label string at +0x600, cut to a length with a "-"; callers 0x4ee270, 0x4ee7b0, 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f07d0	new	menu item: stores the command record at +0x10; caller 0x4f4d10	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f07e0	new	menu item: raises the timer +0x734 and clears +0x738; callers 0x4ee1b0, 0x4ee3f0	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0800	new	menu item: recursive timer count-down (+0x734, +0x738); caller 0x4f4700	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0a00	new	menu item: "no children" test (same body as 0x4f0a20); caller 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0a10	new	menu item: timer-running test (+0x738 == 0); caller 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0a20	new	menu item: "no children" test; caller 0x4f0800	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0a30	new	menu item destructor citing "ordersmenu_item.cpp" (line 61): leaves its parent, deletes its children, frees the name, destroys its strings and polys; callers 0x4f0560, 0x4f5560	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/ordersmenu_item.cpp	
0x4f0c00	new	menu item constructor (0x740 bytes: C2D group, three C2DBitmapPoly, two C2DString); callers 0x4f4d10, 0x4f5380	apache-proto-check-g35	2026-12-17		
0x4f0e30	new	menu sound set: plays the slide (0) or select (1, 2) sound; callers 0x4eeac0, 0x4f3400, 0x4f3950, 0x4f3ac0, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4f0ef0	new	menu sound set: reset; caller 0x4f50c0	apache-proto-check-g35	2026-12-17		
0x4f0f10	new	menu sound set: loads ".TCM_SLIDE" and ".TCM_SELECT" (CSnd::GetSoundByName); caller 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f0f70	new	menu sound set constructor (16 bytes at menu +0xda8); caller 0x4f5380	apache-proto-check-g35	2026-12-17		
0x4f0f90	new	command menu set-up: adds the unit-command items (GetCommandName, 0x2c9940, 0x2ca2b0-0x2ca4a0, 0x4f4ff0); caller 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f1160	new	command menu set-up (caller CHUD::Init): builds the item tree from the command names ("NODEACTION ROOT", mission.rdr 'tcm::nodeaction_root', "TCM.tif", "action_talk.tif"), sounds 0x4f0f10	apache-proto-check-g35	2026-12-17		
0x4f29a0	new	builds the command tables in the caches 0x608050 / 0x6080b0 (0x4eedc0 with the callbacks 0x4ed770-0x4ee930); caller 0x4f5340 from CMission::Init; shares its string pool with 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f3400	new	command menu: acts on a recognised voice command (finds the item by name, steps in, sound); caller cbrecoResult, at the call place of SOCOM 1's removed OrdersMenu::OnRecoCmd	apache-proto-check-g35	2026-12-17		
0x4f3600	new	command menu: pad shortcuts (GetButtonState, 0x393490); caller 0x4f4700	apache-proto-check-g35	2026-12-17		
0x4f3730	new	command menu: closes (SetMenuState, CacheReticuleSeal, state through 0x4f4520); callers CHUD::ReInit_Uninit, CZPauseTest::OpenPauseMenu and the menu code	apache-proto-check-g35	2026-12-17		
0x4f3840	new	command menu: opens (CacheReticuleSeal, SetMenuState, StopRumbler, availability 0x4effc0, 0x4f3950); caller 0x4f3d70	apache-proto-check-g35	2026-12-17		
0x4f3950	new	command menu: back to the root (path reset), sound, redraw 0x4efcb0; caller 0x4f3840	apache-proto-check-g35	2026-12-17		
0x4f3ac0	new	command menu: moves the highlight (0x4f4a90, 0x4f3c50, sound); caller 0x4eeac0	apache-proto-check-g35	2026-12-17		
0x4f3b40	new	command menu: previous selectable sibling (skips items with +0x730 set or +0x739); caller 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4f3c50	new	command menu: next selectable sibling; callers 0x4f3ac0, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4f3d70	new	command menu: input while closed (open button, voice names, 0x4f3840); caller 0x4f43e0	apache-proto-check-g35	2026-12-17		
0x4f4100	new	command menu: input while open (up, down, select, back through 0x4ee9b0 / 0x4eeac0, sounds); caller 0x4f43e0	apache-proto-check-g35	2026-12-17		
0x4f43e0	new	command menu: per-frame input by state (jump table 0x548e90); caller CHUD::Tick	apache-proto-check-g35	2026-12-17		
0x4f4520	new	command menu: sets the state byte at menu +0x740; callers 0x4efcb0, 0x4f3730, 0x4f3840, 0x4f3d70, 0x4f43e0	apache-proto-check-g35	2026-12-17		
0x4f4530	new	command menu: builds the node-action items under "NODEACTION ROOT" (0x22d2a0, 0x4f03d0); caller 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f4700	new	command menu: per-frame update and draw (timers 0x4f0800, positions, the reco value 0x4f7ec0); caller CHUD::Tick	apache-proto-check-g35	2026-12-17		
0x4f4a40	new	command menu: clamps the float at +0xda4; six menu callers	apache-proto-check-g35	2026-12-17		
0x4f4a90	new	command menu: the item at a depth of the path (+0x748 count, +0x74c data); six menu callers	apache-proto-check-g35	2026-12-17		
0x4f4b10	new	command menu: the item at the end of the path (pushes 0 when it is empty); callers 0x4efcb0, 0x4f3d70, 0x4f4100	apache-proto-check-g35	2026-12-17		
0x4f4c90	new	command menu: sets the current cache (+0x750) and its name (+0x754, "No Cache Available"); caller 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f4d10	new	command menu: adds an item under every item with a given label (new 0x740, 0x4f0c00, 0x4f0710, 0x4f0690, 0x4f0670, 0x4f07d0; "TCM.tif", "TCMarrow.tif"); caller 0x4f4ff0	apache-proto-check-g35	2026-12-17		
0x4f4ff0	new	command menu: adds the item of a named command from the current cache (0x4eec40, 0x4f4d10); callers 0x4f0f90, 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f50c0	new	command menu: clears itself (children, cache name, sound set, 2D lists); caller ~CHUD	apache-proto-check-g35	2026-12-17		
0x4f5190	new	command menu: puts its 2D objects back (SetColor, 0x358bb0, list inserts); callers CHUD::ReInit_Init, 0x4f1160	apache-proto-check-g35	2026-12-17		
0x4f5300	new	command menu: removes its 2D list (+0xdd0); caller CHUD::ReInit_Uninit	apache-proto-check-g35	2026-12-17		
0x4f5340	new	command menu: builds the command tables (0x4f29a0) and reserves the path (5) and the root's children (32); caller CMission::Init	apache-proto-check-g35	2026-12-17		
0x4f5380	new	constructor of the command-menu global 0x606ca0 (root item 0x4f0c00, six C2DBitmapPoly, sound set 0x4f0f70, "No Cache Available"); caller 0x552ad0	apache-proto-check-g35	2026-12-17		
0x4f5560	new	destructor of the command-menu global 0x606ca0, registered by 0x552ad0	apache-proto-check-g35	2026-12-17		
0x4f59f0	new	ammo display: loads the fire-mode graphic (C2DBitmap::Load); callers SetupAmmoCount 0x4f5740, 0x4f5d00	apache-proto-check-g35	2026-12-17		
0x4f5bb0	new	ammo display: sets the fade of its parts (SetTrans slot); caller CHUD::Tick	apache-proto-check-g35	2026-12-17		
0x4f5c90	new	ammo display: Off; callers CHUD::SwitchToFullScreenMap, ZoomIn, ZoomOut, Off	apache-proto-check-g35	2026-12-17		
0x4f5d00	new	ammo display: On (with 0x4f59f0); callers CHUD::SwitchToCompassMap, ZoomOut, On, 0x4bcfb0	apache-proto-check-g35	2026-12-17		
0x4f5dc0	new	ammo display: clears its two strings (slot +0x8c) and resets the words 0x55a02c (0) and 0x558e98 (-1); callers CHUD::ReInit_Init, ReInit_Uninit	apache-proto-check-g35	2026-12-17		
0x4f5e10	new	ammo display: Init ("AMMO", "MAGS"; "newweapnbkrnd.tif", "firemode.tif" through the table 0x558e90); caller CHUD::Init	apache-proto-check-g35	2026-12-17		
0x4f60d0	new	ammo display destructor; caller ~CHUD	apache-proto-check-g35	2026-12-17		
0x4f61c0	new	ammo display constructor (C2DBitmapPoly base, C2DBitmap, C2D, two C2DString, four C2DBitmap); caller CHUD's constructor	apache-proto-check-g35	2026-12-17		
0x4f6230	new	CMPInfoBox::Off (vtable 0x557500 +0x18): C2D Off, then its parts	apache-proto-check-g35	2026-12-17		
0x4f62a0	new	CMPInfoBox::On (vtable 0x557500 +0x1c)	apache-proto-check-g35	2026-12-17		
0x4f6310	new	CMPInfoBox::Tick (vtable 0x557500 +0x38): health bar 0x4fd370 and texts (GetHUDOwner, UpdatePos)	apache-proto-check-g35	2026-12-17		
0x4f6410	new	CHUD::ReInit_Uninit helper: switches off and clears the info-box and talk strings (+0x2f0, +0x560, +0x5f4, +0x690)	apache-proto-check-g35	2026-12-17		
0x4f64c0	new	CHUD::ReInit_Init helper: places the info box (SetUV, SetColor, SetPos, health bar 0x4fd350 / 0x4fd360), then 0x4f69c0	apache-proto-check-g35	2026-12-17		
0x4f6620	new	CHUD::Init helper: loads the info box ("newweapnbkrnd.tif", health bar 0x4fd350 / 0x4fd360, Add2D) and the radio icons (0x4f6bf0)	apache-proto-check-g35	2026-12-17		
0x4f6810	new	CWhosTalking::Tick (vtable 0x557570 +0x38): the talker's name (0x393540, GetPersonaName, sprintf)	apache-proto-check-g35	2026-12-17		
0x4f69c0	new	places the radio icon parts (SetColor, SetPos, 0x3632c0); caller 0x4f64c0	apache-proto-check-g35	2026-12-17		
0x4f7350	new	team rating: finds a player in a team list and returns its value (+0x14); caller 0x4f7880	apache-proto-check-g35	2026-12-17		
0x4f73d0	new	team rating: Elo step, expected score 1 / (1 + 10^(diff / 400)) through pow, new ratings floored at 200; caller 0x4f7920	apache-proto-check-g35	2026-12-17		
0x4f7560	new	team rating: shares a team's change among its players by weight; caller 0x4f7920	apache-proto-check-g35	2026-12-17		
0x4f7650	new	team rating: a team's average rating; caller 0x4f7920	apache-proto-check-g35	2026-12-17		
0x4f7700	new	team rating: sums the players' weights into +0x1c; caller 0x4f7920	apache-proto-check-g35	2026-12-17		
0x4f7770	new	team rating: frees a team's player list; caller 0x4f7e20	apache-proto-check-g35	2026-12-17		
0x4f7880	new	team rating: looks a player up in both teams; caller 0x4e53c0 (st_mpexit code)	apache-proto-check-g35	2026-12-17		
0x4f7920	new	team rating: computes both teams' new ratings (a factor from 0.05 to 0.35 by the mode 11, 9, 7, 5 or 3); caller 0x4e53c0	apache-proto-check-g35	2026-12-17		
0x4f7c10	new	team rating: adds a player record (seal, team, weight, score) to its team; caller 0x4e53c0	apache-proto-check-g35	2026-12-17		
0x4f7d50	new	team rating: creates the two 0x24-byte team records; caller 0x4e53c0	apache-proto-check-g35	2026-12-17		
0x4f7e20	new	team rating: destructor (frees both teams); caller 0x4e53c0	apache-proto-check-g35	2026-12-17		
0x4f7ea0	new	team rating: constructor of the 0x14-byte object; caller 0x4e53c0	apache-proto-check-g35	2026-12-17		
0x4f7ec0	new	reco object getter: the float at 0x6081a0 + 0x2c; caller 0x4f4700	apache-proto-check-g35	2026-12-17		
0x4f7ed0	new	reco result printer (gsapi_GetResultString; "final", "premature", "timeout", "rejected", "%d%c"); its strings sit in reco_ver2.cpp's pool, between the language table and "reco_ver2.cpp"; callers cbrecoNotify, cbrecoResult	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/reco.cpp	
0x4f8c60	new	reco object destructor, registered for 0x6081a0 by __sinit_reco.cpp 0x552d60	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/reco.cpp	
0x4f8cb0	new	reco object constructor (0xdeadbeef marks); caller __sinit_reco.cpp 0x552d60	apache-proto-check-g35	2026-12-17	src/Apps/FTS/game/reco.cpp	
0x4f8db0	new	SelectedSlot vtable 0x5576c0 +0x74: sets the text size (0x3632c0) from two scaled floats	apache-proto-check-g35	2026-12-17		
0x4f8de0	new	SelectedSlot +0x70: the weapon's name into the buffer 0x6082a0 (0x38e9b0, strncpy, CHUD::HudText_to_upper)	apache-proto-check-g35	2026-12-17		
0x4f8ef0	new	SelectedSlot +0xc: IsOn test	apache-proto-check-g35	2026-12-17		
0x4f8f50	new	CategorySlot vtable 0x557740 +0x70: icon (C2DBitmap::Load) and the category name into 0x608250	apache-proto-check-g35	2026-12-17		
0x4f90a0	new	CategorySlot +0xc: IsOn tests	apache-proto-check-g35	2026-12-17		
0x4f9120	new	CategorySlot +0x78: stores three floats at +0xe8..+0xf0 (the twin of SelectedSlot +0x78, 0x4f8da0)	apache-proto-check-g35	2026-12-17		
0x4f9130	new	CategorySlot +0x74: SetPos and text size	apache-proto-check-g35	2026-12-17		
0x4f91d0	new	CWeaponSlot vtable 0x5577c0 +0x74: empty	apache-proto-check-g35	2026-12-17		
0x4f91e0	new	CWeaponSlot: returns +0x18; caller 0x4fb8e0	apache-proto-check-g35	2026-12-17		
0x4f91f0	new	CWeaponSlot +0x70: stores +0x18	apache-proto-check-g35	2026-12-17		
0x4f9200	new	CWeaponSlot +0xc: empty	apache-proto-check-g35	2026-12-17		
0x4f9bf0	new	weapon slots: next or previous selectable weapon (direction argument, recursive, through 0x4f9210), doing the work of SOCOM 1's GetNextItem and GetPrevItem (guess); callers 0x4fa210, 0x4fa3b0, 0x4fa7b0	apache-proto-check-g35	2026-12-17		guess
0x4f9d30	new	weapon slots: picks a weapon of a category (0x4fa080, GetWeapon, 0x4f9210); caller 0x4fa3b0	apache-proto-check-g35	2026-12-17		
0x4fa080	new	weapon slots: helper of 0x4f9d30 (no calls)	apache-proto-check-g35	2026-12-17		
0x4fa1a0	new	SlotList vtable 0x557840 +0xc: IsOn test	apache-proto-check-g35	2026-12-17		
0x4fa210	new	weapon slots: adds the slots to the HUD (Add2D) and selects the first weapon (0x4f9bf0); caller 0x4fcfc0	apache-proto-check-g35	2026-12-17		
0x4fa3b0	new	weapon slots: pad input (GetButtonState; 0x4f9bf0, 0x4f9d30, 0x4fa7b0); caller 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fa560	new	weapon slots: colours from the six floats 0x608230-0x608248; caller 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fa6e0	new	weapon slots: the weapon of a kind (IsPrimary / IsSecondary, GetWeapon); callers 0x4fb260, 0x4fb8e0, 0x4fcd00	apache-proto-check-g35	2026-12-17		
0x4fa7b0	new	weapon slots: lays out the slot panel ("ALL PRIMARY" and others, 0x38d930); callers 0x4fa3b0, 0x4fb260, 0x4fb6d0, 0x4fcd00	apache-proto-check-g35	2026-12-17		
0x4fae40	new	weapon slots: "Enable_c4" valve test (CValve::GetByName, HUD owner, 0x239ee0); caller 0x4fb8e0	apache-proto-check-g35	2026-12-17		
0x4faee0	new	weapon slots: lays out the "WEAPON EXCHANGE" panel; callers 0x4fb260, 0x4fb6d0, 0x4fb8e0, 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fb260	new	weapon slots: reads the character's weapons (GetCharacter, CCharacterType::GetWeaponByIndex); caller 0x4fcd00	apache-proto-check-g35	2026-12-17		
0x4fb4b0	new	weapon slots: applies the choice (SetupCharacterWeapon, AddWeapon); caller 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fb5d0	new	weapon slots: Off; caller CHUD::Off	apache-proto-check-g35	2026-12-17		
0x4fb6d0	new	weapon slots: On (0x4fa7b0, 0x4faee0); caller CHUD::On	apache-proto-check-g35	2026-12-17		
0x4fb7d0	new	weapon slots: a second "Enable_c4" valve test; caller 0x4fb8e0	apache-proto-check-g35	2026-12-17		
0x4fb8e0	new	weapon slots: equipment exchange step (0x4fae40, 0x4fb7d0, 0x383100, 0x4fa6e0, 0x4faee0); caller 0x4fbc80	apache-proto-check-g35	2026-12-17		
0x4fbc80	new	weapon slots: exchange input (GetButtonState, 0x4fb8e0, 0x4fcd00); caller 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fbe20	new	weapon slots: sets the Enable_* valves' callbacks for a weapon and its M203 (GetByName, MakeCallbacks), recursion with 0x4fc530	apache-proto-check-g35	2026-12-17		
0x4fc530	new	weapon slots: twin of 0x4fbe20 (mutual recursion); callers 0x4fbe20, 0x4fcb90	apache-proto-check-g35	2026-12-17		
0x4fcb90	new	SlotList tick (input 0x4fa3b0, colours 0x4fa560, exchange 0x4fbc80, apply 0x4fb4b0); caller CHUD::Tick	apache-proto-check-g35	2026-12-17		
0x4fcd00	new	weapon slots: opens or closes the panel (SetMenuState); callers 0x4fbc80, 0x4fcb90, 0x4fceb0	apache-proto-check-g35	2026-12-17		
0x4fceb0	new	SlotList UnInit; caller CHUD::ReInit_Uninit	apache-proto-check-g35	2026-12-17		
0x4fcfc0	new	SlotList Init (0x4fa210, Add2D); caller CHUD::Init	apache-proto-check-g35	2026-12-17		
0x4fd0a0	new	SlotList constructor (vtable 0x557840; strings, bitmaps, slot arrays); caller CHUD's constructor	apache-proto-check-g35	2026-12-17		
0x4fd1e0	new	SelectedSlot constructor (CWeaponSlot base: vtable 0x5577c0, then 0x5576c0); caller 0x4fd0a0	apache-proto-check-g35	2026-12-17		
0x4fd230	new	CWeaponSlot destructor (vtable 0x5577c0 +0x8)	apache-proto-check-g35	2026-12-17		
0x4fd290	new	CategorySlot constructor (vtable 0x5577c0, then 0x557740); caller 0x4fd0a0	apache-proto-check-g35	2026-12-17		
0x4fd350	new	CHealthBar: sets the floats +0x1c / +0x20 (position); callers BitmapReticule::UpdateColor, BitmapReticule::Init, CTeamNames::Init, 0x4f64c0, 0x4f6620	apache-proto-check-g35	2026-12-17		
0x4fd360	new	CHealthBar: sets the floats +0x24 / +0x28 (size); callers BitmapReticule::Init, CTeamNames::Init, 0x4f64c0, 0x4f6620	apache-proto-check-g35	2026-12-17		
0x4fd370	new	CHealthBar: update from a seal (team 0x239e00, SetPos of its parts); callers BitmapReticule::UpdateColor, CTeamNames::Tick, CMPInfoBox::Tick 0x4f6310	apache-proto-check-g35	2026-12-17		
0x4fd700	new	CHealthBar::Tick (vtable 0x5578b0 +0x38): places the bar at a world position (GetTranslate, Sub, Scale, SetPos)	apache-proto-check-g35	2026-12-17		
0x4fd9a0	new	CHealthBar destructor (vtable 0x5578b0 +0x8); callers ~CHUD, ~BitmapReticule, ~CTeamNames, CTeamNames' constructor, 0x4c0010	apache-proto-check-g35	2026-12-17		
0x4fda70	new	CHealthBar constructor (C2D, three C2DBitmap); callers the constructors of CHUD, BitmapReticule and CTeamNames	apache-proto-check-g35	2026-12-17		
0x4fdc70	new	CSpectatorInfo::Tick (vtable 0x557920 +0x38): "Kill Count :" and the other lines (sprintf)	apache-proto-check-g35	2026-12-17		
0x4fdf40	new	CSpectatorInfo::Off (vtable 0x557920 +0x18)	apache-proto-check-g35	2026-12-17		
0x4fdf50	new	CSpectatorInfo::On (vtable 0x557920 +0x1c), only when the valve test 0x239dd0 allows	apache-proto-check-g35	2026-12-17		
0x4fdfb0	new	CSpectatorInfo: CHUD::ReInit_Uninit helper	apache-proto-check-g35	2026-12-17		
0x4fe020	new	CSpectatorInfo: CHUD::ReInit_Init helper	apache-proto-check-g35	2026-12-17		
0x4fe0b0	new	CSpectatorInfo Init ("SPECTATOR INFO"; "newweapnbkrnd.tif" through 0x558fb8); caller CHUD::Init	apache-proto-check-g35	2026-12-17		
0x4fe420	new	CSpectatorInfo destructor (vtable 0x557920 +0x8); caller ~CHUD	apache-proto-check-g35	2026-12-17		
0x4fe500	new	CSpectatorInfo constructor; caller CHUD's constructor	apache-proto-check-g35	2026-12-17		
0x4fe630	new	mem_overload.cpp: free(pointer, file, line) for blocks of the zmalloc pools 0x608400.. or the heap; it took _free's call places (the destructors of COurGame and the states first)	apache-proto-check-g35	2026-12-17	src/Apps/FTS/mem_overload.cpp	
0x4fe940	new	mem_overload.cpp: pool allocator (small sizes from the zmalloc pools, else _malloc with file and line, "unknown"), citing "mem_overload.cpp"; caller 0x4fe590	apache-proto-check-g35	2026-12-17	src/Apps/FTS/mem_overload.cpp	
0x4fee50	0x1422c0	_zmalloc<four>::_zmalloc(unsigned): missed pair; element size 4 and the same stores (two more zeroed words, +0x20 and +0x24), then its init_page 0x4feea0 as before (settled pair); its caller moved from __sinit_main.cpp to mem_overload's initialiser 0x553180, as with _zmalloc<twenty>::_zmalloc 0x4ff260	apache-proto-check-g35	2026-12-17		
```
