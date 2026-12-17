# Stage 2: speech-recognition middleware, list a (SOCOM 2 prototype lane, 2026-12-17)

List `(provider: speech middleware)` a: SOCOM 2 ranges 0x39b288-0x3aaa70 (the end of the gsapi
glue, the `asrspi_*` layer, the second-pass context and tree code) and 0x3c94e8-0x3d84d0 (the
matrix, smoothing, spectral-subtraction, VAD, VQ, window, combiner, distance, pitch, histogram and
subsampler objects). 182 uncertain rows: 142 deviating `below-line`, 7 weak deviating (also
below the line), 9 unsure, 14 new, 10 removed; 15 sampled deviating rows (4 of them at 0.70 or
above); 15 exact rows not listed. Lists b and c of the same library are other checkers'. Pairing
by `python tools/release/compare.py --lane apache-proto` at HEAD 1a9bf9a9; checked by
`apache-proto-check-g30`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the tool's
"release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"). Ghidra was not needed; both
images were read with the tools' decoder. Scratch scripts are in this checker's folder under
`build/apache-proto/`.

The library has almost no strings in these ranges, so the evidence was, in this order: the call
site inside an already paired caller (both images scanned for `jal`/`j` and loaded code
addresses, the two reference lists aligned); the ordered list of paired callees; the
function-pointer tables the `Construct*` functions fill (the neighbouring words mapped through
the map); the slot between paired neighbours; the body, side by side, for every row that the
first four did not settle.

## Checked rows

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 148 rows | 148 functions | deviating below-line (6 weak), 0.02 to 0.70 | confirmed | 126 are called at the same place by a paired caller or sit at the same entry of a paired function-pointer table; 16 (mostly callerless `asrspi_*` entry points) make the same paired calls in the same order; 6 rest on their slot between paired neighbours (`Tone_Of_Final` and its TreeCtx twin, `mtxMac`, `CalculateDistance`, `SlidingHisto_Clear`; `asrspi_UswAbort` also has S1's calls in order plus one more stop path) |
| 0x39ea60, 0x39eb70 | `asrspi_EnableAGC`, `asrspi_DisableAGC` | deviating 0.617, unsure 0.645 | confirmed | twins: `casrSetParam(h, 11, 1)` against `(h, 11, 0)` on both sides |
| 0x39f028, 0x39f160 | `asrspi_GetLngVersion`, `asrspi_GetCtxVersion` | deviating 0.623 | confirmed | twins: `FillLanguageVirtualTable` and error 0x80040008 against `FillContextV2VirtualTable` and 0x80040009 |
| 0x3c98d0, 0x3c9f80 | `mtxDeleteCol`, `imtxDeleteCol` | deviating 0.531 | confirmed | twins of equal code; `Smoothing` calls the second on both sides, the first keeps its slot after `mtxAssociateAll` |
| 0x3a3188, 0x3aa948 | `Tone_Of_Final`, `Tone_Of_Final_TreeCtx` | deviating 0.625 | confirmed | no caller (inlined everywhere); each keeps its slot in its own block |
| 0x39b670, 0x3a33e0, 0x3a7da0, 0x3cea08, 0x3d3a38, 0x3d75f0 | `WrdCreateWordList`, `CreateSecondPassContext`, `_FreeTree`, `FreeVq1500`, `ProcessGenderFilter`, `SlidingHisto_Free` | unsure 0.17 to 0.45 (`moved`, `low-similarity`) | confirmed | same callers or loaders and the same calls; the "moved" ones were moved inside their file (below) |
| 0x3a6db0 | 0x3611d0 `CalcAccuracyCtxTree` | deviating 0.202, weak (slot-only), below-line | **wrong**: is 0x361ed8 `CalcNrNodes10` | recursive, takes the float in `$f12`, the same double-precision steps and `CalcNrNodes` loop; `CalcAccuracyCtxTree` is the new row 0x3a7b20 |
| 0x3ca8b0 | 0x37d5e0 `FreeResourcesAcne` | unsure 0.222 | **wrong**: is 0x380e20 `smtDestruct` | calls the two destructors in `smtDestruct`'s order; `FreeResourcesAcne` is inlined into `ControlAcne` |
| 0x3d83f8 | 0x38ee80 `Voicing_Reset` | unsure 0.044 | **wrong**: is 0x38d320 `Subsampler_Reset` | the same clearing loops, every offset +4, no call; `Voicing_Reset` is 0x3da948 (a new row of list b) |
| 0x39b440, 0x39f488, 0x3a7b20, 0x3a7bd0, 0x3a9c68, 0x3c9840, 0x3c9ea8 | - | new | corrected to `CheckEngineHandle`, `_engineFree`, `CalcAccuracyCtxTree`, `FreeTree`, `FreeSecondPassContext_ForChinese_TreeCtx`, `mtxDestruct`, `imtxDestruct` | see the block |
| 0x39b4c0, 0x39b518, 0x3a5c58, 0x3cfdd0, 0x3d7650, 0x3d7660 | - | new | confirmed new | see New and removed |
| 0x3d7778 | - | new (already settled by `apache-proto-check-clib`) | confirmed new | the get half of the 0x3d7650/0x3d7660 session helpers |
| - | `CheckEngineHandle`, `_engineFree`, `FreeTree`, `CalcNrNodes10`, `FreeSecondPassContext_ForChinese_TreeCtx`, `smtDestruct`, `Subsampler_Reset` | removed | corrected (paired above) | |
| - | `FreeResourcesSpecSub`, `CalcWordConfidence`, `casrFreeResult` | removed | confirmed | inlined: their calls stand at their place in every caller |

Sampled rows at 0.70 and above (all confirmed): `VadPutSession` 0.910 (caller `ControlVad` at
the same place), `ConstructLookAhead` 0.774 and `ConstructSHS_VUV` 0.774 (address in the same
table entry, 6 of 6 neighbours paired), `ControlLookAhead` 0.760 (address loaded by
`ConstructLookAhead`). The 11 sampled rows below the line are counted with the below-line rows.

## The line (0.70)

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 41 | 40 | 1 (`CalcAccuracyCtxTree`, 0.202) |
| 0.30 to 0.50 | 49 | 49 | 0 |
| 0.50 to 0.70 | 59 | 59 | 0 |
| 0.70 and above, sampled | 4 | 4 | 0 |
| 0.70 and above, all 46 of the ranges (31 deviating, 15 exact; cross-check only) | 46 | no difference pointed to a wrong pair | 0 |

The tool's 9 unsure rows (no `below-line` flag): 7 right (one at 0.17, five at 0.30 to 0.50,
one at 0.645), 2 wrong (`FreeResourcesAcne` 0.222 and `Voicing_Reset` 0.044).

In this library the line separates nothing either. The similarity of right pairs falls to
0.02 (`PitchCombinerReset`) because the whole library was rebuilt (below): registers shift,
loops are unrolled differently, double-precision helper calls vanish. The three wrong pairs
come from an inlined wrapper (two) and from work moved between two functions (one), and each
took the place of a pair the tool had left as one new and one removed row.

## Findings

**Same library version, rebuilt.** Both executables carry the same ASRSPI version string
(`Version : ASRSPI16 Version RLS_ASRSPI16_2.03.00`); SOCOM 2 also has `Game Speech API V2.02.01
for Sony PlayStation2`, which SOCOM 1 lacks. The changes in these ranges look like the newer
compiler and runtime library more than new code:

- **Double math became single.** Where SOCOM 1 calls `log`, `exp`, `floor`, `atan`, `cos` through
  `fptodp`/`dptofp` (`SpectralSubtraction` 19 `log` and one `exp`, `CreateFreqWindow`,
  `InitWindow`, `SlidingHisto_NewItem`, `CalcWordConfidence`), SOCOM 2 calls `logf`, `expf`,
  `floorf`, `atanf`, `cosf` (the float overloads); this alone takes those pairs' shared calls
  down to between 0 and 60 %.
  The pure double-precision arithmetic (`litodp`, `dpadd`, `dpmul`, `dpcmp`) is kept.
- **More inlining.** `FreeResourcesAcne`, `FreeResourcesSpecSub`, `casrFreeResult` and
  `CalcWordConfidence` are inlined into all their callers; `Voicing_Reset` into `InitVoicing`
  (an out-of-line copy remains); `_FreeTree` is inlined one level into `FreeTree` and
  `SetIsolatedWordDpActiveWords`; `TranslateGsapiParamId2AsrSpiParamId` into 0x39b518.
- **Functions moved inside their files.** The destructors now follow their constructors
  (`mtxDestruct` after `mtxConstruct`, `imtxDestruct` after `imtxConstruct`, `smtDestruct` after
  `Smoothing`), `FreeVq1500` went to the end of its file, `ProcessGenderFilter` after
  `ConstructGenderFilter`, `SlidingHisto_Free` after `SlidingHisto_Clear`, `Subsampler_Reset`
  before `Subsampler_Free`, `asrspi_GainSet` after `asrspi_Stop`, `CreateSecondPassContext`
  after the ForChinese block; the tree-context file is reshuffled (`CalcNrNodes10` now follows
  `intCreateCtxTree`, `CreateCtxTree`, `CalcAccuracyCtxTree`, `FreeTree`, `_FreeTree` follow
  `SetIsolatedWordDpActiveWords`). The file order itself is SOCOM 1's.
- **A few real source changes.** `CalcAccuracyCtxTree`'s first tree level moved into
  `CalcNrNodes10`; `FreeTree` frees two more buffers (+0x45c, +0x460); `AddFollowers` lost a
  helper to 0x3a5c58; TriggerLR has a session size/put/get triple (0x3d7650, 0x3d7660, 0x3d7778,
  the pattern of `VadGetSession`/`VadPutSession`); `SlidingHisto_LowerQuantile` and
  `SlidingHisto_Clear` gained `ControlTriggerLR` as caller; the start step of `RestartEngine`
  moved into the new 0x39b1c8 (list c).

No object is added or dropped in these ranges.

## New and removed

| SOCOM 2 | what it does |
|---|---|
| 0x39b4c0 | clears the gsapi engine table (140 bytes at 0x50c938) and a second buffer, sets the two halfwords before the table to 4 and 500; no caller |
| 0x39b518 | engine parameter query: the `gsapi_EngineGetParam` checks (errors 0x80cc0001, 0x89, 0x83, 0x0c; 18 ids), id 9 from the engine object, any other id through the `TranslateGsapiParamId2AsrSpiParamId` table and `asrspi_GetParamList`; no caller. Not `gsapi_EngineGetParam`, which is 0x39a7f8 (list c) |
| 0x3a5c58 | helper split out of `AddFollowers`: grows two node arrays with `heap_Realloc` |
| 0x3cfdd0 | walks the language's states (count +0x30, 192-byte records) and fills a table, with its own path when the distance function at +0x68 is `DistCalc4Bit`; callers `LoadLanguage`, `ControlDistSilProcess` |
| 0x3d7650 | TriggerLR session size: 8 + 4 x the count at +0x104; caller `ControlTriggerLR` |
| 0x3d7660 | TriggerLR session put: clears the histogram block +0xf0..+0x110, copies a saved table in and recounts it; caller `ControlTriggerLR` |

None is named: no string or public interface gives a name. Removed: `FreeResourcesAcne`,
`FreeResourcesSpecSub`, `CalcWordConfidence`, `casrFreeResult` (inlined, see Findings).

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD 1a9bf9a9: the only settled row in the
ranges (0x3d7778 new, `apache-proto-check-clib`) agrees and is not repeated.

One with the unmerged note of list b (`lib-speech-b.md`, written at the same time), for the
coordinator to decide:

- That note keeps 0x3da948 as **new** ("voicing buffer reset ... tail-calls `Voicing_Reset`")
  and, in its hints, takes 0x3d83f8 as `Voicing_Reset`. This block pairs 0x3da948 with
  `Voicing_Reset` 0x38ee80 and 0x3d83f8 with `Subsampler_Reset` 0x38d320. The bodies decide:
  0x3da948 is SOCOM 1's `Voicing_Reset` instruction for instruction (a halfword clearing loop
  over +0x124..+0x12c, a word loop over +0x130..+0x138, the stores to +0x134, +0x13c, +0x148,
  then a tail jump), each offset +4 against SOCOM 1 (+0x120 .. +0x144); 0x3d83f8 has no
  halfword loop and no call, and is SOCOM 1's `Subsampler_Reset` (word loops over +0x17c..+0x198
  against +0x178..+0x194, the same `srl`/`sll` step from +0x168/+0x164). Its tail jump from
  0x3da948 is `Voicing_Reset`'s tail jump to `Subsampler_Reset`; `InitVoicing` calls 0x3d83f8
  because it inlines `Voicing_Reset` (864 bytes against 628).
- The same note's block also holds 0x3c9840 `mtxDestruct` and 0x3c9ea8 `imtxDestruct`; they
  agree with this block: keep one copy.

## Still unsure

None of the rows. The descriptions of the six new functions are readings, not names.

## Hints for other checkers

Rows of lists b and c that this list's evidence settles; three are in the block, because their
partner is a row of this list:

- list b: `mtxDestruct` 0x37ffe8 and `imtxDestruct` 0x380038 (removed there) are 0x3c9840 and
  0x3c9ea8 of this list; the new 0x3da948 is `Voicing_Reset` 0x38ee80. These three rows are in
  the block (see Conflicts for 0x3da948).
- list b: `TriggerLR_Reset` 0x38dbb8 (removed) is inlined into `ControlTriggerLR` 0x3d8d58: its
  eight zero stores stand there (offsets mostly +4) and the call goes to `Voicing_Reset`
  0x3da948 directly.
- list c: 0x39a7f8 (new) is `gsapi_EngineGetParam` 0x356208 (removed): the same body up to the
  final call, now a tail jump to `ContextGetParam`. By their calls, 0x39a738 looks like
  `gsapi_ContextGetParam` 0x356150 (`safeh_HandlesEqual`, `ContextGetParam`) and 0x39a620 like
  `gsapi_ContextSetParam` 0x356058 (`ContextSetParam`, `ContextActivateParams`); not checked.
- list c: the removed `ContextSetWrdData` is gone from its callers; `RestartEngine` now calls
  `WrdCreateWordList` and `WrdDestroyWordList`, and its calls to `asrspi_Start` and
  `StartListening` moved into the new 0x39b1c8.
- The double-to-single math change (`log` to `logf` and so on) is library-wide: expect low call
  overlap wherever SOCOM 1 used `fptodp`/`dptofp` around a libm call.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| deviating (below-line, incl. weak) | 149 | 148 | 1 |
| unsure | 9 | 7 | 2 |
| new | 14 | 7 (one already settled) | 7 missed pairs (CheckEngineHandle, _engineFree, CalcAccuracyCtxTree, FreeTree, FreeSecondPassContext_ForChinese_TreeCtx, mtxDestruct, imtxDestruct) |
| removed | 10 | 3 | 7 missed pairs (CheckEngineHandle, _engineFree, FreeTree, CalcNrNodes10, FreeSecondPassContext_ForChinese_TreeCtx, smtDestruct, Subsampler_Reset) |

- Sample: 15 rows, 0 wrong.
- Cross-check: 204 committed pairs of the ranges compared by callers, loaders and table words
  mapped through the map; 15 differences looked at; 3 pairs wrong (the three above, all
  already in the uncertain rows). The other 12 are callers that are new or removed (the gsapi
  enable/disable and set/get functions of list c, `ContextSetWrdData`, `FreeTree`,
  `CalcNrNodes10`, the new 0x39b1c8, 0x39b518, 0x3cfdd0) or `ControlTriggerLR` calling two
  histogram functions it inlined before.

What misled it:

1. **Wrappers inlined, the wrapped function paired in their place.** Where SOCOM 1's
   `ControlAcne` calls `FreeResourcesAcne`, SOCOM 2's calls `smtDestruct` (the wrapper is
   inlined); where SOCOM 1's `InitVoicing` calls `Voicing_Reset`, SOCOM 2's calls
   `Subsampler_Reset`. The call-site rule paired the wrapper with the wrapped function: both
   wrong unsure pairs.
2. **Work moved between two functions.** `CalcAccuracyCtxTree` handed its first tree level to
   the recursive `CalcNrNodes10`, which then looks like the old `CalcAccuracyCtxTree`; the
   slot-only pair took it.
3. **No caller on one side, or moved inside the file.** `CheckEngineHandle`, `_engineFree` and
   `FreeSecondPassContext_ForChinese_TreeCtx` have no caller on one side, the destructors and
   `FreeTree` moved, so neither caller-to-callee propagation nor the slot rule reached them.
   The body (the same engine table, 0x50c938 against 0x44c0f0; the same field offsets) and the
   ordered list of paired callees settle all seven missed pairs.
4. **Twins by call sequence.** `mtxDestruct` and `imtxDestruct` are equal code; only the order
   of `smtDestruct`'s calls tells them apart.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner and
flags empty, library rows). The 155 confirmed below-line and unsure pairs are listed so that their
flag is lifted; then the 11 corrected pairs, 6 new and 4 removed rows.

```tsv
0x39b288	0x356b68	TranslateGsapiParamId2AsrSpiParamId: caller ContextActivateParams at the same place	apache-proto-check-g30	2026-12-17		
0x39b2a0	0x356b80	StartListening: caller gsapi_EngineStart at the same place; SidIsRecording, ExtAudioStart, SidStart; RestartEngine's call moved into new 0x39b1c8	apache-proto-check-g30	2026-12-17		
0x39b370	0x356c18	StopListening: caller ProcessAudio at the same place; 3 of 3 paired calls common	apache-proto-check-g30	2026-12-17		
0x39b670	0x356df0	WrdCreateWordList: same 164 bytes in outline, heap_Calloc and strlen; SOCOM 1 caller ContextSetWrdData is removed, RestartEngine calls it now	apache-proto-check-g30	2026-12-17		
0x39b718	0x356e98	WrdDestroyWordList: heap_Free of the word list; caller ContextUnLoad; ContextSetWrdData removed, RestartEngine calls it now	apache-proto-check-g30	2026-12-17		
0x39b748	0x356ee0	ConvErr: callers ASRSPICBTRAIN, asrspi_ActivateCtx, asrspi_ActivateLng ... at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x39bae0	0x3571f0	asrspi_UswStartRecording: the same 16 calls in order	apache-proto-check-g30	2026-12-17		
0x39bd88	0x3574a0	asrspi_UswContinue: the same 12 calls in order	apache-proto-check-g30	2026-12-17		
0x39bf80	0x357678	asrspi_UswCheckConfusion: the same 19 calls in order	apache-proto-check-g30	2026-12-17		
0x39c1a8	0x3578a8	asrspi_UswStopRecording: the same 12 calls in order	apache-proto-check-g30	2026-12-17		
0x39c300	0x357a00	asrspi_UswAbort: the same calls in order with one more casrStop and error path; slot in the unbroken asrspi run	apache-proto-check-g30	2026-12-17		
0x39c4c8	0x357b88	asrspi_UswGetNbrRecsNeeded: the same 8 calls in order	apache-proto-check-g30	2026-12-17		
0x39c608	0x357cd0	asrspi_OpenEngine: caller gsapi_EngineOpen at the same place; the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x39c738	0x357e00	asrspi_CloseEngine: caller gsapi_EngineClose at the same place; the same 16 calls in order	apache-proto-check-g30	2026-12-17		
0x39c920	0x357fe8	asrspi_ActivateLng: caller gsapi_EngineOpen at the same place; the same 19 calls in order	apache-proto-check-g30	2026-12-17		
0x39cba8	0x358270	asrspi_ActivateCtx: callers ContextActivate, ContextDeActivate at the same place; the same 20 calls in order	apache-proto-check-g30	2026-12-17		
0x39ce28	0x3584f0	asrspi_SetParamList: callers ActivateDefaultParams, ContextActivateParams at the same place; 12 of 14 paired calls common	apache-proto-check-g30	2026-12-17		
0x39d260	0x3588f0	asrspi_GetParamList: the same 12 calls in order	apache-proto-check-g30	2026-12-17		
0x39d540	0x358b80	asrspi_GetActiveWords: caller CreateWordIdList at the same place; the same 17 calls in order	apache-proto-check-g30	2026-12-17		
0x39d740	0x358d70	asrspi_ActivateWords: caller ContextSetActiveWords at the same place; the same 25 calls in order	apache-proto-check-g30	2026-12-17		
0x39dce0	0x359270	asrspi_DeActivateWords: the same 19 calls in order	apache-proto-check-g30	2026-12-17		
0x39e070	0x359580	asrspi_Start: caller at the same place; the same 13 calls; RestartEngine's call moved into new 0x39b1c8	apache-proto-check-g30	2026-12-17		
0x39e300	0x3597f8	asrspi_Stop: caller gsapi_EngineStop at the same place; the same 13 calls in order	apache-proto-check-g30	2026-12-17		
0x39e470	0x35a680	asrspi_GainSet: the same 10 calls in order (casrSetParam between critsec calls); moved: now after asrspi_Stop, no other candidate	apache-proto-check-g30	2026-12-17		
0x39e578	0x359970	intAcquisition: callers asrspi_Acquisition, asrspi_UswAcquisition at the same place; 6 of 8 paired calls common	apache-proto-check-g30	2026-12-17		
0x39e770	0x359b80	asrspi_Acquisition: caller ProcessAudio at the same place; the same 8 calls in order	apache-proto-check-g30	2026-12-17		
0x39e8e8	0x359cf0	asrspi_UswAcquisition: the same 8 calls in order	apache-proto-check-g30	2026-12-17		
0x39ea60	0x359e60	asrspi_EnableAGC: casrSetParam(handle, 11, 1) between the same critsec and error calls; the twin of DisableAGC told apart by the 1	apache-proto-check-g30	2026-12-17		
0x39eb70	0x359f68	asrspi_DisableAGC: casrSetParam(handle, 11, 0); the twin of EnableAGC told apart by the 0; same slot after EnableAGC	apache-proto-check-g30	2026-12-17		
0x39ec68	0x35a060	asrspi_ExportSessionData: caller ContextActivate at the same place; the same 17 calls in order	apache-proto-check-g30	2026-12-17		
0x39ee28	0x35a218	asrspi_ActivateSessionData: caller ContextActivate at the same place; the same 16 calls in order	apache-proto-check-g30	2026-12-17		
0x39f028	0x35a420	asrspi_GetLngVersion: calls FillLanguageVirtualTable, error 0x80040008, as on SOCOM 1; the twin of GetCtxVersion told apart by that call	apache-proto-check-g30	2026-12-17		
0x39f160	0x35a550	asrspi_GetCtxVersion: calls FillContextV2VirtualTable, error 0x80040009, as on SOCOM 1; the twin of GetLngVersion told apart by that call	apache-proto-check-g30	2026-12-17		
0x39f298	0x35a780	asrspi_GetVersion: caller gsapi_GetVersion at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x39f2f0	0x35a7d8	asrspi_GetState: callers ProcessAudio, gsapi_EngineStop at the same place	apache-proto-check-g30	2026-12-17		
0x39f338	0x35a820	asrspi_UswGetRecordingInfo: the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x39f548	0x35aa18	ASRSPICBAGC: address in the same table entry (6 of 6 neighbours paired)	apache-proto-check-g30	2026-12-17		
0x39f698	0x35ab78	CreateSecondPassInfo: caller CreateCtxInfo at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x39f998	0x35ad78	CreateExEvCtxInfo: caller UpdateExevStatus at the same place; the same 4 calls in order	apache-proto-check-g30	2026-12-17		
0x39fe28	0x35b0b8	CreateCtxInfo: caller casrActivateContext at the same place; the same 16 calls in order	apache-proto-check-g30	2026-12-17		
0x3a0c38	0x35bb88	CalcAccuracyCtxInfo: caller casrActivateContext at the same place	apache-proto-check-g30	2026-12-17		
0x3a0cf0	0x35bc38	CreateMenuMasks: callers CreateSecondPassContext, CreateSecondPassTreeContext, FillOut_Syntax_Statedict_And_Wordprops_ForChinese ... at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3a0df8	0x35cc48	Build_Tree_ForChinese: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a1560	0x35d208	Translate_Prons_Into_Items_And_Tones: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a1a58	0x35d680	SplitUp_Finals: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a1f08	0x35dae8	Swap_Finals: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a2368	0x35dee0	FillOut_Syntax_Statedict_And_Wordprops_ForChinese: caller CreateSecondPassContext_ForChinese at the same place; the same 8 calls in order	apache-proto-check-g30	2026-12-17		
0x3a2908	0x35e458	CreateSecondPassContext_ForChinese: caller casrDoNormalSecondPass at the same place; the same 38 calls in order	apache-proto-check-g30	2026-12-17		
0x3a3188	0x35ec38	Tone_Of_Final: no caller or call on either side; slot in the ForChinese block between Calculate_NbrOfStatesInDict_ForChinese and its creator, as on SOCOM 1	apache-proto-check-g30	2026-12-17		
0x3a31b0	0x35ec58	Calculate_NbrOfStatesInDict_ForChinese: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a32b0	0x35ed40	Calculate_NbrOfItemNodes_In_FinalSwappedTranslatedTree: caller CreateSecondPassContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a33e0	0x35bcf0	CreateSecondPassContext: unsure, confirmed: caller CreateSecondPassInfo at the same place; all 19 paired calls common; moved after the ForChinese block	apache-proto-check-g30	2026-12-17		
0x3a4420	0x35ee68	GetSecondPassInfo: callers CreateSecondPassTreeContext, casrCreateResult at the same place	apache-proto-check-g30	2026-12-17		
0x3a46a8	0x35f0f0	putWordInDict: caller CreateSecondPassTreeContext at the same place	apache-proto-check-g30	2026-12-17		
0x3a49a0	0x35f2e8	CreateSecondPassTreeContext: caller casrDoIsoWordSecondPass at the same place; the same 24 calls in order	apache-proto-check-g30	2026-12-17		
0x3a5b20	0x3602b8	AllocateNodeAndFreePrevious: caller AddFollowers at the same place; the same 4 calls in order	apache-proto-check-g30	2026-12-17		
0x3a5f68	0x3603d8	AddFollowers: caller intCreateCtxTree at the same place; 6 of 7 paired calls common	apache-proto-check-g30	2026-12-17		
0x3a6858	0x360b18	intCreateCtxTree: callers CreateActiveWordsCtxTree, CreateCtxTree, SetIsolatedWordDpActiveWords at the same place; the same 9 calls in order	apache-proto-check-g30	2026-12-17		
0x3a6fb8	0x3613a8	GetIsolatedWordDpActiveWords: caller casrGetActiveWords at the same place; 13 of 20 paired calls common	apache-proto-check-g30	2026-12-17		
0x3a7860	0x361cf8	SetIsolatedWordDpActiveWords: caller casrSetActiveWords at the same place; 8 of 16 paired calls common	apache-proto-check-g30	2026-12-17		
0x3a7da0	0x361050	_FreeTree: unsure, confirmed: the same recursive body (384 bytes on both sides); caller SetIsolatedWordDpActiveWords and FreeTree (0x3a7bd0)	apache-proto-check-g30	2026-12-17		
0x3a7f20	0x361e10	CalcNrNodes: caller CalcAccuracyCtxTree at the same place	apache-proto-check-g30	2026-12-17		
0x3a8038	0x362088	_CountWordsInTree: caller GetIsolatedWordDpActiveWords at the same place	apache-proto-check-g30	2026-12-17		
0x3a81c0	0x362218	_GetWordsInTree: caller GetIsolatedWordDpActiveWords at the same place	apache-proto-check-g30	2026-12-17		
0x3a82c0	0x3623d0	CreateActiveWordsCtxTree: the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3a8320	0x362430	Build_Tree_ForChinese_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a8ba8	0x362a38	Translate_Prons_Into_Items_And_Tones_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a8f18	0x362d70	SplitUp_Finals_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a93c8	0x3631d8	Swap_Finals_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3a97c8	0x363578	FillOut_Syntax_Statedict_And_Wordprops_ForChinese_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place; the same 8 calls in order	apache-proto-check-g30	2026-12-17		
0x3a9d48	0x3639e8	CreateSecondPassTreeContext_ForChinese: caller casrDoIsoWordSecondPass at the same place; 37 of 51 paired calls common	apache-proto-check-g30	2026-12-17		
0x3aa948	0x3646a0	Tone_Of_Final_TreeCtx: no caller or call on either side; slot in the TreeCtx block before Calculate_NbrOfStatesInDict_ForChinese_TreeCtx, as on SOCOM 1	apache-proto-check-g30	2026-12-17		
0x3aa970	0x3646c0	Calculate_NbrOfStatesInDict_ForChinese_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3aaa70	0x3647a8	Calculate_NbrOfItemNodes_In_FinalSwappedTranslatedTree_TreeCtx: caller CreateSecondPassTreeContext_ForChinese at the same place	apache-proto-check-g30	2026-12-17		
0x3c94e8	0x380088	QrDeleteCol: caller Smoothing at the same place; 6 of 8 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3c98d0	0x3803a0	mtxDeleteCol: no caller; slot after mtxAssociateAll (exact) and before mtxCompress, as on SOCOM 1; its twin imtxDeleteCol is the one Smoothing calls	apache-proto-check-g30	2026-12-17		
0x3c9950	0x380420	mtxCompress: caller Smoothing at the same place; 12 of 24 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3c9b08	0x3805c0	mtxMac: no caller or call on either side; slot between mtxCompress and mtxInit in an unbroken run of the matrix file	apache-proto-check-g30	2026-12-17		
0x3c9c30	0x3806e0	mtxInit: caller smtConstruct at the same place; the same 3 calls in order	apache-proto-check-g30	2026-12-17		
0x3c9cc8	0x380778	mtxInitCopy: caller smtConstruct at the same place; the same 3 calls in order	apache-proto-check-g30	2026-12-17		
0x3c9ef8	0x380968	imtxInit: caller smtConstruct at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3c9f80	0x3809f8	imtxDeleteCol: caller Smoothing at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3ca000	0x380a90	mtxFillX: caller Smoothing at the same place	apache-proto-check-g30	2026-12-17		
0x3ca088	0x380a78	mtxFillCopy: callers Smoothing, mtxInitCopy at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3ca0b0	0x380b18	QrPreMult: caller Smoothing at the same place	apache-proto-check-g30	2026-12-17		
0x3ca250	0x380c20	smtConstruct: caller InitAcne at the same place; the same 19 calls in order	apache-proto-check-g30	2026-12-17		
0x3ca450	0x380ea8	Smoothing: callers NormalizeAndEnQ, Reset at the same place; the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x3ca938	0x381228	SpecSubPutSession: caller ControlSpecSub at the same place; 5 of 11 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cab80	0x381388	SpecSubGetSession: caller ControlSpecSub at the same place; the same 5 calls in order	apache-proto-check-g30	2026-12-17		
0x3cac70	0x381478	SpectralSubtraction: caller ProcessSpecSub at the same place; 1 of 42 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cbe78	0x382440	ControlSpecSub: caller ConstructSpecSub at the same place; 4 of 6 paired calls common	apache-proto-check-g30	2026-12-17		
0x3cc0a0	0x382640	InitSpecSub: caller ConstructSpecSub at the same place; 15 of 19 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cc4f0	0x382a90	ProcessSpecSub: caller ConstructSpecSub at the same place; 6 of 8 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cc5c8	0x382b70	ChangeMike: caller TestChangeMike at the same place; the same 14 calls in order	apache-proto-check-g30	2026-12-17		
0x3cc8a0	0x382e40	TestChangeMike: caller ProcessVad at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3cca08	0x382f70	CheckForAbnormalConditions: caller ProcessVad at the same place; the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x3cd008	0x383588	VadFastTrackProcess: caller ProcessVad at the same place; 24 of 32 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cd760	0x383cc8	ProcessVad: caller ConstructVad at the same place; the same 5 calls in order	apache-proto-check-g30	2026-12-17		
0x3cd9c8	0x383e70	ControlVad: caller ConstructVad at the same place; 8 of 8 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cdd28	0x384178	InitVad: caller ConstructVad at the same place; the same 21 calls in order	apache-proto-check-g30	2026-12-17		
0x3ce1a0	0x384608	ConstructVad: address in the same table entry (6 of 6 neighbours paired); the same 6 calls in order	apache-proto-check-g30	2026-12-17		
0x3ce240	0x3846a8	LoadCodeBooks: caller ControlVq1500Process at the same place; the same 3 calls in order	apache-proto-check-g30	2026-12-17		
0x3ce3a0	0x384808	GetLabel: caller Vq1500Process at the same place	apache-proto-check-g30	2026-12-17		
0x3ce850	0x384a70	InitVq1500Process: caller ConstructVq at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3ce8a8	0x384ac8	FreeCodeBooks: caller LoadCodeBooks at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3ce8e8	0x384b08	ControlVq1500Process: caller ConstructVq at the same place; 4 of 4 paired calls common	apache-proto-check-g30	2026-12-17		
0x3ce970	0x384b88	Vq1500Process: qEnQueueOne and GetLabel; address loaded by ControlVq1500Process on both sides	apache-proto-check-g30	2026-12-17		
0x3cea08	0x3849f0	FreeVq1500: unsure, confirmed: heap_Free and tosBaseBlockDestruct; caller ControlVq1500Process; moved to the end of the Vq1500 file	apache-proto-check-g30	2026-12-17		
0x3cea48	0x384c20	WindowFlush: caller ProcessWindow at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3cee28	0x385008	ProcessWindow: caller ConstructWindow at the same place; the same 3 calls in order	apache-proto-check-g30	2026-12-17		
0x3cf338	0x385458	InitWindow: caller ConstructWindow at the same place; 10 of 17 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3cf6b0	0x385720	CombinerProcess: caller ConstructCombiner at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3cfaf0	0x385ae0	CombinerInit: caller ConstructCombiner at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3cfbf0	0x385c00	CombinerControl: caller ConstructCombiner at the same place; the same 4 calls in order	apache-proto-check-g30	2026-12-17		
0x3d0000	0x385dd0	LoadLanguage: caller ControlDistSilProcess at the same place; 21 of 21 paired calls common	apache-proto-check-g30	2026-12-17		
0x3d0610	0x386430	DistCalc: caller LoadLanguage at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3d0ed0	0x386858	DistCalc4Bit: callers ControlDistSilProcess, InitCalculateDistances, LoadLanguage at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3d1960	0x386cf8	FreeLanguage: caller ControlDistSilProcess at the same place; the same 14 calls in order	apache-proto-check-g30	2026-12-17		
0x3d1b88	0x386f40	FreeDistCalc: caller ControlDistSilProcess at the same place; the same 18 calls in order	apache-proto-check-g30	2026-12-17		
0x3d1db0	0x3871a0	InitDistSilProcess: caller ConstructDistCalc at the same place; 34 of 43 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d22c8	0x3876c8	NormCorrection: callers DistSilProcess, InitCalculateDistances at the same place; 10 of 12 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d24f0	0x387848	DistSilProcess: caller ControlDistSilProcess at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3d2720	0x387ac8	ControlDistSilProcess: caller ConstructDistCalc at the same place; 15 of 16 paired calls common	apache-proto-check-g30	2026-12-17		
0x3d2ef0	0x388488	InitCalculateDistances: caller ControlDistSilProcess at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3d3600	0x388990	ConstructDistCalc: address in the same table entry (6 of 6 neighbours paired); the same 6 calls in order	apache-proto-check-g30	2026-12-17		
0x3d36d0	0x388a60	CalculateDistance: no caller or call on either side; slot between GetDistanceOffset (exact) and CalculateDistance4Bit, as on SOCOM 1	apache-proto-check-g30	2026-12-17		
0x3d3800	0x388b90	CalculateDistance4Bit: caller ControlDistSilProcess at the same place	apache-proto-check-g30	2026-12-17		
0x3d39c0	0x388e60	ConstructGenderFilter: address in the same table entry (6 of 6 neighbours paired); the same 5 calls in order	apache-proto-check-g30	2026-12-17		
0x3d3a38	0x388d50	ProcessGenderFilter: unsure, confirmed: qEnQueueOne and memcpy; address loaded by ConstructGenderFilter on both sides; moved after it	apache-proto-check-g30	2026-12-17		
0x3d3c60	0x388fe0	ProcessLookAhead: caller ConstructLookAhead at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3d3e98	0x389218	ProcessMedian: caller ConstructMedian at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3d4160	0x389478	ControlMedian: caller ConstructMedian at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3d41d0	0x3894e8	InitMedian: caller ConstructMedian at the same place; the same 3 calls in order	apache-proto-check-g30	2026-12-17		
0x3d4298	0x3895a8	LogPitchProcessing: caller ProcessPitchCombiner at the same place	apache-proto-check-g30	2026-12-17		
0x3d4628	0x389930	NormE_Processing: caller ProcessPitchCombiner at the same place	apache-proto-check-g30	2026-12-17		
0x3d4740	0x389a48	FlushPitchCombiner: caller ProcessPitchCombiner at the same place; the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x3d4aa0	0x389d98	ProcessPitchCombiner: caller ConstructPitchCombiner at the same place; 10 of 12 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d4e60	0x38a188	PitchCombinerReset: caller ControlPitchCombiner at the same place	apache-proto-check-g30	2026-12-17		
0x3d5210	0x38a430	InitPitchCombiner: caller ConstructPitchCombiner at the same place; the same 12 calls in order	apache-proto-check-g30	2026-12-17		
0x3d5758	0x38aa90	spline2: caller Lin_2_Log at the same place; the same 6 calls in order	apache-proto-check-g30	2026-12-17		
0x3d5c18	0x38afa8	Lin_2_Log: caller ProcessSHS_VUV at the same place; 9 of 10 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d5fb0	0x38b340	SubHarmonicSummation_and_VUVDetermination: caller ProcessSHS_VUV at the same place; the same 2 calls in order	apache-proto-check-g30	2026-12-17		
0x3d6388	0x38b538	ProcessSHS_VUV: caller ConstructSHS_VUV at the same place; the same 26 calls in order	apache-proto-check-g30	2026-12-17		
0x3d6ac0	0x38bc40	CreateFreqWindow: caller InitSHS_VUV at the same place; 12 of 32 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d6d28	0x38bdb8	InitSHS_VUV: caller ConstructSHS_VUV at the same place; 34 of 44 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d71c8	0x38c288	SlidingHisto_NewItem: caller TriggerLR_FindSpeech at the same place; 0 of 3 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d72c8	0x38c390	SlidingHisto_Init: caller InitTriggerLR at the same place; the same 7 calls in order	apache-proto-check-g30	2026-12-17		
0x3d7468	0x38c580	SlidingHisto_LowerQuantile: caller TriggerLR_FindSpeech at the same place; 2 of 6 paired calls common; double-precision math became single (logf, expf, floorf ...)	apache-proto-check-g30	2026-12-17		
0x3d7570	0x38c668	SlidingHisto_Clear: slot after SlidingHisto_LowerQuantile, as on SOCOM 1; no SOCOM 1 caller, ControlTriggerLR calls it now	apache-proto-check-g30	2026-12-17		
0x3d75f0	0x38c528	SlidingHisto_Free: unsure, confirmed: two heap_Free; caller ControlTriggerLR on both sides; moved after SlidingHisto_Clear	apache-proto-check-g30	2026-12-17		
0x3d77b8	0x38c6e8	ProcessStationarity: caller ConstructStationarity at the same place; the same call	apache-proto-check-g30	2026-12-17		
0x3d7c88	0x38cac8	Subsampler_Process: caller Voicing_AddSignal at the same place	apache-proto-check-g30	2026-12-17		
0x3d7f38	0x38cc70	Subsampler_CheckImpulseResponse: caller Subsampler_Init at the same place; the same double-precision helpers, the loop no longer unrolled (9 calls against 26)	apache-proto-check-g30	2026-12-17		
0x3d80b0	0x38cf30	Subsampler_Init: caller InitVoicing at the same place; the same 11 calls in order	apache-proto-check-g30	2026-12-17		
0x3d84d0	0x38d260	Subsampler_Free: caller Voicing_Free at the same place; the same 5 calls in order	apache-proto-check-g30	2026-12-17		
0x3ca8b0	0x380e20	smtDestruct: corrected from FreeResourcesAcne; calls mtxDestruct x5, imtxDestruct, mtxDestruct, heap_Free in S1's order (through 0x3c9840, 0x3c9ea8); caller ControlAcne, which now inlines FreeResourcesAcne	apache-proto-check-g30	2026-12-17		
removed	0x37d5e0	FreeResourcesAcne: split from 0x3ca8b0 (that is smtDestruct); inlined into ControlAcne, which calls qQueueControl, heap_Free and smtDestruct at its place	apache-proto-check-g30	2026-12-17		
0x3c9840	0x37ffe8	mtxDestruct: corrected from new; equal body with imtxDestruct (twins), told apart by smtDestruct's call order (five, one imtxDestruct, one); placed after mtxConstruct now; S1 row is in list b	apache-proto-check-g30	2026-12-17		
0x3c9ea8	0x380038	imtxDestruct: corrected from new; the sixth call of smtDestruct on both sides; placed after imtxConstruct now; S1 row is in list b	apache-proto-check-g30	2026-12-17		
0x3d83f8	0x38d320	Subsampler_Reset: corrected from Voicing_Reset; the same clearing loops with every field offset +4; no call; callers InitVoicing (Voicing_Reset inlined there) and Voicing_Reset 0x3da948	apache-proto-check-g30	2026-12-17		
0x3da948	0x38ee80	Voicing_Reset: corrected from new (list b row); the same two clearing loops with offsets +4, tail call to Subsampler_Reset; caller ControlTriggerLR, which now inlines TriggerLR_Reset	apache-proto-check-g30	2026-12-17		
0x3a6db0	0x361ed8	CalcNrNodes10: corrected from CalcAccuracyCtxTree; recursive, takes the float in $f12, litodp x2, dpadd, dpmul, dpcmp, then CalcNrNodes in a loop as S1's CalcNrNodes10; caller 0x3a7b20	apache-proto-check-g30	2026-12-17		
0x3a7b20	0x3611d0	CalcAccuracyCtxTree: corrected from new; engine vtable call +0xa8 on +0x264, tree at +0x25c, result to unsigned + 135 as S1; caller casrActivateContext on both sides; its first tree level moved into CalcNrNodes10	apache-proto-check-g30	2026-12-17		
0x3a7bd0	0x361ca0	FreeTree: corrected from new; caller FreeCtxInfo at the same place; _FreeTree(+0x25c) inlined one level, the same +0x74/+0x25c relink and +0x438 free, two more buffers freed (+0x45c, +0x460)	apache-proto-check-g30	2026-12-17		
0x39b440	0x356cb0	CheckEngineHandle: corrected from new; the same engine-table test (base +0x80, 108-byte records, count +0x86); slot after StopListening on both sides; no caller	apache-proto-check-g30	2026-12-17		
0x39f488	0x356ec8	_engineFree: corrected from new; heap_Free(+0xd0 heap, a1) if a1 is set; now next to _engineMalloc and _engineCalloc; no caller on either side	apache-proto-check-g30	2026-12-17		
0x3a9c68	0x3648d0	FreeSecondPassContext_ForChinese_TreeCtx: corrected from new; the same seven heap_Free of +0x258, +0x254 and its fields +0x1c, +0x10, +0x18, +0x14, +0xc; S2 caller CreateSecondPassTreeContext_ForChinese	apache-proto-check-g30	2026-12-17		
0x39b4c0	new	gsapi: clears the engine table (140 bytes at 0x50c938) and a second buffer, sets the two halfwords before the table to 4 and 500; no caller	apache-proto-check-g30	2026-12-17		
0x39b518	new	gsapi: engine parameter query: the gsapi_EngineGetParam checks (0x80cc0001, 0x89, 0x83, 0x0c; 18 ids), id 9 read from the engine object, any other id through TranslateGsapiParamId2AsrSpiParamId's table and asrspi_GetParamList; no caller; not gsapi_EngineGetParam, which is 0x39a7f8	apache-proto-check-g30	2026-12-17		
0x3a5c58	new	ctx tree: helper split out of AddFollowers, grows two node arrays with heap_Realloc; caller AddFollowers	apache-proto-check-g30	2026-12-17		
0x3cfdd0	new	distances: walks the language's states (count +0x30, 192-byte records) and fills a table, with a separate path when the distance function at +0x68 is DistCalc4Bit; callers LoadLanguage and ControlDistSilProcess	apache-proto-check-g30	2026-12-17		
0x3d7650	new	TriggerLR session: returns 8 + 4 x the count at +0x104 (size of the block below); caller ControlTriggerLR	apache-proto-check-g30	2026-12-17		
0x3d7660	new	TriggerLR session: clears the histogram block +0xf0..+0x110, copies a saved table in (memcpy) and recounts it; caller ControlTriggerLR; pairs with 0x3d7778 as put/get	apache-proto-check-g30	2026-12-17		
removed	0x382400	FreeResourcesSpecSub: inlined; ControlSpecSub calls heap_Free twice at its place	apache-proto-check-g30	2026-12-17		
removed	0x3649a8	CalcWordConfidence: inlined into casrCreateResult (expf at its place, exp became expf)	apache-proto-check-g30	2026-12-17		
removed	0x3656f8	casrFreeResult: inlined; its four heap_Free calls stand at its place in all four callers (cbIsoWordRecognised, casrDoSpelling, cbTOSRecognised, cbDoSecondPassIfEnabled)	apache-proto-check-g30	2026-12-17		
```
