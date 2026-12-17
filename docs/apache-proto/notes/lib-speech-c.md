# Stage 2: the speech-recognition middleware, list c (SOCOM 2 prototype lane, 2026-12-17)

List `(provider: speech middleware)` c, from `python tools/release/compare.py --lane apache-proto`
at HEAD 1a9bf9a9: 171 uncertain rows (9 unsure, 116 deviating `below-line` of which 21 weak, 1
exact `identical-copy`, 23 new, 22 removed), 15 sampled deviating rows (14 of them below the line
and counted there, one at 0.714) and 12 exact rows not listed. Checked by
`apache-proto-check-g32`, who did not write the tool; lists a and b of this library were with
other checkers and are not touched here. "S2" is the SOCOM 2 prototype `s2_proto.elf` (the tool's
"release"), "S1" the SOCOM 1 release `SCUS_971.34` (the tool's "prototype").

The list covers two address ranges of the library the game calls through `gsapi_*` and `reco*`:

- S2 0x397c08..0x39b2a0 (S1 0x353650..0x356d10): the GSAPI layer: the six ASRSPI callbacks,
  the `Context*` helpers, `ExtAudio*`, `ProcessAudio`, and the public `gsapi_*` functions;
- S2 0x3aaba0..0x3b6e30 (S1 0x364b68..0x36eed0): the `casr*` engine core, its state-machine
  callbacks, user-word training (`Train*`, the entropy helpers, `userword*`) and the delay block.

Evidence used, in this order: the function's calls in order and the callers, both images scanned
for `jal`/`j` and loaded code addresses; the slot a callback holds in a data table (the callback,
state, user-word and block tables keep their order, each at one constant address offset); the
gsapi error codes (0x80cc00xx) each function returns and the global or engine fields it reads or
writes; strings (the version string); the slot between paired neighbours; the body read side by
side. Disassembly came from the tools' decoder; Ghidra was not needed. Scratch scripts are in
`build/apache-proto/check-g32/` (`info.py`, `sbs.py` side-by-side listings, `xcheck.py` the
cross-check, `gen_block.py` the block below).

## Checked rows

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x397c08, 0x397e18, 0x397e80, 0x397ee0, 0x397f40, 0x397fa0 | `asrspi_cbResult`, `cbAbnorm`, `cbEnergyLevel`, `cbSNRLevel`, `cbSpeechDetected`, `cbTsDetected` | unsure 0.468; deviating 0.43 to 0.48 | confirmed | slots +0x18, +0, +0x10, +0x14, +4, +8 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8); `cbAgc` (exact) at +0xc between them |
| 0x398000 .. 0x398730 (8 rows) | `ContextActivate`, `ContextGetAction`, `ContextSetGcdData`, `ContextDeActivate`, `ContextSetActiveWords`, `ContextGetParam`, `ContextSetParam`, `ContextActivateParams` | deviating 0.24 to 0.63 | confirmed | callers are the pairs of S1's (once the gsapi rows below are corrected); calls in order |
| 0x3984e0 | 0x356aa0 `RestartEngine` | unsure 0.095 | **wrong**: corrected to 0x353ed8 `ContextSetWrdData` | the slot after `ContextSetCtxData` on both; `WrdDestroyWordList`, `heap_Alloc`(8), `WrdCreateWordList` with the same offsets; callers `gsapi_EngineSetImmediateContext` and `gsapi_ContextSetWrdData` |
| 0x39b1c8 | - | new | corrected to 0x356aa0 `RestartEngine` | `asrspi_Start` with the callback table and the two level callbacks, then `StartListening`; callers `asrspi_cbResult`, `ProcessAudio`, `gsapi_ExecServer`; the slot after `ActivateDefaultParams` on both |
| 0x398880 | 0x3564e8 `gsapi_ErrorGetString` | unsure 0.483 | confirmed (moved) | the same lookup in 8-byte (code, string) entries ended by 127, facility 0xcc, error 0x80cc007f; S2 puts it after `ContextActivateParams` |
| 0x398920, 0x398968, 0x3989b0, 0x398a38 | `ExtAudioInit`, `ExtAudioStop`, `InitDefaultParams`, `ProcessAudio` | deviating 0.53 to 0.67 | confirmed | callers `gsapi_EngineOpen`; `gsapi_EngineStop` and `StopListening`; `gsapi_LanguageLoadBuffer`; `gsapi_ExecServer` |
| 0x398c00 | 0x356d10 `CreateWordIdList` | deviating 0.336 | confirmed | its five calls in order; uncalled (inlined) in S1, called by `gsapi_ContextDisableWords` and `EnableWords` in S2 |
| 0x398cd0, 0x398dd8 | `gsapi_Close`, `gsapi_ContextActivate` | deviating 0.348; unsure 0.352 | confirmed | calls in order; caller `recoUnInit` |
| 0x398f20 | 0x354d10 `gsapi_ContextUnLoad` | deviating 0.222 | **wrong**: corrected to 0x3547c0 `gsapi_ContextDeActivate` | `ContextDeActivate`, `ContextUnLoad`, then `memset` of the 40-byte entry, as S1's `gsapi_ContextDeActivate`; slot after `gsapi_ContextActivate` |
| 0x399250 | - | new | corrected to 0x354d10 `gsapi_ContextUnLoad` | loops over the engine slots deactivating those that use the context, `ContextUnLoad`, `heap_Free`, decrements the count at global +0x88, as S1 |
| 0x399040, 0x399148 | - | new | corrected to 0x3548d0 `gsapi_ContextDisableWords`, 0x354a70 `gsapi_ContextEnableWords` | `asrspi_DeActivateWords` / `ActivateWords`, then `CreateWordIdList` (S1 has it inline); error 0x80cc000e; the order of the run |
| 0x399358, 0x3994e0, 0x3997f8, 0x399970, 0x399b30, 0x399c28, 0x399d10, 0x399f20 | `gsapi_EngineClose`, `EngineOpen`, `EngineStart`, `EngineStop`, `Init`, `GetVersion`, `LanguageLoadBuffer`, `LanguageUnLoad` | deviating 0.20 to 0.56 | confirmed | calls in order; `GetVersion` by its strings (below) |
| 0x3996a0 | 0x355160 `gsapi_EngineSetImmediateContext` | deviating (weak) 0.224 | **wrong**: corrected to 0x3552b0 `gsapi_EngineSetParam` | `ContextSetParam`, `ContextActivateParams`; errors 0x80cc000c and 0x80cc000d as S1's `EngineSetParam`; caller `recoInit2` |
| 0x39a000 | 0x356428 `gsapi_ExecServer` | deviating 0.214 | **wrong**: corrected to 0x355160 `gsapi_EngineSetImmediateContext` | `ContextAPIDeActivate`, `ContextSetCtxData`, `ContextSetGcdData`, `ContextSetWrdData`, `ContextActivate` in S1's order |
| 0x39a150 | 0x354c10 `gsapi_ContextLoadBuffer` | deviating 0.413 | confirmed (moved) | `heap_Alloc`(40), `memset`, `ContextSetCtxData`, the count at +0x88 incremented |
| 0x39a250 .. 0x39a7f8 (11 rows) | - | new | corrected to 0x355ca8 .. 0x356208 | the run `gsapi_ContextSetGcdData`, `ContextSetWrdData`, `ContextEnableAllWords`, `ContextDisableAllWords`, `EngineEnableWords`, `EngineDisableWords`, `EngineEnableAllWords`, `EngineDisableAllWords`, `ContextSetParam`, `ContextGetParam`, `EngineGetParam` in S1's order; each by its single callee and error codes |
| 0x39a930 | 0x3552b0 `gsapi_EngineSetParam` | unsure 0.196 | **wrong**: corrected to 0x356330 `gsapi_EngineSetMode` | rejects mode & 3 == 3 with 0x80cc0007 and stores the mode at engine +4, as S1's `EngineSetMode`; next in the run |
| 0x39aa38 | - | new | corrected to 0x356428 `gsapi_ExecServer` | `RestartEngine` then `ProcessAudio` per engine; 192 bytes on both |
| 0x39aaf8 | 0x3556d0 `gsapi_GetResultString` | unsure 0.373 | confirmed (moved) | errors 0x80cc000a, 0x80cc0080, 0x80cc000b; caller `cbrecoResult` |
| 0x39ac38 .. 0x39b028 (7 rows) | `gsapi_NotifySetCallback`, `NotifySetEnergyInterval`, `EngineSetUserData`, `EngineGetUserData`, `GetHeapHandle`, `SetHeapUserData`, `UseExternalAudio` | unsure 0.426; deviating 0.29 to 0.51 | confirmed | the fields: global +0x1c, engine +0x50, engine +0x4c (set, get), global +0, global +4, global +0x20 on both |
| 0x39b088 | - | new (copy) | corrected to 0x356978 `gsapi_GetNumContextsLoaded` | reads global +0x88, the count `gsapi_ContextLoadBuffer` increments and `gsapi_ContextUnLoad` decrements on both |
| 0x39b098 | 0x356978 `gsapi_GetNumContextsLoaded` | exact, identical-copy | **wrong**: new | equal code, but it reads global +0x10, the status word every gsapi call stores |
| 0x39b0a8 | 0x356988 `ActivateDefaultParams` | deviating 0.383 | confirmed | caller `ContextActivate`; `asrspi_SetParamList` |
| 0x3aaba0, 0x3aba80 | `casrCreateResult`, `cbIsoWordRecognised` | deviating 0.195, 0.458 | confirmed | callers; the same float constants; `CalcWordConfidence` and `casrFreeResult` inlined in S2 |
| 0x3ac0f8 | 0x36ab98 `cbDoSecondPassIfEnabled` | deviating 0.358 (moved) | confirmed | its two state-table words at the offset of their neighbours (0x529b94/0x529ba4 against 0x4737a4/0x4737b4); `casrGetParam`, `cbIsoWordRecognised`, `casrCreateResult` |
| 0x3ac2d0 .. 0x3b11e0 (31 rows) | the `casr*` functions from `casrEnableGenders` to `casrDoSecondPass` | deviating 0.10 to 0.66 | confirmed | callers and calls are the pairs of S1's (asrspi wrappers, intAcquisition, the user-word code); `casrGetActivatedData` by slot only (no caller on either side) |
| 0x3b0f18 | 0x366b68 `casrSetActiveWords` | unsure 0.258 (moved) | confirmed | callers `asrspi_ActivateWords`, `DeActivateWords`; `SetIsolatedWordDpActiveWords`, `FillContextV2VirtualTable` |
| 0x3b1240 .. 0x3b1960, 0x3b6610, 0x3b66e0, 0x3b67d0 .. 0x3b6a60 (19 rows) | the engine and user-word callbacks (`cbStateHandler` .. `cbSpellNothingRecognised`, `cbUserWordResultAvailable`, `cbScoreUserWordResultAvailable`, `cbCancelUserWordTraining` .. `cbDoUserWordTraining`) | deviating 0.10 to 0.62 | confirmed | each holds the same slot of its table on both sides: block table (S2 0x52af88, S1 0x474b98), state table (offset +0xb63f0), user-word table (offset +0xb6408) |
| 0x3b12b8, 0x3b12f0, 0x3b1a08, 0x3b1ad0, 0x3b1c28 | `casrSetParamNoClearErrorLog`, `casrGetParamNoClearErrorLog`, `cbTrain`, `Set_EndBackTraceMask_In_StateDict`, `CopyContextInfo` | deviating 0.22 to 0.55 | confirmed | single callees; `cbTrain` loaded by `casrOpen`; the bit-2 set/clear body; slot |
| 0x3b1c78, 0x3b20a0, 0x3b2528, 0x3b2858, 0x3b3508 | `TrainSmoothCounts`, `TrainProbsFromCounts`, `TrainInit`, `TrainSelectPhenom`, `TrainModels` | deviating 0.10 to 0.33 | confirmed | `TrainModels` calls the first two and `TrainSelectPhenom` in order, from `DoUserWordTraining` on both; entropy tables at the same offset |
| 0x3b37e0 | - | new | corrected to 0x36c318 `TrainCountsFromAcq` | the same engine offsets (+0x42c, +0x19c, +0x3fc, +0x400) and count increments of 50; uncalled on both |
| 0x3b39d8 | - | new | corrected to 0x36b960 `TrainFree` | the same body; uncalled in S2 (its frees are inlined in `TrainModels`) |
| 0x3b3a60, 0x3b3b70, 0x3b3ce8, 0x3b3f10 | - | new | corrected to 0x36c448 `CalcEntropy`, 0x36c490 `CalcEntropy4bit`, 0x36c528 `CalcEntropyMerged`, 0x36c5d8 `CalcEntropyMerged4bit` | the same table sums over 0x52b560 / 0x52b356 (S1 0x475160 / 0x474f56), nibble masks 0x3c0 and 0xf0 in the 4-bit pair; uncalled on both; S2 unrolls the loops |
| 0x3b4510 .. 0x3b6528, 0x3b6730, 0x3b6780, 0x3b6ab0, 0x3b6d58 (16 rows) | `InitUserWordTraining` .. `SendPartOfLabelsToEngine`, `DoLabelStop`, `DoLabelStart`, `ProcessDelayBlock`, `InitDelayBlock` | deviating 0.11 to 0.62 | confirmed | `DoUserWordTraining`'s 12 calls in S1's order; `DoLabelStop`/`Start` by call order; the delay block functions by the order `ConstructDelayBlock` loads them |
| - | `ContextSetWrdData`, `gsapi_ContextDeActivate`, `gsapi_ContextDisableWords`, `gsapi_ContextEnableWords`, the run of 11, `gsapi_EngineSetMode`, `TrainFree`, `TrainCountsFromAcq`, the 4 `CalcEntropy*` (22) | removed | all corrected | paired above |

Sampled at 0.70 and above: `casrGetActivatedContext` (0x3b0ac8, 0.714), confirmed: the slot
between `casrGainSet` and `casrGetActivatedData`, the same engine-magic check, no caller on either
side. The other 14 sampled rows are below the line and counted with those.

## The line (0.70)

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 31 | 28 | 3 (0x398f20 0.222, 0x3996a0 0.224, 0x39a000 0.214) |
| 0.30 to 0.50 | 44 | 44 | 0 |
| 0.50 to 0.70 | 41 | 41 | 0 |
| 0.70 and above, sampled | 1 | 1 | 0 |
| 0.70 and above, all 20 deviating in the ranges (cross-check only) | 20 | no difference pointed to a wrong pair | 0 |

The tool's own unsure rows, which carry no `below-line` flag: 9 rows, 7 right (below 0.30: 1 of 3;
0.30 to 0.50: 6 of 6), 2 wrong (0x3984e0 at 0.095, 0x39a930 at 0.196). The one exact
`identical-copy` row was wrong (0x39b098).

In this library the line separates little: the casr core keeps its callers and pairs right down
to 0.10 (`casrInitSegmentation`, `cbScoreUserWordResultAvailable`), because S2's compiler unrolls
small loops, inlines small helpers and calls float math. The five wrong pairs and the wrong twin
all sit in the gsapi layer below 0.25, where every public function has the same shape (a
`safeh_HandlesEqual` handle check, the engine-slot range check, the same error codes) and the
similarity cannot tell them apart; their calls and error codes can.

## Findings

- **The GSAPI layer is a later version; the engine interface is not.** `gsapi_GetVersion` builds
  its string from "GAME ASDK for Sony PlayStation2 1.00.02" in S1 and from "Game Speech API
  V2.02.01 for Sony PlayStation2" in S2, with the same "  [ASRSPI %d.%02d.%04d]" suffix;
  `casrGetSPIVersion` returns 0x02030000 on both (exact). The changed functions of the gsapi
  layer are the same functions with an extra check here and there (`gsapi_ErrorGetString` tests
  one more bit), not new ones.
- **No object added or dropped in these ranges.** Every S1 function of this list's rows has an S2
  counterpart; of S1's functions near them, `casrFreeResult` and `CalcWordConfidence` are inlined
  in S2 and `CheckEngineHandle` was not looked at (see the hints). The
  gsapi functions are in a different order in S2 (`gsapi_ErrorGetString` after the `Context*`
  helpers, `CreateWordIdList` after `ProcessAudio`, `gsapi_ContextLoadBuffer`,
  `gsapi_GetResultString` and `RestartEngine` further down), and the casr callbacks
  `cbDoSecondPassIfEnabled` and `casrSetActiveWords` and `TrainFree` moved inside their objects;
  the rest keeps S1's order.
- **The compiler shows in the bodies.** S2 calls `expf`, `logf`, `powf` where S1 called the double
  `exp`, `log`, `pow` (as the C-library note found); it unrolls small loops by four
  (`CalcEntropy*`, `TrainSmoothCounts`) and inlines small helpers (`casrFreeResult`,
  `CalcWordConfidence`, `TrainFree`), while S1 had `CreateWordIdList` inline and S2 calls it.
- **Game side, seen from the callers** (not rows of this list): S2's `recoTick` (0x4f8520) is an
  8-byte stub that no longer calls `gsapi_ExecServer`; `recoInit2` (0x4f8700) now makes the calls
  of S1's `recoSetupLanguage` (`gsapi_EngineOpen`, `LanguageLoadBuffer`, `EngineSetMode`,
  `NotifySetCallback`) and calls `gsapi_EngineSetImmediateContext`, `EngineSetParam`,
  `ExecServer`; `recoUnInit` (0x4f8600) calls `gsapi_ContextDeActivate` where S1 called
  `gsapi_ContextUnLoad`.

## New and removed

| S2 | what it does | name |
|---|---|---|
| 0x39b098 | returns global +0x10 of the gsapi state, the status word every gsapi call stores; no caller; the same 12 bytes as `gsapi_GetNumContextsLoaded` apart from the offset | none (no string; a status getter by reading) |

Removed: none. The 22 removed rows of the list are all pairs now (above).

## Still unsure

None of the rows.

## Conflicts

None: no row of `docs/apache-proto/settled-pairs.tsv` touches S2 0x397c08..0x39b2a0,
0x3aaba0..0x3b6e30 or S1 0x353650..0x356e40, 0x364b68..0x36eed0.

## Hints for other checkers

- **`casrFreeResult` (S1 0x3656f8) and `CalcWordConfidence` (S1 0x3649a8)**, removed in the map
  and not on this list: S2 has no standalone copy. `casrFreeResult`'s four `heap_Free` calls
  stand at its old call sites (`cbIsoWordRecognised`, `cbDoSecondPassIfEnabled`,
  `cbTOSRecognised`, `casrDoSpelling`), and `CalcWordConfidence`'s calls (`expf`, `fptodp`,
  `dpadd`, `dptoli`) appear inside S2's `casrCreateResult` (3808 bytes against 2956): inlined, by
  reading.
- **`CalcAccuracyCtxTree`**: S1's `casrActivateContext` calls it directly; S2's calls the new
  0x3a7b20 (176 bytes), which calls 0x3a6db0 (paired with `CalcAccuracyCtxTree` at 0.202). Whoever
  has those rows should decide whether 0x3a7b20 is a new wrapper or the function itself.
- **Table offsets** for pairing callbacks of this library: ASRSPI callback table S1 0x44c0c8 =
  S2 0x50c910; recognition state table +0xb63f0 (S1 0x4736d4 = S2 0x529ac4); user-word table
  +0xb6408 (S1 0x47348c = S2 0x529894); block table S1 0x474b98 = S2 0x52af88; entropy tables
  +0xb6400 (S1 0x474f56, 0x475160 = S2 0x52b356, 0x52b560); gsapi state S1 0x44c0f0 = S2
  0x50c938 (same field offsets: +0x10 status, +0x80 engines, +0x86 engine count, +0x88 contexts
  loaded).
- `CheckEngineHandle` (S1 0x356cb0, removed, uncalled in S1) sits between `StopListening` and
  `CreateWordIdList`; in S2 that place holds the new 0x39b440, 0x39b4c0, 0x39b518 before
  `WrdCreateWordList`. Not rows of this list; not checked.
- In the gsapi layer, similarity is no guide: read the callee and the 0x80cc00xx codes.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact `identical-copy` | 1 | 0 | 1 (0x39b098: the twin that reads +0x10; 0x39b088 is `gsapi_GetNumContextsLoaded`) |
| deviating below-line | 116 | 113 | 3 (0x398f20, 0x3996a0, 0x39a000) |
| unsure | 9 | 7 | 2 (0x3984e0, 0x39a930) |
| new | 23 | 0 | 23, now pairs: 19 with removed rows, 4 with S1 functions the tool had given to other S2 addresses |
| removed | 22 | 0 | 22, now pairs: 19 with new rows, 3 with S2 functions the tool had paired elsewhere |

The one new function left (0x39b098) comes from the exact row.

What misled it:

1. **One template for the whole API.** Every public gsapi function checks the handle with
   `safeh_HandlesEqual`, range-checks the engine slot and returns the same error codes, so the
   similarity of any two is 0.2 to 0.4. With the API reordered in S2, the slot and call-deviating
   rules chained one pair off: `gsapi_ExecServer`'s pair went to `EngineSetImmediateContext`,
   whose pair went to `EngineSetParam`, whose pair went to `EngineSetMode`; `gsapi_ContextUnLoad`
   went to `ContextDeActivate`; `RestartEngine`, moved to the end of the object in S2, was given
   the function in `ContextSetWrdData`'s slot.
2. **Equal twins of 12 bytes.** Two getters of the same global differ only in the field offset,
   which the tool masks with the relocation; it chose by position and took the wrong one.
3. **Runs of new against removed in the same order.** The eleven API functions, the two word
   enablers, the training and entropy helpers sat as new and removed runs in matching order; the
   tool pairs a slot only one against one.

Sample: 15 rows, all right (14 below the line, one at 0.714).

Cross-check: 180 pairs of the two ranges compared after the corrections (callers mapped through
the map, and each pair's set of callees). Differences looked at: 18 caller sets and 16 callee
sets. All are explained: game callers removed or folded into `recoInit2`, the `recoTick` stub,
the float math, the three inlined helpers and `CreateWordIdList` no longer inline, `casrActivateData`
as a new caller of `casrEnableGenders`, and the 0x3a7b20 wrapper. Pairs wrong beyond the list:
none.

## Not done

The check sheet was not generated: `compare.py --sheet ... --out <dir>` looks for the list under
the output folder and stops ("no lists ... yet"), and writing it into the shared folder risked the
other two checkers' files. The listings and scans above replaced it.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line and unsure pairs are listed so that their flag is lifted; the corrected rows
say what the tool had.

```tsv
0x397c08	0x353650	asrspi_cbResult: slot +0x18 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8); ContextGetParam, ContextGetAction, RestartEngine in order	apache-proto-check-g32	2026-12-17
0x397e18	0x353868	asrspi_cbAbnorm: slot +0 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8)	apache-proto-check-g32	2026-12-17
0x397e80	0x3538c8	asrspi_cbEnergyLevel: slot +0x10 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8); address loaded by gsapi_EngineStart and RestartEngine on both	apache-proto-check-g32	2026-12-17
0x397ee0	0x353920	asrspi_cbSNRLevel: slot +0x14 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8); address loaded by gsapi_EngineStart and RestartEngine on both	apache-proto-check-g32	2026-12-17
0x397f40	0x353978	asrspi_cbSpeechDetected: slot +4 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8)	apache-proto-check-g32	2026-12-17
0x397fa0	0x3539d0	asrspi_cbTsDetected: slot +8 of the ASRSPI callback table (S2 0x50c910, S1 0x44c0c8)	apache-proto-check-g32	2026-12-17
0x398000	0x353a28	ContextActivate: callers gsapi_ContextActivate and gsapi_EngineSetImmediateContext on both; the same 10 calls in order	apache-proto-check-g32	2026-12-17
0x398168	0x353b90	ContextGetAction: caller asrspi_cbResult on both; error 0x80cc0009	apache-proto-check-g32	2026-12-17
0x3982f0	0x353d10	ContextSetGcdData: callers gsapi_EngineSetImmediateContext and gsapi_ContextSetGcdData on both; tag 0x20444347	apache-proto-check-g32	2026-12-17
0x398488	0x353e88	ContextDeActivate: callers gsapi_ContextDeActivate, gsapi_ContextUnLoad, gsapi_EngineClose on both	apache-proto-check-g32	2026-12-17
0x3984e0	0x353ed8	ContextSetWrdData (the tool had RestartEngine): slot after ContextSetCtxData on both; WrdDestroyWordList, heap_Alloc(8), WrdCreateWordList with the same offsets; callers gsapi_EngineSetImmediateContext and gsapi_ContextSetWrdData	apache-proto-check-g32	2026-12-17
0x398570	0x353f60	ContextSetActiveWords: caller ContextActivate; calls asrspi_ActivateWords	apache-proto-check-g32	2026-12-17
0x398650	0x354038	ContextGetParam: callers asrspi_cbResult, gsapi_ContextGetParam, gsapi_EngineGetParam on both	apache-proto-check-g32	2026-12-17
0x398698	0x354078	ContextSetParam: callers gsapi_EngineSetParam and gsapi_ContextSetParam on both	apache-proto-check-g32	2026-12-17
0x398730	0x354110	ContextActivateParams: callers ContextActivate, gsapi_EngineSetParam, gsapi_ContextSetParam; TranslateGsapiParamId2AsrSpiParamId x3, asrspi_SetParamList	apache-proto-check-g32	2026-12-17
0x398880	0x3564e8	gsapi_ErrorGetString: the same lookup in 8-byte (code, string) entries ended by 127, facility 0xcc, error 0x80cc007f; moved after ContextActivateParams	apache-proto-check-g32	2026-12-17
0x398920	0x354290	ExtAudioInit: caller gsapi_EngineOpen; heap_Alloc	apache-proto-check-g32	2026-12-17
0x398968	0x3542e0	ExtAudioStop: callers gsapi_EngineStop and StopListening on both	apache-proto-check-g32	2026-12-17
0x3989b0	0x354328	InitDefaultParams: caller gsapi_LanguageLoadBuffer on both	apache-proto-check-g32	2026-12-17
0x398a38	0x3543b8	ProcessAudio: caller gsapi_ExecServer; the same calls (asrspi_GetState, ExtAudioGetSamples, Sid*, asrspi_Acquisition, StopListening, RestartEngine)	apache-proto-check-g32	2026-12-17
0x398c00	0x356d10	CreateWordIdList: the asrspi_GetActiveWords, heap_Realloc, heap_Alloc, asrspi_GetActiveWords, heap_Free sequence; uncalled in S1, called by gsapi_ContextDisableWords and EnableWords in S2	apache-proto-check-g32	2026-12-17
0x398cd0	0x354578	gsapi_Close: caller recoUnInit; gsapi_EngineClose, gsapi_LanguageUnLoad, rsrc_Close, heap_Close	apache-proto-check-g32	2026-12-17
0x398dd8	0x354688	gsapi_ContextActivate: ContextAPIDeActivate, ContextUnLoad, memset, ContextActivate as in S1	apache-proto-check-g32	2026-12-17
0x398f20	0x3547c0	gsapi_ContextDeActivate (the tool had gsapi_ContextUnLoad): ContextDeActivate, ContextUnLoad, then memset of the 40-byte entry, as S1 0x3547c0; slot after gsapi_ContextActivate	apache-proto-check-g32	2026-12-17
0x399040	0x3548d0	gsapi_ContextDisableWords: asrspi_DeActivateWords then the word-id list (now CreateWordIdList); error 0x80cc000e; order of the run	apache-proto-check-g32	2026-12-17
0x399148	0x354a70	gsapi_ContextEnableWords: asrspi_ActivateWords then CreateWordIdList; error 0x80cc000e; order of the run	apache-proto-check-g32	2026-12-17
0x399250	0x354d10	gsapi_ContextUnLoad: deactivates every engine slot using the context, ContextUnLoad, heap_Free, decrements the count at global +0x88, as S1 0x354d10	apache-proto-check-g32	2026-12-17
0x399358	0x354e10	gsapi_EngineClose: the same 10 calls; callers gsapi_Close and recoUnInit on both	apache-proto-check-g32	2026-12-17
0x3994e0	0x354f90	gsapi_EngineOpen: ExtAudioInit, SidInit, asrspi_OpenEngine, asrspi_ActivateLng; caller recoInit2 (S1 recoSetupLanguage)	apache-proto-check-g32	2026-12-17
0x3996a0	0x3552b0	gsapi_EngineSetParam (the tool had gsapi_EngineSetImmediateContext): ContextSetParam, ContextActivateParams; errors 0x80cc000c and 0x80cc000d; caller recoInit2	apache-proto-check-g32	2026-12-17
0x3997f8	0x3553e8	gsapi_EngineStart: asrspi_Start with the callback table and the two level callbacks, StartListening	apache-proto-check-g32	2026-12-17
0x399970	0x355548	gsapi_EngineStop: SidIsRecording, ExtAudioStop, SidStop, asrspi_GetState, asrspi_Stop; callers gsapi_EngineClose and recoUnInit	apache-proto-check-g32	2026-12-17
0x399b30	0x355818	gsapi_Init: heap_Open, heap_Calloc, rsrc_Open; caller recoInit2	apache-proto-check-g32	2026-12-17
0x399c28	0x355918	gsapi_GetVersion: version string (S1 GAME ASDK 1.00.02, S2 Game Speech API V2.02.01) and the same ASRSPI format string	apache-proto-check-g32	2026-12-17
0x399d10	0x3559f8	gsapi_LanguageLoadBuffer: gsapi_LanguageUnLoad, InitDefaultParams	apache-proto-check-g32	2026-12-17
0x399f20	0x355bc8	gsapi_LanguageUnLoad: callers gsapi_Close, gsapi_LanguageLoadBuffer, recoUnInit on both	apache-proto-check-g32	2026-12-17
0x39a000	0x355160	gsapi_EngineSetImmediateContext (the tool had gsapi_ExecServer): ContextAPIDeActivate, ContextSetCtxData, ContextSetGcdData, ContextSetWrdData, ContextActivate in order	apache-proto-check-g32	2026-12-17
0x39a150	0x354c10	gsapi_ContextLoadBuffer: heap_Alloc(40), memset, ContextSetCtxData, count at global +0x88 incremented; moved	apache-proto-check-g32	2026-12-17
0x39a250	0x355ca8	gsapi_ContextSetGcdData: only call ContextSetGcdData; order of the run	apache-proto-check-g32	2026-12-17
0x39a2e0	0x355d28	gsapi_ContextSetWrdData: only call ContextSetWrdData; order of the run	apache-proto-check-g32	2026-12-17
0x39a370	0x355da8	gsapi_ContextEnableAllWords: only call gsapi_ContextEnableWords	apache-proto-check-g32	2026-12-17
0x39a398	0x355dd8	gsapi_ContextDisableAllWords: only call gsapi_ContextDisableWords	apache-proto-check-g32	2026-12-17
0x39a3c0	0x355e08	gsapi_EngineEnableWords: asrspi_ActivateWords; error 0x80cc000d; order of the run	apache-proto-check-g32	2026-12-17
0x39a4c8	0x355f00	gsapi_EngineDisableWords: asrspi_DeActivateWords; error 0x80cc000d; order of the run	apache-proto-check-g32	2026-12-17
0x39a5d0	0x355ff8	gsapi_EngineEnableAllWords: only call gsapi_EngineEnableWords	apache-proto-check-g32	2026-12-17
0x39a5f8	0x356028	gsapi_EngineDisableAllWords: only call gsapi_EngineDisableWords	apache-proto-check-g32	2026-12-17
0x39a620	0x356058	gsapi_ContextSetParam: ContextSetParam, ContextActivateParams; error 0x80cc000c without 0x80cc000d; order of the run	apache-proto-check-g32	2026-12-17
0x39a738	0x356150	gsapi_ContextGetParam: ContextGetParam; id below 18, error 0x80cc000c	apache-proto-check-g32	2026-12-17
0x39a7f8	0x356208	gsapi_EngineGetParam: ContextGetParam; errors 0x80cc000c and 0x80cc000d	apache-proto-check-g32	2026-12-17
0x39a930	0x356330	gsapi_EngineSetMode (the tool had gsapi_EngineSetParam): rejects mode & 3 == 3 with 0x80cc0007, stores the mode at engine +4	apache-proto-check-g32	2026-12-17
0x39aa38	0x356428	gsapi_ExecServer: RestartEngine then ProcessAudio per engine; 192 bytes on both	apache-proto-check-g32	2026-12-17
0x39aaf8	0x3556d0	gsapi_GetResultString: errors 0x80cc000a, 0x80cc0080, 0x80cc000b; caller cbrecoResult; moved	apache-proto-check-g32	2026-12-17
0x39ac38	0x356550	gsapi_NotifySetCallback: stores global +0x1c; caller recoInit2 (S1 recoSetupLanguage)	apache-proto-check-g32	2026-12-17
0x39ac98	0x3565b0	gsapi_NotifySetEnergyInterval: stores engine +0x50 on both	apache-proto-check-g32	2026-12-17
0x39ad80	0x356688	gsapi_EngineSetUserData: stores engine +0x4c on both	apache-proto-check-g32	2026-12-17
0x39ae68	0x356760	gsapi_EngineGetUserData: reads engine +0x4c on both	apache-proto-check-g32	2026-12-17
0x39af60	0x356850	gsapi_GetHeapHandle: returns global +0; slot	apache-proto-check-g32	2026-12-17
0x39afc8	0x3568b8	gsapi_SetHeapUserData: stores global +4; slot	apache-proto-check-g32	2026-12-17
0x39b028	0x356918	gsapi_UseExternalAudio: stores global +0x20; slot	apache-proto-check-g32	2026-12-17
0x39b088	0x356978	gsapi_GetNumContextsLoaded (the tool gave the exact twin 0x39b098): reads global +0x88, the count gsapi_ContextLoadBuffer increments and gsapi_ContextUnLoad decrements on both	apache-proto-check-g32	2026-12-17
0x39b098	new	equal code to gsapi_GetNumContextsLoaded but reads global +0x10, the status every gsapi call stores; no S1 counterpart	apache-proto-check-g32	2026-12-17
0x39b0a8	0x356988	ActivateDefaultParams: caller ContextActivate; asrspi_SetParamList	apache-proto-check-g32	2026-12-17
0x39b1c8	0x356aa0	RestartEngine: asrspi_Start with the callback table and the two level callbacks, StartListening; callers asrspi_cbResult, ProcessAudio, gsapi_ExecServer; slot after ActivateDefaultParams on both	apache-proto-check-g32	2026-12-17
0x3aaba0	0x364b68	casrCreateResult: callers cbDoSecondPassIfEnabled, casrDoSpelling, cbTOSRecognised; the same float constants; CalcWordConfidence inlined	apache-proto-check-g32	2026-12-17
0x3aba80	0x3657e8	cbIsoWordRecognised: caller cbDoSecondPassIfEnabled; the same float constants	apache-proto-check-g32	2026-12-17
0x3ac0f8	0x36ab98	cbDoSecondPassIfEnabled: state-table word 0x529b94/0x529ba4 against 0x4737a4/0x4737b4, the offset of its neighbours; casrGetParam, cbIsoWordRecognised, casrCreateResult; moved	apache-proto-check-g32	2026-12-17
0x3ac2d0	0x365e00	casrEnableGenders: callers casrStart, casrSetParam, casrStartUserWordTraining (and casrActivateData); the gender tables	apache-proto-check-g32	2026-12-17
0x3ac6d0	0x366210	casrOpen: caller asrspi_OpenEngine; loads cbTrain and the block table	apache-proto-check-g32	2026-12-17
0x3ac8e0	0x366420	casrGetSessionData: caller casrExportData on both	apache-proto-check-g32	2026-12-17
0x3acd88	0x3668c0	casrReadLabelInQueue: callers casrStop and casrAcquisition on both	apache-proto-check-g32	2026-12-17
0x3ad038	0x366c90	casrGetActiveWords: callers asrspi_GetActiveWords, ActivateWords, DeActivateWords; GetIsolatedWordDpActiveWords	apache-proto-check-g32	2026-12-17
0x3ad208	0x366e60	InitParamList: caller casrOpen on both	apache-proto-check-g32	2026-12-17
0x3ad2e8	0x366f38	casrGetParam: the same 9 callers	apache-proto-check-g32	2026-12-17
0x3ad598	0x3671b0	casrSetParam: the same 10 callers	apache-proto-check-g32	2026-12-17
0x3adb58	0x3677e0	casrActivateData: callers asrspi_ActivateLng and asrspi_ActivateSessionData; FillLanguageVirtualTable	apache-proto-check-g32	2026-12-17
0x3ae178	0x367c50	casrActivateContext: the same 5 callers; CreateCtxTree, CreateCtxInfo, CalcAccuracyCtxInfo	apache-proto-check-g32	2026-12-17
0x3ae980	0x368420	casrDoSpelling: callers casrAcquisition and casrDoSecondPass; SendPartOfLabelsToEngine	apache-proto-check-g32	2026-12-17
0x3af460	0x368c70	casrAcquisition: callers intAcquisition and casrCheckUserWordConfusion on both	apache-proto-check-g32	2026-12-17
0x3af878	0x369000	casrStartUserWordTraining: caller asrspi_UswStartRecording; userwordStartUserWordTraining	apache-proto-check-g32	2026-12-17
0x3af9e0	0x369160	cbCheckConfusion: address loaded by casrCheckUserWordConfusion on both	apache-proto-check-g32	2026-12-17
0x3afe10	0x369410	casrCheckUserWordConfusion: caller asrspi_UswCheckConfusion; the same call sequence	apache-proto-check-g32	2026-12-17
0x3b0750	0x369bb8	casrInitSegmentation: callers DoDurationModeling and ScoreTranscriptions on both	apache-proto-check-g32	2026-12-17
0x3b0850	0x369ca0	casrAcknowledge: callers ASRSPICBTRAIN, asrspi_UswContinue, asrspi_UswAbort; userwordAcknowledge	apache-proto-check-g32	2026-12-17
0x3b0a60	0x369eb0	casrGainSet: callers asrspi_GainSet and ASRSPICBASKCURRENTGAIN on both	apache-proto-check-g32	2026-12-17
0x3b0b00	0x369f58	casrGetActivatedData: no caller on either side; slot between paired neighbours; heap_Alloc	apache-proto-check-g32	2026-12-17
0x3b0c98	0x36a0e8	casrGetLastError: the same 23 asrspi callers	apache-proto-check-g32	2026-12-17
0x3b0cd8	0x36a118	casrGetLastWarning: caller asrspi_UswContinue on both	apache-proto-check-g32	2026-12-17
0x3b0d18	0x36a148	casrGetSignalLevel: caller intAcquisition; slot before casrGetSNR	apache-proto-check-g32	2026-12-17
0x3b0d78	0x36a1a0	casrGetSNR: caller intAcquisition; slot; _tosControl	apache-proto-check-g32	2026-12-17
0x3b0e00	0x36a228	casrGetState: caller asrspi_Stop on both	apache-proto-check-g32	2026-12-17
0x3b0e60	0x36a280	casrImportContext: callers asrspi_UswCheckConfusion and asrspi_ActivateCtx on both	apache-proto-check-g32	2026-12-17
0x3b0ec0	0x36a2e8	casrImportData: callers asrspi_ActivateLng and asrspi_ActivateSessionData on both	apache-proto-check-g32	2026-12-17
0x3b0f18	0x366b68	casrSetActiveWords: callers asrspi_ActivateWords and asrspi_DeActivateWords; SetIsolatedWordDpActiveWords, FillContextV2VirtualTable; moved	apache-proto-check-g32	2026-12-17
0x3b10d8	0x36a340	casrGetCallbackErr: callers ConvErr and ASRSPICBTRAIN on both	apache-proto-check-g32	2026-12-17
0x3b1118	0x36a388	casrGetSegmStart: caller DoDurationModeling on both	apache-proto-check-g32	2026-12-17
0x3b1138	0x36a3a8	casrStoreSegmentation: caller ScoreTranscriptions on both	apache-proto-check-g32	2026-12-17
0x3b1190	0x36a3f8	casrEnableLabelInQueue: the same 4 callers; qQueueControl	apache-proto-check-g32	2026-12-17
0x3b11e0	0x36a438	casrDoSecondPass: caller casrStop; casrDoSpelling, casrDoIsoWordSecondPass, casrDoNormalSecondPass	apache-proto-check-g32	2026-12-17
0x3b1240	0x36a4a0	cbStateHandler: slot +0 of the block table casrOpen loads (S2 0x52af88, S1 0x474b98)	apache-proto-check-g32	2026-12-17
0x3b12b8	0x36a510	casrSetParamNoClearErrorLog: only call casrSetParam; slot	apache-proto-check-g32	2026-12-17
0x3b12f0	0x36a548	casrGetParamNoClearErrorLog: only call casrGetParam; slot	apache-proto-check-g32	2026-12-17
0x3b1328	0x36a580	cbInitArchitectureQueues: slot +4 of the block table casrOpen loads	apache-proto-check-g32	2026-12-17
0x3b1360	0x36a5c0	cbRegisterOutputQueue: slot +0xc of the block table casrOpen loads	apache-proto-check-g32	2026-12-17
0x3b13a8	0x36a610	cbGainRequest: state-table word 0x529b3c against 0x47374c	apache-proto-check-g32	2026-12-17
0x3b1410	0x36a670	cbAskCurrentGain: state-table word 0x529b2c against 0x47373c	apache-proto-check-g32	2026-12-17
0x3b1470	0x36a6d0	cbTOSAbnormalCond: state-table words 0x529b1c, 0x529b4c against 0x47372c, 0x47375c	apache-proto-check-g32	2026-12-17
0x3b1630	0x36a890	cbTSDetected: state-table word 0x529af4 against 0x473704	apache-proto-check-g32	2026-12-17
0x3b16a8	0x36a900	cbTSAfterStartDetected: state-table words 0x529b6c, 0x529c14 against 0x47377c, 0x473824	apache-proto-check-g32	2026-12-17
0x3b1728	0x36a978	cbStartDetected: state-table word 0x529ac4 against 0x4736d4	apache-proto-check-g32	2026-12-17
0x3b17a0	0x36a9e8	cbTOSRecognised: state-table word 0x529bc4 against 0x4737d4; casrCreateResult (casrFreeResult inlined)	apache-proto-check-g32	2026-12-17
0x3b18d0	0x36aa70	cbNothingRecognised: state-table words 0x529bb4, 0x529bd4 against 0x4737c4, 0x4737e4	apache-proto-check-g32	2026-12-17
0x3b1960	0x36aaf8	cbSpellNothingRecognised: state-table word 0x529bf4 against 0x473804	apache-proto-check-g32	2026-12-17
0x3b1a08	0x36ace8	cbTrain: address loaded by casrOpen on both	apache-proto-check-g32	2026-12-17
0x3b1ad0	0x36adb0	Set_EndBackTraceMask_In_StateDict: sets or clears bit 2 of halfword entries over a range, the same body unrolled on the other branch; slot	apache-proto-check-g32	2026-12-17
0x3b1c28	0x36aff0	CopyContextInfo: slot; heap_Alloc, memcpy; 76 bytes on both	apache-proto-check-g32	2026-12-17
0x3b1c78	0x36b040	TrainSmoothCounts: first call of TrainModels on both	apache-proto-check-g32	2026-12-17
0x3b20a0	0x36b240	TrainProbsFromCounts: second call of TrainModels on both; log became logf	apache-proto-check-g32	2026-12-17
0x3b2528	0x36b480	TrainInit: caller DoUserWordTraining at the same place; the allocations; log became logf	apache-proto-check-g32	2026-12-17
0x3b2858	0x36b9e8	TrainSelectPhenom: third call of TrainModels; entropy tables 0x52b356, 0x52b560 against 0x474f56, 0x475160	apache-proto-check-g32	2026-12-17
0x3b3508	0x36c160	TrainModels: caller DoUserWordTraining; TrainSmoothCounts, TrainProbsFromCounts, TrainSelectPhenom, then TrainFree inlined	apache-proto-check-g32	2026-12-17
0x3b37e0	0x36c318	TrainCountsFromAcq: the same offsets (+0x42c, +0x19c, +0x3fc, +0x400) and count increments of 50; uncalled on both	apache-proto-check-g32	2026-12-17
0x3b39d8	0x36b960	TrainFree: the same body (list at +0x3fc, +0x424, +0x418 freed through the heap at +0x234); uncalled in S2, inlined in TrainModels	apache-proto-check-g32	2026-12-17
0x3b3a60	0x36c448	CalcEntropy: sums table 0x52b560 (S1 0x475160) over strided bytes; loop unrolled by 4; uncalled on both	apache-proto-check-g32	2026-12-17
0x3b3b70	0x36c490	CalcEntropy4bit: the same over nibbles (masks 0x3c0 and 0xf0); uncalled on both	apache-proto-check-g32	2026-12-17
0x3b3ce8	0x36c528	CalcEntropyMerged: tables 0x52b356 and 0x52b560 (S1 0x474f56, 0x475160); uncalled on both	apache-proto-check-g32	2026-12-17
0x3b3f10	0x36c5d8	CalcEntropyMerged4bit: the same tables over nibbles; uncalled on both	apache-proto-check-g32	2026-12-17
0x3b4510	0x36c900	InitUserWordTraining: caller userwordStartUserWordTraining on both	apache-proto-check-g32	2026-12-17
0x3b4638	0x36ca28	ExitUserWordTraining: callers cbCancelUserWordTraining and cbDoUserWordTraining on both	apache-proto-check-g32	2026-12-17
0x3b4710	0x36cb20	SendLabelsToEngine: the same 4 callers	apache-proto-check-g32	2026-12-17
0x3b4810	0x36cc18	CalcF2: caller FindBestTranscription; pow and exp became powf and expf	apache-proto-check-g32	2026-12-17
0x3b4a48	0x36ceb0	FindBestTranscription: caller DoUserWordTraining at the same place; the same float constants	apache-proto-check-g32	2026-12-17
0x3b4de0	0x36d2a8	DoDurationModeling: caller DoUserWordTraining; casrGetSegmStart, casrInitSegmentation	apache-proto-check-g32	2026-12-17
0x3b5480	0x36d700	ScoreTranscriptions: first call of DoUserWordTraining; casrStoreSegmentation	apache-proto-check-g32	2026-12-17
0x3b5dd0	0x36df60	CheckConsistency: caller DoUserWordTraining; SendLabelsToEngine between casrEnableLabelInQueue calls	apache-proto-check-g32	2026-12-17
0x3b6000	0x36e170	RejectTrainUtters: called twice by DoUserWordTraining at the same places	apache-proto-check-g32	2026-12-17
0x3b6230	0x36e3b0	DoUserWordTraining: caller cbDoUserWordTraining; the same 12 calls in order	apache-proto-check-g32	2026-12-17
0x3b64d0	0x36e5f0	userwordStartUserWordTraining: caller casrStartUserWordTraining; InitUserWordTraining	apache-proto-check-g32	2026-12-17
0x3b6528	0x36e648	SendPartOfLabelsToEngine: caller casrDoSpelling on both	apache-proto-check-g32	2026-12-17
0x3b6610	0x36e720	cbUserWordResultAvailable: state-table word 0x529c04 against 0x473814	apache-proto-check-g32	2026-12-17
0x3b66e0	0x36e7e0	cbScoreUserWordResultAvailable: state-table word 0x529c3c against 0x47384c	apache-proto-check-g32	2026-12-17
0x3b6730	0x36e830	DoLabelStop: the same 3 callers; _tosControl then casrEnableLabelInQueue	apache-proto-check-g32	2026-12-17
0x3b6780	0x36e878	DoLabelStart: the same 3 callers; casrEnableLabelInQueue then _tosControl	apache-proto-check-g32	2026-12-17
0x3b67d0	0x36e8c0	cbCancelUserWordTraining: user-word table words 0x529914, 0x529924 against 0x47350c, 0x47351c	apache-proto-check-g32	2026-12-17
0x3b6810	0x36e900	cbUtteranceNotAccepted: user-word table word 0x529904 against 0x4734fc	apache-proto-check-g32	2026-12-17
0x3b6898	0x36e980	cbUtteranceAccepted: user-word table word 0x5298d4 against 0x4734cc	apache-proto-check-g32	2026-12-17
0x3b6978	0x36ea48	cbLastUtteranceAccepted: user-word table word 0x5298e4 against 0x4734dc	apache-proto-check-g32	2026-12-17
0x3b6a60	0x36eb18	cbDoUserWordTraining: user-word table word 0x5298f4 against 0x4734ec; DoUserWordTraining, ExitUserWordTraining	apache-proto-check-g32	2026-12-17
0x3b6ab0	0x36eb68	ProcessDelayBlock: first address ConstructDelayBlock loads on both	apache-proto-check-g32	2026-12-17
0x3b6d58	0x36edf8	InitDelayBlock: second address ConstructDelayBlock loads on both; _tosGetProfileU32 x2	apache-proto-check-g32	2026-12-17
```

All pairs are deviating. 0x39b098 is new. No removed row remains: every removed row of the list is paired above.
