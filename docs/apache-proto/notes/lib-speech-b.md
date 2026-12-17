# Stage 2: the speech-recognition middleware, list b (2026-12-17)

List `(provider: speech middleware)` b from `python tools/release/compare.py --lane apache-proto`
at HEAD 1a9bf9a9: 185 uncertain rows (162 deviating `below-line`, 6 unsure, 2 exact
`identical-copy`, 7 new, 8 removed), 15 sampled deviating rows (11 of them also below the line)
and 97 exact rows. Checked by `apache-proto-check-g31`, who did not write the tool. "SOCOM 2" is
the prototype `s2_proto.elf` (the tool's "release"), "SOCOM 1" the release `SCUS_971.34` (the
tool's "prototype"); the symbols are SOCOM 1's.

The list covers the signal-processing and search core of the recogniser and its runtime layer:

- SOCOM 2 0x3b6e30..0x3c9480 (SOCOM 1 0x36eed0..0x380038): user-word scoring DPs, extra events,
  FFT, iso-word token DP, N-best DP and backtrace, pitch DP and window, stacker, undersampler,
  `Acne`, DCT lift, gender, mel bands;
- SOCOM 2 0x3d8598..0x3e0ac0 (SOCOM 1 0x38d3f0..0x394fa0): trigger and voicing, the context and
  language-data accessor tables, the queues, the `tos` block scheduler, `fastallo`, `critsec`,
  `safeh`, `osspi`, `rsrc` and `heap`;
- SOCOM 2 0x41f7c8..0x41fd38: the microphone glue (`openmic` .. `SidAdvanceBuffer`), exact rows
  and `SidInit` (0.973) only.

Every row of the list was checked, and every committed pair of these ranges was cross-checked
(below). The library carries no strings and no source-file names on either side, so the evidence
was, in this order: the call place inside an already paired caller (both images scanned for
`jal`/`j` and loaded code addresses, the caller's ordered calls aligned through the map); the
entry a function holds in the two static accessor tables (context table SOCOM 1 0x476a9c /
SOCOM 2 0x52ce5c, language-data table 0x476b3c / 0x52cefc, laid out word for word alike); the
ordered list of paired callees; version and float constants; the slot between paired neighbours;
the body. Ghidra was not needed. Scratch scripts are in the checker's folder under
`build/apache-proto/`.

## Checked rows

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x3b6e30 .. 0x3e0ac0, 162 rows | | deviating, below-line (16 of them slot-only) | all confirmed | each in the block: call places in paired callers, table entries, paired callees; see the line below |
| 0x3c8808 | 0x37f130 `LogAdd` | unsure 0.418 | confirmed, deviating | its place in `NormalizeAndEnQ`; the two inlined `HLnOnePlusExpHFloat` copies became calls |
| 0x3db398, 0x3db860 | `_langGetpCodeBook`, `_langGetpTransWord` | unsure 0.370, 0.361 | confirmed, deviating | language-data table entries +0xa0 and +0xa8 on both sides; 7 of 7 paired calls |
| 0x3dfe80 | 0x394518 `fastallo_Init` | unsure 0.211 | confirmed, deviating | first call of `tosInit` on both sides; same size, `memset` |
| 0x3db2d8 | 0x3901f0 `_langGetpErgodicPhenomes` | unsure 0.357 | **wrong**: is 0x3901c0 `_langGetpErgodicStates` | table entry +0x94 on both sides; the same address arithmetic (+0x88 * +0x8c, +0xcc, 224) |
| 0x3db308 | 0x390238 `_langGetpErgodicPenalty` | unsure 0.316 | **wrong**: is 0x3901f0 `_langGetpErgodicPhenomes` | table entry +0x98; the same arithmetic (+0x94, +0x98, 226) |
| 0x3db348 | - | new | **wrong**: is 0x390238 `_langGetpErgodicPenalty` | table entry +0x9c; the same fields (+0x88 .. +0xa0, +0xcc); slot before `_langGetpCodeBook` |
| - | 0x3901c0 `_langGetpErgodicStates` | removed | **wrong**: is 0x3db2d8 | above |
| 0x3c34c0, 0x3c38c8 | - | new | **wrong**: are 0x37a848 `Actual_DP`, 0x37aa78 `BackTracking` | called by `FlushPitchDP` and `ProcessPitchDP` at the two places where SOCOM 1 calls them, in the same order; slot after `IdleProcess`, before `PostDP` on both sides |
| - | 0x37a848, 0x37aa78 | removed | **wrong** | above |
| - | 0x37ffe8 `mtxDestruct`, 0x380038 `imtxDestruct` | removed | **wrong**: are 0x3c9840, 0x3c9ea8 | the same 80-byte body (flag +0x14, buffer +0xc, heap +0x50, two `heap_Free`); `smtDestruct`'s call sequence (mtx x5, imtx, mtx) is made by SOCOM 2 0x3ca8b0 with 0x3c9840 x5, 0x3c9ea8, 0x3c9840; now placed after `mtxConstruct` and `imtxConstruct` (list a's range) |
| 0x3df988 | 0x394010 `tosBaseBlockIdleProcess` | exact, identical-copy | confirmed | 8-byte twin of the other idle stubs; no caller; slot before `tosBaseBlockStopInputQueues` on both sides |
| 0x3e01b0 | 0x394818 `osspi_IsGoodStringPtr` | exact, identical-copy | confirmed | 16-byte twin; third of the three pointer checks after `IsGoodReadPtr` and `IsGoodWritePtr`, whose callers decide them |
| 0x3da948 | - | new | **wrong**: is 0x38ee80 `Voicing_Reset` | the same two clearing loops (halfword and word buffer) with every offset +4, and the tail call to `Subsampler_Reset` (SOCOM 2 0x3d83f8, list a); the list a checker found the same |
| 0x3b7d40, 0x3b93c8, 0x3be938 | - | new | confirmed new | see New and removed |
| - | 0x38dbb8 `TriggerLR_Reset`, 0x390d30 `qFreeElem`, 0x394828 `FreeRsrc` | removed | confirmed removed | inlined (see New and removed) |

Notes on some confirmed pairs that look odd in the sheet:

- `CalcAmplitudeSpec` (0.061): SOCOM 1 calls double `sqrt` 20 times (62 calls with the
  conversions), SOCOM 2 none; the loop skeleton is the same and it is still the only callee of
  `ProcessFFTMod` after `realfft`. It now returns the power; the caller takes `logf`.
- `ControlDpGenUw` and `ControlNBestDynProgProcess`: SOCOM 1's calls in order, with a reallocation
  part and two runs of seven `heap_Free` outlined into the new 0x3b7d40 and 0x3be938.
- `ControlTriggerLR`: `TriggerLR_Reset` is inlined at its call place (the same eight field
  clears, offsets +0x28 .. +0xb8), then `Voicing_Reset` (0x3da948) is called where the reset
  tail-called it.
- `_langGetpDimensionsOfToneConversionMatrix` (528 against 104 bytes): table entry +0xb8 on both
  sides; it now holds `_langGetpPhenUserWordTraining`'s body inline, and the three getters that
  called that one (`OffsetForFinals`, `ToneConversionMatrix`, `ExtraEventContext`) call it instead.
- The two `ScoreCompare` twins are told apart by the comparison they make (word against
  halfword) and the function that passes them to `qsort` (`GetNBest`, `FindBestBacktraces`).
- The three `*_GetVersion` functions have no caller; they return the same version words
  (0x80140183, 0x80060183, 0x800b0183).

Sampled rows at 0.70 and above (`ConstructExtraEventDp`, `ConstructStacker` 0.774 through their
constructor tables; `FlushPitchDP` 0.744 and `tosGetQueuePtr` 0.839 through their callers): all
confirmed. The 11 sampled rows below the line are among the 162 above.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line, unsure and identical-copy pairs are listed so that their flag is lifted;
the corrected pairs and the confirmed new and removed rows follow.

```tsv
0x3b6e30	0x36eed0	AllocateBacktrace: caller DynProgUserWords agrees; its call from ControlDpGenUw moved into the new 0x3b7d40 split out of it; 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b7000	0x36f0a8	InitViterbi: caller ControlDpGenUw agrees; the second call moved into the new 0x3b7d40 split out of it	apache-proto-check-g31	2026-12-17		
0x3b7248	0x36f288	InitDpGenUw: 1 of 1 SOCOM 1 call places agree (ConstructDpGenUw); 6 of 6 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b7368	0x36f398	SendResultUserWords: 1 of 1 SOCOM 1 call places agree (ConstructDpGenUw); 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b75c8	0x36f580	DynProgUserWords: 1 of 1 SOCOM 1 call places agree (DpGenUwProcess); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b7be8	0x36fc28	DpGenUwProcess: 1 of 1 SOCOM 1 call places agree (ControlDpGenUw); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b7e70	0x36fd78	ControlDpGenUw: caller ConstructDpGenUw; S1's calls in order, the reallocation part (3 heap_Free, AllocateBacktrace, heap_Alloc, InitViterbi) outlined into the new 0x3b7d40	apache-proto-check-g31	2026-12-17		
0x3b8168	0x370150	AllocateBacktrace: 3 of 3 SOCOM 1 call places agree (SendResultScoreUserWords, DynProgScoreUserWords, InitScoreUserWords); 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b8340	0x3702c0	InitViterbi: 1 of 1 SOCOM 1 call places agree (ControlDpScoreUw)	apache-proto-check-g31	2026-12-17		
0x3b8578	0x370498	SendResultScoreUserWords: 1 of 1 SOCOM 1 call places agree (ConstructDpScoreUw); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b8808	0x370730	DynProgScoreUserWords: 1 of 1 SOCOM 1 call places agree (DpScoreUwProcess); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b8ce8	0x370b88	DpScoreUwProcess: 1 of 1 SOCOM 1 call places agree (ControlDpScoreUw); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b8e18	0x370cb0	InitScoreUserWords: 1 of 1 SOCOM 1 call places agree (ControlDpScoreUw); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b8fb8	0x370e40	ControlDpScoreUw: 1 of 1 SOCOM 1 call places agree (ConstructDpScoreUw); 10 of 11 paired calls common (SOCOM 1 only: IdleDpScoreUwProcess; SOCOM 2 only: -)	apache-proto-check-g31	2026-12-17		
0x3b9250	0x3710c8	InitDpScoreUw: 1 of 1 SOCOM 1 call places agree (ConstructDpScoreUw); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b92f8	0x371168	MakeScoreUserWordsActiveDist: 1 of 1 SOCOM 1 call places agree (ConstructDpScoreUw); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b9428	0x371230	DynProgExtraEventsProcess: 1 of 1 SOCOM 1 call places agree (ProcessExtraEventDP)	apache-proto-check-g31	2026-12-17		
0x3b9968	0x3716a0	ProcessExtraEventDP: 2 of 2 SOCOM 1 call places agree (ControlExtraEventDP, ConstructExtraEventDp); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b99c0	0x3716f8	InitExtraEventDP: 1 of 1 SOCOM 1 call places agree (ConstructExtraEventDp); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3b9a00	0x371738	fht: 1 of 1 SOCOM 1 call places agree (realfft)	apache-proto-check-g31	2026-12-17		
0x3ba2c0	0x371fe8	realfft: 1 of 1 SOCOM 1 call places agree (ProcessFFTMod); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3ba480	0x372198	CalcAmplitudeSpec: only callee of ProcessFFTMod after realfft on both sides; same loop skeleton; the 62 double sqrt calls are gone (power instead of amplitude, float log in the caller)	apache-proto-check-g31	2026-12-17		
0x3ba890	0x3727b8	ProcessFFTMod: caller ConstructFFTMod; memcpy, memset, qEnQueueOne x2, realfft, CalcAmplitudeSpec, qEnQueue as S1; log became logf	apache-proto-check-g31	2026-12-17		
0x3baf18	0x372d40	InitFFTMod: 1 of 1 SOCOM 1 call places agree (ConstructFFTMod); 7 of 14 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3bb1c8	0x372fb0	ConstructFFTMod: stored in the matching function table (SOCOM 1 0x4748c4/474974, SOCOM 2 0x52acb4/52ad64); 6 of 6 neighbouring words paired; 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bb258	0x373040	ControlFFTMod: 1 of 1 SOCOM 1 call places agree (ConstructFFTMod); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bb2f0	0x3730d0	InitIsoWordTokenDpContext: 1 of 1 SOCOM 1 call places agree (ControlIsoWordTokenDp); 11 of 16 paired calls common (SOCOM 1 only: IsoWordTokenDpProcess; SOCOM 2 only: CalcNrNodes)	apache-proto-check-g31	2026-12-17		
0x3bb580	0x3732d0	FreeIsoWordTokenDp: 3 of 3 SOCOM 1 call places agree (ControlIsoWordTokenDp); 6 of 6 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bb6b0	0x373400	InitNewUtterance: 2 of 2 SOCOM 1 call places agree (InitIsoWordTokenDpContext, ControlIsoWordTokenDp); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bb888	0x3735d0	ExtendNodeWheel: 6 of 6 SOCOM 1 call places agree (InitIsoWordTokenDpContext, InitNewUtterance, FrameDPacoust); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bbb68	0x3738a8	RePruneToPho: 2 of 2 SOCOM 1 call places agree (FrameDPacoust); 32 of 32 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bc900	0x374250	FrameDPacoust: 1 of 1 SOCOM 1 call places agree (IsoWordTokenDpProcess); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bd230	0x374a60	ExpandGarbageArrays: 1 of 1 SOCOM 1 call places agree (IsoWordTokenDpProcess); 6 of 6 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bd338	0x374b68	IsoWordTokenDpProcess: 3 of 4 SOCOM 1 call places agree (InitIsoWordTokenDpContext, ControlIsoWordTokenDp, ConstructIsoWordTokenDp); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bd640	0x374e78	GetNBest: 1 of 1 SOCOM 1 call places agree (ControlIsoWordTokenDp); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bd880	0x374fe8	ControlIsoWordTokenDp: 1 of 1 SOCOM 1 call places agree (ConstructIsoWordTokenDp); 14 of 14 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bdbe8	0x375328	InitIsoWordTokenDpProcess: 1 of 1 SOCOM 1 call places agree (ConstructIsoWordTokenDp); 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bdcb0	0x3753f8	CalcNrNodes: 1 of 1 SOCOM 1 call places agree (InitIsoWordTokenDpContext)	apache-proto-check-g31	2026-12-17		
0x3bddd0	0x375528	ScoreCompare: comparison function GetNBest passes on both sides; 32/36 bytes, word compare as S1	apache-proto-check-g31	2026-12-17		
0x3bddf0	0x375550	CollectDummyMemory: 2 of 3 SOCOM 1 call places agree (InitViterbi, ControlNBestDynProgProcess); 2 of 3 paired calls common (SOCOM 1 only: -; SOCOM 2 only: CleanUpParBTProc)	apache-proto-check-g31	2026-12-17		
0x3bdfe0	0x375668	InitViterbi: 2 of 2 SOCOM 1 call places agree (ControlNBestDynProgProcess); 4 of 6 paired calls common (SOCOM 1 only: CleanUpParBTProc; SOCOM 2 only: fastallo_AllocateMemoryFromChunk)	apache-proto-check-g31	2026-12-17		
0x3be3a0	0x3759f0	InitNBestDynProgProcess: 1 of 1 SOCOM 1 call places agree (ConstructNBestDynProg); 7 of 7 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3be4b8	0x375ad8	InitDynprogContext: 1 of 1 SOCOM 1 call places agree (ControlNBestDynProgProcess); 9 of 9 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bea00	0x375d88	CleanUpParBTProc: 29 of 31 SOCOM 1 call places agree (CollectDummyMemory, DynProgAccNBestNoOptSil, DynProgAccNBestOptSil ...); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3beba8	0x375f08	PrunDynProg: 2 of 2 SOCOM 1 call places agree (DynProgAccNBestNoOptSil, DynProgAccNBestOptSil)	apache-proto-check-g31	2026-12-17		
0x3beda0	0x376100	DynProgAccNBestNoOptSil: 1 of 1 SOCOM 1 call places agree (InitDynprogContext); 24 of 24 paired calls common	apache-proto-check-g31	2026-12-17		
0x3bfee8	0x3772e0	DynProgAccNBestOptSil: 1 of 1 SOCOM 1 call places agree (InitDynprogContext); 34 of 34 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c1998	0x378f18	BacktraceWordsParBT: 2 of 2 SOCOM 1 call places agree (FindBestRecognised); 11 of 11 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c1ed0	0x379410	FindBestBacktraces: 1 of 1 SOCOM 1 call places agree (FindBestRecognised); 3 of 7 paired calls common (SOCOM 1 only: CollectDummyMemory; SOCOM 2 only: CleanUpParBTProc, ScoreCompare)	apache-proto-check-g31	2026-12-17		
0x3c2158	0x379590	FindBestRecognised: 1 of 1 SOCOM 1 call places agree (ControlNBestDynProgProcess); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c2320	0x379758	ExpandGarbageArrays: 1 of 1 SOCOM 1 call places agree (NBestDynProgProcess); 9 of 9 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c2468	0x379890	NBestDynProgProcess: 3 of 3 SOCOM 1 call places agree (InitDynprogContext, ControlNBestDynProgProcess, ConstructNBestDynProg); 6 of 6 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c2770	0x379bc8	ControlNBestDynProgProcess: caller ConstructNBestDynProg; S1's calls in order, the two runs of 7 heap_Free outlined into the new 0x3be938	apache-proto-check-g31	2026-12-17		
0x3c3408	0x37a798	ExtendBacktraceStack: 1 of 1 SOCOM 1 call places agree (InitViterbi); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c3488	0x37a810	ScoreCompare: comparison function FindBestBacktraces passes (S2); same halfword compare, 48 bytes; slot after ExtendBacktraceStack on both sides	apache-proto-check-g31	2026-12-17		
0x3c3d00	0x37afc0	PostDP: 1 of 1 SOCOM 1 call places agree (ProcessPitchDP); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c4250	0x37b2d8	ProcessPitchDP: 1 of 1 SOCOM 1 call places agree (ConstructPitchDP); 8 of 8 paired calls common (SOCOM 1 only: Actual_DP, BackTracking; SOCOM 2 only: NEW_3c34c0, NEW_3c38c8)	apache-proto-check-g31	2026-12-17		
0x3c4588	0x37b620	ControlPitchDP: 1 of 1 SOCOM 1 call places agree (ConstructPitchDP); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c4768	0x37b808	InitJumpFactors: 1 of 1 SOCOM 1 call places agree (InitPitchDP)	apache-proto-check-g31	2026-12-17		
0x3c4d00	0x37bb60	InitPitchDP: 1 of 1 SOCOM 1 call places agree (ConstructPitchDP); 18 of 29 paired calls common (SOCOM 1 only: _tosErrorLog, dpdiv, dpmul, dptofp, dptoul; SOCOM 2 only: NEW_1a8ed8, logf)	apache-proto-check-g31	2026-12-17		
0x3c5108	0x37bf88	CreateWindow: 1 of 1 SOCOM 1 call places agree (InitPitchWindow); 19 of 24 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3c5338	0x37c1b8	InitPitchWindow: 1 of 1 SOCOM 1 call places agree (ConstructPitchWindow); 14 of 17 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3c5570	0x37c408	ProcessPitchWindow: 1 of 1 SOCOM 1 call places agree (ConstructPitchWindow); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c56a8	0x37c548	ControlPitchWindow: 1 of 1 SOCOM 1 call places agree (ConstructPitchWindow); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c5950	0x37c7e0	ProcessStacker: 1 of 1 SOCOM 1 call places agree (ConstructStacker); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c5a50	0x37c8e0	ControlStacker: 1 of 1 SOCOM 1 call places agree (ConstructStacker); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c5b78	0x37c9f8	ProcessUndersampler: 1 of 1 SOCOM 1 call places agree (ConstructUndersampler); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c5cd0	0x37caf0	InitUndersampler: 1 of 1 SOCOM 1 call places agree (ConstructUndersampler); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c5e98	0x37ccb8	NormalizeAndEnQ: 6 of 6 SOCOM 1 call places agree (ProcessAcne); 10 of 14 paired calls common (SOCOM 1 only: HLnOnePlusExpHFloat; SOCOM 2 only: -)	apache-proto-check-g31	2026-12-17		
0x3c6030	0x37cf18	ProcessAcne: 1 of 1 SOCOM 1 call places agree (ConstructAcne); 13 of 13 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c6958	0x37d8b0	InitAcne: 1 of 1 SOCOM 1 call places agree (ConstructAcne); 13 of 13 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c6be8	0x37db40	InitDCTLift: 1 of 1 SOCOM 1 call places agree (ConstructDCTLift); 19 of 24 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3c6f38	0x37de78	ProcessDCTLift: 1 of 1 SOCOM 1 call places agree (ConstructDCTLift); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c7108	0x37df88	ControlDCTLift: 1 of 1 SOCOM 1 call places agree (ConstructDCTLift); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c7158	0x37dfd8	ControlGender: 1 of 1 SOCOM 1 call places agree (ConstructGender); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c76e8	0x37e490	GenderDataCompute: all 3 call places in ProcessGender agree; the double sqrt call is gone	apache-proto-check-g31	2026-12-17		
0x3c7c30	0x37e758	GenderSelection: 3 of 3 SOCOM 1 call places agree (ProcessGender); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c7f10	0x37e908	InitGender: 1 of 1 SOCOM 1 call places agree (ConstructGender); 10 of 10 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c8148	0x37eb40	ProcessGender: 1 of 1 SOCOM 1 call places agree (ConstructGender); 15 of 15 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c8728	0x37f398	HLnOnePlusExpHFloat: caller NormalizeAndEnQ agrees (2 of S1's 6 inlined copies remain calls); also called by LogAdd now	apache-proto-check-g31	2026-12-17		
0x3c8808	0x37f130	LogAdd: call place in NormalizeAndEnQ agrees; its two inlined HLnOnePlusExpHFloat copies became calls	apache-proto-check-g31	2026-12-17		
0x3c8918	0x37f470	MelInitBands: 1 of 1 SOCOM 1 call places agree (ControlMel); 46 of 60 paired calls common (SOCOM 1 only: dpadd, dpmul, dpsub, fptodp, heap_Free; SOCOM 2 only: NEW_1a8ed8, logf)	apache-proto-check-g31	2026-12-17		
0x3c9160	0x37fd30	ProcessMel: 1 of 1 SOCOM 1 call places agree (ConstructMel); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c9310	0x37fe20	ControlMel: 1 of 1 SOCOM 1 call places agree (ConstructMel); 10 of 10 paired calls common	apache-proto-check-g31	2026-12-17		
0x3c9480	0x37ff80	InitMel: 1 of 1 SOCOM 1 call places agree (ConstructMel); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3d8598	0x38d3f0	TriggerLR_FindSpeech: 1 of 1 SOCOM 1 call places agree (ProcessTriggerLR); 11 of 11 paired calls common	apache-proto-check-g31	2026-12-17		
0x3d8bc8	0x38da30	ProcessTriggerLR: 1 of 1 SOCOM 1 call places agree (ConstructTriggerLR); 6 of 7 paired calls common (SOCOM 1 only: -; SOCOM 2 only: _tosControl)	apache-proto-check-g31	2026-12-17		
0x3d8d58	0x38dbe0	ControlTriggerLR: caller ConstructTriggerLR; S1's TriggerLR_Reset inlined at the same place (the same 8 field clears), then a call to Voicing_Reset (0x3da948) where the reset tail-called it	apache-proto-check-g31	2026-12-17		
0x3d9180	0x38def8	InitTriggerLR: 1 of 1 SOCOM 1 call places agree (ConstructTriggerLR); 24 of 32 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3d95a0	0x38e338	Voicing_GetMaxVoicing: all 3 call places in TriggerLR_FindSpeech agree; double exp/log became expf/logf	apache-proto-check-g31	2026-12-17		
0x3d9fe8	0x38ef18	InitVoicing: 1 of 1 SOCOM 1 call places agree (InitTriggerLR); 12 of 19 paired calls common (the rest double-precision math calls, now single-precision)	apache-proto-check-g31	2026-12-17		
0x3da348	0x38f1f8	Voicing_MaintainNoiseEner: call place in TriggerLR_FindSpeech agrees; log became logf	apache-proto-check-g31	2026-12-17		
0x3da660	0x38f518	Voicing_AddSignal: 1 of 1 SOCOM 1 call places agree (ProcessTriggerLR); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3da9f0	0x38f190	Voicing_Free: 1 of 1 SOCOM 1 call places agree (ControlTriggerLR); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dac60	0x38f9e0	_contextGetpBeginOfWords: entry +0x40 of the context function table on both sides (SOCOM 1 0x476adc, SOCOM 2 0x52ce9c)	apache-proto-check-g31	2026-12-17		
0x3dac88	0x38fa08	_contextGetpWordProp: entry +0x44 of the context function table on both sides (SOCOM 1 0x476ae0, SOCOM 2 0x52cea0)	apache-proto-check-g31	2026-12-17		
0x3dacc0	0x38fa48	_contextGetpSyntax: entry +0x48 of the context function table on both sides (SOCOM 1 0x476ae4, SOCOM 2 0x52cea4)	apache-proto-check-g31	2026-12-17		
0x3dad10	0x390978	_langGetpDimensionsOfToneConversionMatrix: entry +0xb8 of the language-data function table on both sides (SOCOM 1 0x476bf4, SOCOM 2 0x52cfb4); now holds _langGetpPhenUserWordTraining's body inline	apache-proto-check-g31	2026-12-17		
0x3db008	0x38fec8	_cdbGetCodeBookSize: entry +0xd8 of the language-data function table on both sides (SOCOM 1 0x476c14, SOCOM 2 0x52cfd4); 36 of 39 SOCOM 1 call places agree (_langGetpPhenUserWordTraining, _langGetpCodeBook, _langGetpSpeechUnit ...)	apache-proto-check-g31	2026-12-17		
0x3db088	0x38ff60	_transwGetSize: entry +0xf8 of the language-data function table on both sides (SOCOM 1 0x476c34, SOCOM 2 0x52cff4); 1 of 1 SOCOM 1 call places agree (_langGetpPhenUserWordTraining)	apache-proto-check-g31	2026-12-17		
0x3db2c0	0x3901a8	_langGetpGastone: entry +0x88 of the language-data function table on both sides (SOCOM 1 0x476bc4, SOCOM 2 0x52cf84)	apache-proto-check-g31	2026-12-17		
0x3db398	0x390298	_langGetpCodeBook: entry +0xa0 of the language-data function table on both sides (SOCOM 1 0x476bdc, SOCOM 2 0x52cf9c); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3db520	0x390430	_langGetpSpeechUnit: entry +0xa4 of the language-data function table on both sides (SOCOM 1 0x476be0, SOCOM 2 0x52cfa0); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3db6b8	0x3905d8	_langGetSizeSpeechUnits: entry +0xac of the language-data function table on both sides (SOCOM 1 0x476be8, SOCOM 2 0x52cfa8); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3db860	0x390798	_langGetpTransWord: entry +0xa8 of the language-data function table on both sides (SOCOM 1 0x476be4, SOCOM 2 0x52cfa4); 7 of 7 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dba28	0x38fa98	_langGetpPhenUserWordTraining: entry +0xb4 of the language-data function table on both sides (SOCOM 1 0x476bf0, SOCOM 2 0x52cfb0); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dbc00	0x3909e0	_langGetpOffsetForFinals: entry +0xbc of the language-data function table on both sides (SOCOM 1 0x476bf8, SOCOM 2 0x52cfb8); 0 of 2 paired calls common (SOCOM 1 only: _cdbGetCodeBookSize, _langGetpPhenUserWordTraining; SOCOM 2 only: _langGetpDimensionsOfToneConversionMatrix)	apache-proto-check-g31	2026-12-17		
0x3dbc20	0x390a50	_langGetpToneConversionMatrix: entry +0xc0 of the language-data function table on both sides (SOCOM 1 0x476bfc, SOCOM 2 0x52cfbc); 0 of 2 paired calls common (SOCOM 1 only: _cdbGetCodeBookSize, _langGetpPhenUserWordTraining; SOCOM 2 only: _langGetpDimensionsOfToneConversionMatrix)	apache-proto-check-g31	2026-12-17		
0x3dbc40	0x38fc88	_langGetpExtraEventContext: entry +0xc4 of the language-data function table on both sides (SOCOM 1 0x476c00, SOCOM 2 0x52cfc0); 0 of 6 paired calls common (SOCOM 1 only: _cdbGetCodeBookSize, _langGetpPhenUserWordTraining; SOCOM 2 only: _langGetpDimensionsOfToneConversionMatrix)	apache-proto-check-g31	2026-12-17		
0x3dbd18	0x390b00	_cdbGetpIndexInSecCdb: entry +0xe8 of the language-data function table on both sides (SOCOM 1 0x476c24, SOCOM 2 0x52cfe4)	apache-proto-check-g31	2026-12-17		
0x3dbd38	0x390b20	_cdbGetpSecondCdb: entry +0xec of the language-data function table on both sides (SOCOM 1 0x476c28, SOCOM 2 0x52cfe8)	apache-proto-check-g31	2026-12-17		
0x3dbd68	0x390b50	_cdbGetpProbMatrix: entry +0xf0 of the language-data function table on both sides (SOCOM 1 0x476c2c, SOCOM 2 0x52cfec)	apache-proto-check-g31	2026-12-17		
0x3dbda8	0x390b90	_cdbGetpSmoothMatrix: entry +0xf4 of the language-data function table on both sides (SOCOM 1 0x476c30, SOCOM 2 0x52cff0)	apache-proto-check-g31	2026-12-17		
0x3dbec0	0x390cb8	_exevGetpBeginOfWords: entry +0x12c of the language-data function table on both sides (SOCOM 1 0x476c68, SOCOM 2 0x52d028)	apache-proto-check-g31	2026-12-17		
0x3dbf38	0x390d78	qQueueControl: 29 of 30 SOCOM 1 call places agree (casrEnableLabelInQueue, ControlIsoWordTokenDp, ControlNBestDynProgProcess ...); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dc2f8	0x391118	qQueueInit: 2 of 2 SOCOM 1 call places agree (ConstructQueue, tosInit); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dc3f0	0x391220	qUpdateReadPtrsAndIncNbrOfEnqueues: 2 of 2 SOCOM 1 call places agree (qEnQueue, qEnQueueOne); 0 of 3 paired calls common (SOCOM 1 only: qFreeElem; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3dc710	0x391388	qFreeUnusedElemements: 12 of 12 SOCOM 1 call places agree (casrReadLabelInQueue, NormalizeAndEnQ, qDeQueue ...); 0 of 1 paired calls common (SOCOM 1 only: qFreeElem; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3dcb78	0x3916f0	qQueueConstruct: 3 of 3 SOCOM 1 call places agree (InitAcne, ConstructQueue, ConstructArchitecture); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dcbf8	0x391770	qQueueInitEx: 1 of 1 SOCOM 1 call places agree (InitAcne); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dcd08	0x391888	qQueueReDimension: 2 of 2 SOCOM 1 call places agree (ResizeQueues); 1 of 2 paired calls common (SOCOM 1 only: qFreeElem; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3dcdc8	0x391910	qEnQueue: 3 of 4 SOCOM 1 call places agree (casrAcquisition, SendPartOfLabelsToEngine, ProcessFFTMod); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dcf38	0x391a80	qDeQueue: no caller on either side; slot between qEnQueue and qEnQueueOne; memcpy then qFreeUnusedElemements as S1	apache-proto-check-g31	2026-12-17		
0x3dd108	0x391be8	qEnQueueOne: 42 of 42 SOCOM 1 call places agree (casrAcquisition, ProcessDelayBlock, DpGenUwProcess ...); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dd200	0x391cf0	qDeQueueOne: 4 of 4 SOCOM 1 call places agree (casrReadLabelInQueue, NormalizeAndEnQ, ResizeQueues ...)	apache-proto-check-g31	2026-12-17		
0x3dd248	0x391d38	qQueueReset: 6 of 6 SOCOM 1 call places agree (ControlDpGenUw, ControlDpScoreUw, Reset ...); 0 of 1 paired calls common (SOCOM 1 only: qFreeElem; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3dd320	0x391dd8	qQueueJumpBack: 1 of 1 SOCOM 1 call places agree (qQueueControl); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dd428	0x391eb8	qQueueJumpBackOne: 1 of 1 SOCOM 1 call places agree (qQueueControl)	apache-proto-check-g31	2026-12-17		
0x3dd530	0x391f98	qCheckDeQueueOne: 2 of 2 SOCOM 1 call places agree (tosRun); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dd6e0	0x392148	SetAndControlQSizes: its place in tosInit agrees (fastallo_Init, ConstructArchitecture, it, qQueueInit, fastallo_Terminate)	apache-proto-check-g31	2026-12-17		
0x3ddac8	0x392280	ConstructBlock: 1 of 1 SOCOM 1 call places agree (tosCallControlFunc); 5 of 6 paired calls common (SOCOM 1 only: -; SOCOM 2 only: qQueueControl)	apache-proto-check-g31	2026-12-17		
0x3dddc8	0x392558	ConstructQueue: 1 of 1 SOCOM 1 call places agree (tosCallControlFunc); 6 of 7 paired calls common (SOCOM 1 only: heap_Free; SOCOM 2 only: qQueueControl)	apache-proto-check-g31	2026-12-17		
0x3de130	0x3928b8	DestructQueue: 1 of 1 SOCOM 1 call places agree (qQueueControl); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3de350	0x392ae0	ConstructArchitecture: 1 of 1 SOCOM 1 call places agree (tosInit); 9 of 10 paired calls common (SOCOM 1 only: -; SOCOM 2 only: qQueueControl)	apache-proto-check-g31	2026-12-17		
0x3de8e8	0x393048	DestructArchitecture: 1 of 1 SOCOM 1 call places agree (tosDestruct); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dea08	0x393168	tosCallControlFunc: 2 of 2 SOCOM 1 call places agree (_tosControl); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3debf8	0x393350	tosRun: 4 of 4 SOCOM 1 call places agree (casrAcquisition, SendLabelsToEngine, SendPartOfLabelsToEngine ...); 10 of 16 paired calls common (SOCOM 1 only: -; SOCOM 2 only: qFreeUnusedElemements)	apache-proto-check-g31	2026-12-17		
0x3def28	0x3935d8	_tosControl: 133 of 133 SOCOM 1 call places agree (SetIsolatedWordDpActiveWords, casrCreateResult, cbIsoWordRecognised ...); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df150	0x3939a8	tosBaseBlockControl: 1 of 1 SOCOM 1 call places agree (tosCallControlFunc); 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df3e8	0x393c38	tosInit: 1 of 1 SOCOM 1 call places agree (casrOpen); 5 of 5 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df5a8	0x393e00	tosDestruct: 1 of 1 SOCOM 1 call places agree (casrClose); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df5f0	0x393e38	_tosErrorLog: 112 of 115 SOCOM 1 call places agree (CreateCtxInfo, GetIsolatedWordDpActiveWords, SetIsolatedWordDpActiveWords ...)	apache-proto-check-g31	2026-12-17		
0x3df648	0x393e90	_tosWarningLog: 4 of 4 SOCOM 1 call places agree (DoUserWordTraining, cbUtteranceAccepted, cbLastUtteranceAccepted)	apache-proto-check-g31	2026-12-17		
0x3df6a0	0x393ee8	tosBaseBlockConstruct: 28 of 28 SOCOM 1 call places agree (ConstructDelayBlock, ConstructDpGenUw, ConstructDpScoreUw ...); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df7b8	0x3937e0	tosBaseBlockDestruct: 28 of 28 SOCOM 1 call places agree (ControlDelayBlock, ControlDpGenUw, ControlDpScoreUw ...); 8 of 8 paired calls common	apache-proto-check-g31	2026-12-17		
0x3df988	0x394010	tosBaseBlockIdleProcess: identical-copy: twins of equal code (8 bytes); no caller; slot between tosBaseBlockDestruct/Construct and tosBaseBlockStopInputQueues on both sides	apache-proto-check-g31	2026-12-17		
0x3df990	0x394018	tosBaseBlockStopInputQueues: no caller on either side; slot after tosBaseBlockIdleProcess; same size, qQueueControl loop	apache-proto-check-g31	2026-12-17		
0x3dfa18	0x3940a0	tosBaseBlockDisableInputQueues: 1 of 2 SOCOM 1 call places agree (ControlTriggerLR); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dfab0	0x394138	tosBaseBlockStartInputQueues: 1 of 1 SOCOM 1 call places agree (ControlTriggerLR); 1 of 1 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dfb68	0x3941f0	_tosGetProfileU32: 134 of 134 SOCOM 1 call places agree (InitDelayBlock, InitDpGenUw, InitDpScoreUw ...)	apache-proto-check-g31	2026-12-17		
0x3dfd68	0x394568	fastallo_AllocateMemoryFromChunk: 52 of 52 SOCOM 1 call places agree (AllocateNodeAndFreePrevious, intCreateCtxTree, InitNewUtterance ...); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3dfe80	0x394518	fastallo_Init: its place in tosInit agrees (first call); same size, memset	apache-proto-check-g31	2026-12-17		
0x3e0018	0x394680	critsec_GetVersion: no caller; returns the same version word 0x80140183	apache-proto-check-g31	2026-12-17		
0x3e0038	0x3946a0	critsec_ObjOpen: no caller; heap_Alloc and the same version words 0x80140183/0x80140186	apache-proto-check-g31	2026-12-17		
0x3e00d8	0x394740	safeh_HandleCheck: 2 of 2 SOCOM 1 call places agree (rsrc_Close, InitRsrcFunction); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3e0170	0x3947d8	osspi_SpiGetVersion: no caller; returns the same version word 0x80060183	apache-proto-check-g31	2026-12-17		
0x3e01b0	0x394818	osspi_IsGoodStringPtr: identical-copy: twins of equal code (16 bytes); third of the three pointer checks after IsGoodReadPtr and IsGoodWritePtr (both decided by callers) on both sides	apache-proto-check-g31	2026-12-17		
0x3e01c0	0x394848	rsrc_Open: 1 of 1 SOCOM 1 call places agree (gsapi_Init); 2 of 3 paired calls common (SOCOM 1 only: FreeRsrc; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3e02a8	0x394928	rsrc_Close: 1 of 1 SOCOM 1 call places agree (gsapi_Close); 2 of 3 paired calls common (SOCOM 1 only: FreeRsrc; SOCOM 2 only: heap_Free)	apache-proto-check-g31	2026-12-17		
0x3e0390	0x3949f0	InitRsrcFunction: 1 of 1 SOCOM 1 call places agree (asrspi_OpenEngine); 2 of 2 paired calls common	apache-proto-check-g31	2026-12-17		
0x3e0450	0x394d38	heap_Realloc: 4 of 6 SOCOM 1 call places agree (CreateWordIdList, AddFollowers, fastallo_AllocateMemoryFromChunk); 2 of 5 paired calls common (SOCOM 1 only: -; SOCOM 2 only: SearchFor, malloc, realloc)	apache-proto-check-g31	2026-12-17		
0x3e05f8	0x394b78	heap_Alloc: 154 of 160 SOCOM 1 call places agree (asrspi_cbResult, ContextActivate, ExtAudioInit ...); 2 of 3 paired calls common (SOCOM 1 only: -; SOCOM 2 only: malloc)	apache-proto-check-g31	2026-12-17		
0x3e06f8	0x394c50	heap_Calloc: 90 of 90 SOCOM 1 call places agree (ContextSetParam, gsapi_Init, WrdCreateWordList ...); 2 of 3 paired calls common (SOCOM 1 only: -; SOCOM 2 only: calloc)	apache-proto-check-g31	2026-12-17		
0x3e0810	0x394aa8	heap_Free: 338 of 361 SOCOM 1 call places agree (asrspi_cbResult, ContextActivate, ContextSetGcdData ...); 2 of 3 paired calls common (SOCOM 1 only: -; SOCOM 2 only: free)	apache-proto-check-g31	2026-12-17		
0x3e0978	0x394e68	heap_GetVersion: no caller; the same version word 0x800b0183; the heap version it stores went from 0x01000000 to 0x01000001	apache-proto-check-g31	2026-12-17		
0x3e09a0	0x394e88	heap_Open: 1 of 1 SOCOM 1 call places agree (gsapi_Init); 4 of 4 paired calls common	apache-proto-check-g31	2026-12-17		
0x3e0a68	0x394f40	heap_Close: 1 of 1 SOCOM 1 call places agree (gsapi_Close); 3 of 3 paired calls common	apache-proto-check-g31	2026-12-17		
0x3e0ac0	0x394fa0	SearchFor: callers heap_Alloc, heap_Calloc, heap_Free, heap_Realloc on both sides	apache-proto-check-g31	2026-12-17		
0x3db2d8	0x3901c0	_langGetpErgodicStates: entry +0x94 of the language-data function table on both sides (SOCOM 1 0x476bd0, SOCOM 2 0x52cf90); the same address arithmetic (+0x88*+0x8c, +0xcc, 224); the tool paired it one place off	apache-proto-check-g31	2026-12-17		
0x3db308	0x3901f0	_langGetpErgodicPhenomes: entry +0x98 of the language-data function table (SOCOM 1 0x476bd4, SOCOM 2 0x52cf94); the same arithmetic (+0x94, +0x98, 226); the tool paired it one place off	apache-proto-check-g31	2026-12-17		
0x3db348	0x390238	_langGetpErgodicPenalty: entry +0x9c of the language-data function table (SOCOM 1 0x476bd8, SOCOM 2 0x52cf98); same fields +0x88..+0xa0, +0xcc; slot before _langGetpCodeBook	apache-proto-check-g31	2026-12-17		
0x3c34c0	0x37a848	Actual_DP: called by FlushPitchDP and ProcessPitchDP at its places on both sides; slot after IdleProcess, before BackTracking	apache-proto-check-g31	2026-12-17		
0x3c38c8	0x37aa78	BackTracking: called by FlushPitchDP and ProcessPitchDP right after Actual_DP on both sides; slot before PostDP	apache-proto-check-g31	2026-12-17		
0x3c9840	0x37ffe8	mtxDestruct: same body (two heap_Free, flag +0x14, +0xc, +0x50); calls 1-5 and 7 of smtDestruct (SOCOM 2 0x3ca8b0); now placed after mtxConstruct	apache-proto-check-g31	2026-12-17		
0x3c9ea8	0x380038	imtxDestruct: same body; call 6 of smtDestruct (SOCOM 2 0x3ca8b0), as in SOCOM 1; now placed after imtxConstruct	apache-proto-check-g31	2026-12-17		
0x3da948	0x38ee80	Voicing_Reset: the same two clearing loops (halfword buffer, word buffer) with every offset +4 and the tail call to Subsampler_Reset (SOCOM 2 0x3d83f8, list a); called where ControlTriggerLR inlines TriggerLR_Reset (SOCOM 1 reached it through that tail call); agrees with list a's note	apache-proto-check-g31	2026-12-17		
0x3b7d40	new	split out of ControlDpGenUw (only caller): frees three buffers, AllocateBacktrace, heap_Alloc, InitViterbi (SOCOM 1 has this inline)	apache-proto-check-g31	2026-12-17		
0x3b93c8	new	no caller: walks an array of 12-byte entries (count +0x46, base +0x30) and each entry's list at +4, counting	apache-proto-check-g31	2026-12-17		
0x3be938	new	split out of ControlNBestDynProgProcess (only caller, two calls): frees seven buffers (SOCOM 1 has them inline)	apache-proto-check-g31	2026-12-17		
removed	0x38dbb8	TriggerLR_Reset: inlined into ControlTriggerLR (the same eight field clears at the call place, then a call to Voicing_Reset 0x3da948 in place of its tail call)	apache-proto-check-g31	2026-12-17		
removed	0x390d30	qFreeElem: inlined; its four callers call heap_Free directly	apache-proto-check-g31	2026-12-17		
removed	0x394828	FreeRsrc: inlined; rsrc_Open and rsrc_Close call heap_Free directly	apache-proto-check-g31	2026-12-17		
```

## New and removed

New in this list (no name: no string and no public interface names them):

| SOCOM 2 | what it does |
|---|---|
| 0x3b7d40 | split out of `ControlDpGenUw` (its only caller): frees three buffers, `AllocateBacktrace`, `heap_Alloc`, `InitViterbi` |
| 0x3be938 | split out of `ControlNBestDynProgProcess` (two calls): frees seven buffers |
| 0x3b93c8 | no caller: walks an array of 12-byte entries (count +0x46, base +0x30) and each entry's list at +4, counting; dead code |

Removed: `TriggerLR_Reset` (inlined into `ControlTriggerLR`, which now calls `Voicing_Reset`
itself), `qFreeElem` (its four callers call `heap_Free` directly), `FreeRsrc` (`rsrc_Open`
and `rsrc_Close` call `heap_Free` directly).

## Findings

- **Version.** The same library generation, rebuilt. The language-data format string
  (`Version: LANGDATA.FLOAT Version RLS_LANGDATA.FLOAT_2.00.05`), both accessor tables' headers
  and layouts, and the `critsec`, `osspi` and `heap` version words are equal on both sides; only
  the heap module's stored version moved from 0x01000000 to 0x01000001.
- **Single-precision math.** Every double-precision call of SOCOM 1 (`fptodp`, `dpmul`, `log`,
  `exp`, `cos`, `sin`, `sqrt`, `floor`, `ceil`, `pow`) is a float call in SOCOM 2 (`logf`,
  `expf`, `cosf`, `sinf`, `floorf`, `ceilf`, `powf` 0x1a8ed8) or gone. With the newer compiler's
  extra `nop` this is why nearly every pair falls below the line.
- **No object added or dropped** in these ranges. The objects keep their order; inside them a few
  functions moved (`mtxDestruct`/`imtxDestruct` after their constructors, `Voicing_Free`,
  `tosBaseBlockDestruct`, `fastallo_Init`, `fastallo_Terminate`, `heap_Free`/`heap_Realloc`,
  `LogAdd`, three `_lang*` getters, and `Voicing_Reset` after `Voicing_AddSignal`), three small
  helpers were inlined and two pieces of code outlined (above).
- The `heap_*` functions also call the C library allocator (`malloc`, `calloc`, `free`,
  `realloc`) directly in SOCOM 2.

## The line (0.70)

Every below-line pair of the list was checked (162), and every committed pair of the list's
ranges was cross-checked (below).

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 61 | 61 | 0 |
| 0.30 to 0.50 | 56 | 56 | 0 |
| 0.50 to 0.70 | 45 | 45 | 0 |
| 0.70 and above, sampled | 4 | 4 | 0 |
| 0.70 and above, all 34 (cross-check) | 34 | 34 | 0 |

The tool's unsure rows (no `below-line` flag): 6, of which 1 below 0.30 (right) and 5 from 0.30
to 0.50 (3 right, 2 wrong: the ergodic getters, one place off).

For this library the line separates nothing: identity never was in doubt for a below-line pair;
the plain similarity falls with the double-to-float change and register renaming, while the
operation similarity of 147 of the 162 stays at 0.50 to 0.96 (median 0.75).

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 97 | 97 (2 `identical-copy` checked; 71 by the tables that hold them, the rest by callers) | 0 |
| deviating | 196 | 196 | 0 |
| unsure | 6 | 4 | 2 (one place off) |
| new | 7 | 3 | 4 (`Actual_DP`, `BackTracking`, `_langGetpErgodicPenalty`, `Voicing_Reset`) |
| removed | 8 | 3 | 5 (`Actual_DP`, `BackTracking`, `_langGetpErgodicStates`, `mtxDestruct`, `imtxDestruct`) |

- Sample: 15 rows, 0 wrong.
- Cross-check: 299 committed pairs compared by call places in paired callers, data words
  (accessor and constructor tables) and ordered paired callees; 82 rows with a difference looked
  at; 2 pairs wrong (the ergodic getters). The differences are the double-to-float change, the
  inlined and outlined helpers above, game-side callers that changed (`SidIsRecording`,
  `heap_Realloc`'s SOCOM 1 callers `gsapi_ContextEnableWords`/`DisableWords` unpaired in the map, a
  new caller 0x3a5c58)
  and `InitViterbi` (N-best) no longer calling `CleanUpParBTProc`.

What misled it:

1. **A run of tiny getters one place off.** `_langGetpErgodicStates` .. `Penalty` sit in the same
   order on both sides, but the second and third shrank (68 to 60, 92 to 76 bytes); the tool
   paired by position from the wrong end. The accessor table entry decides each of them.
2. **Callees without a paired caller chain.** `Actual_DP` and `BackTracking` have no callees and
   are called only by two pairs; the slot and the call places in `FlushPitchDP`/`ProcessPitchDP`
   decide them, but the tool left them new and removed.
3. **Moved functions.** `mtxDestruct`/`imtxDestruct` moved within their object and their caller
   `smtDestruct` was paired to the wrong function (list a), so the tool never reached them.
4. **A reset chain one link off.** List a's row paired SOCOM 1 `Voicing_Reset` with SOCOM 2's
   `Subsampler_Reset` (0x3d83f8), the next link of the same tail-call chain, so the real
   `Voicing_Reset` (0x3da948) was left new here.

## Still unsure

None of the rows. The three new functions are unnamed.

## Hints for other checkers

For list a (not settled here):

- SOCOM 2 0x3ca8b0, paired by the tool to `FreeResourcesAcne` (unsure), is `smtDestruct`
  (SOCOM 1 0x380e20, removed): 132 bytes on both sides and the same call sequence
  (`mtxDestruct` x5, `imtxDestruct`, `mtxDestruct`, `heap_Free`). SOCOM 1's `FreeResourcesAcne`
  (`qQueueControl`, `heap_Free`, `smtDestruct`) looks inlined into SOCOM 2's `ControlAcne`, which
  gained a `qQueueControl` and a `heap_Free` right before that call.
- SOCOM 2 0x3c9840 and 0x3c9ea8 (list a's range, new) are settled above as `mtxDestruct` and
  `imtxDestruct`.
- 0x3d83f8 is `Subsampler_Reset` and 0x3da948 `Voicing_Reset`, as list a's note has them (its
  rows for 0x3c9840, 0x3c9ea8 and 0x3da948 agree with this block's).
- `ControlTriggerLR` also calls the new 0x3d7650, 0x3d7660 and 0x3d7778 (the last one is the
  helper the C library checker split from `log`).

## Conflicts

None: `settled-pairs.tsv` holds no row in these ranges. Three rows of the block (0x3c9840,
0x3c9ea8, 0x3da948) are also in list a's note with the same pairs and another wording; the merge
keeps whichever comes first.
