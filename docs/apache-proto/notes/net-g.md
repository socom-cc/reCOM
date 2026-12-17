# Stage 2: network library area, list g (SOCOM 2 prototype lane, 2026-12-17)

List `build/apache-proto/wave11/net-g.md`: SOCOM 2 0x4a4220-0x4afc78, the last of seven
address-ordered lists of the network library area 0x450000-0x4b0000. 187 uncertain rows, all `new`
without a library; no `below-line`, unsure or sampled row. Pairing by
`python tools/release/compare.py --lane apache-proto` at HEAD d2c9d252; checked by
`apache-proto-check-g43`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the tool's
"release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"); S2 and S1 below. Both images were
read with the checkers' decoder; Ghidra was not needed. Scratch scripts are in
`build/apache-proto/check-g43/` (`asserts.py` lists each function's assert file, line and
expression, `feat.py` its constants, small-data words, callers and callees, `drefs.py` its data
references, `files.py` the source-file strings, `block.py` builds the block).

## What the list covers

The whole list is voice-codec code that S1 does not have: the rest of the SaseEncVad encoder that
list f began, a shared FFT library, the encoder's voice-activity detector, the SaseDec decoder and
the codec's memory hooks. Game code starts right after it (0x4afc90 `UnloadTheWorld`, settled).

| S2 range | library / object (file string) | rows |
|---|---|---|
| 0x4a4220-0x4a4e10 | SaseEncVad `libquan.c` (from 0x4a3ce8, list f) | 12 |
| 0x4a4eb0-0x4a5198 | SaseEncVad `libsigproc.c` | 3 |
| 0x4a5290-0x4a5580 | SaseEncVad `libsnd.c` | 5 |
| 0x4a55a8-0x4a6430 | SaseEncVad `libspeech.c` (0x4a6430 open: libspeech.c or libtran.c) | 10 |
| 0x4a6578-0x4a7900 | SaseEncVad `libtran.c` | 13 |
| 0x4a79b8-0x4a7bf0 | SaseEncVad `libvect.c` | 5 |
| 0x4a7cd0-0x4a8128 | SaseEncVad, no string, between `libvect.c` and the API | 5 |
| 0x4a81d8-0x4a8780 | SaseEncVad encoder API (no string; its file sorts between `libvect.c` and `PackSC.c`) | 15 |
| 0x4a87a8 | SaseEncVad `PackSC.c` | 1 |
| 0x4a88a8 | SaseEncVad `PostFilt.c` | 1 |
| 0x4a8af8-0x4a8c78 | SaseEncVad `PreProc.c` | 3 |
| 0x4a8cb8-0x4a96f8 | SaseEncVad `PtchCand.c` | 6 |
| 0x4a98a0-0x4a9980 | SaseEncVad `QP0SC3.c` (0x4a98a0 a guess, 0x4a9980 open) | 3 |
| 0x4a9998 | SaseEncVad `RefineC0.c` | 1 |
| 0x4a9c20-0x4aa008 | SaseEncVad `Voicing.c` | 3 |
| 0x4aa0b0 | SaseEncVad `VoicLD.c` | 1 |
| 0x4aa2f8-0x4aa510 | no string, between `VoicLD.c` and `fftIf.c` (fast log2/exp2, frequency helpers) | 6 |
| 0x4aa5a8-0x4aa8c0 | shared FFT library `../../shared/fftIf.c` | 7 |
| 0x4aa940-0x4aaf50 | shared `fft4CFG.c` (CPU and VU0 complex FFT) | 5 |
| 0x4aaff8-0x4ab130 | shared `rFft2G.c` (real-FFT split and merge) | 2 |
| 0x4ab280-0x4ac190 | the encoder's voice-activity detector (no file string; its API takes the encoder handle) | 27 |
| 0x4ac1d0-0x4ae150 | SaseDec `../../SaseDec/source/DecSC.c` object, with `AskToEnvInline.c` inside it | 21 |
| 0x4ae728-0x4aeb08 | SaseDec decoder API (no string; between `DecSC.c` and `SetAmps.c`) | 11 |
| 0x4aeb28-0x4aef40 | SaseDec `SetAmps.c` (0x4aee50, 0x4aef40 open: SetAmps.c or SWSynth.c) | 4 |
| 0x4af040-0x4afb80 | SaseDec `SWSynth.c` | 11 |
| 0x4afc08-0x4afc78 | the codec's hook setters (no string) | 6 |

How the objects were placed:

- **File strings.** 65 of the 187 functions call `__assert` with a file name, line and expression
  (`asserts.py`); the expressions name the parameters (`pfCodeBook`, `pvCircMblk`, `pfASK` ...),
  which give each function's role. The SaseEncVad objects keep the case-insensitive alphabetical
  order of their names in code and data, as list f found, from `BitPackC.c` to `VoicLD.c`. The
  shared objects come next in the order `fftIf.c`, `fft4CFG.c`, `rFft2G.c` (not alphabetical), then
  the detector, then SaseDec in alphabetical order (`DecSC.c`, `SetAmps.c`, `SWSynth.c`), then the
  hook setters. The small-data words follow the same order (libquan.c 0x558b48..0x558b68, libtran.c
  0x558b70..0x558b88, 0x558b90 of 0x4a7f10, RefineC0.c 0x558b94..0x558b9c, fftIf.c's FFT mode
  0x558ba0, rFft2G.c's table pointer 0x558ba4, the hooks and the instance count 0x558ba8..0x558bc0).
- **Functions without a string** were placed by their neighbours (an object is contiguous in the
  code), by create/free pairs (0x4a5290 with libsnd.c's 0x4a5308, 0x4a8c18 with 0x4a8c78 before
  PtchCand.c) and by the string literals they use (0x4ae728 copies "SC.01.01.00" from DecSC.c's
  data). A data reference just before an object's file string does not place a function in the
  object before: an object's tables can precede its file string (fft4CFG.c's 2016-byte VU0 table
  0x543610 ends exactly at its file string 0x543df0; DecSC.c's lag table 0x544750 precedes
  `AskToEnvInline.c` 0x5447ff; SWSynth.c's tables 0x544fd0 precede its string 0x545000).
- **rFft2G.c** has no `__assert` call, but its string is followed by the assert expression
  `"(N==256) || (N=64)"` (0x544330, an assignment by mistake). Compiled, that assert is the
  statement "N = 64 unless N is 256", and 0x4aaff8 and 0x4ab130 begin with exactly that
  (`xor` with 256, `movn` 64): they are rFft2G.c.
- **AskToEnvInline.c** is an included file, not an object: its one function 0x4ac1d0 uses
  DecSC.c's data (0x5449e0, 0x544ee4), and no other file string lies between them.

The codec's interfaces, as the game's new voice code (0x3950e0..0x395530) calls them:

- encoder handle: 48 bytes, magic 0xface at +0, type byte 10 at +0x18, the 88-byte encoder block
  at +0x1c; errors 6100 (bad handle), 6110 (wrong type), 6000 (no memory), 6125..6170 (packet
  descriptor). Create 0x4a8650, destroy 0x4a86f0, encode a frame 0x4a8548, eleven checked setter
  wrappers 0x4a81d8..0x4a84f8 over list f's `EncSC.c` setters (lines 876..1003), FFT set-up 0x4a8780;
- voice-activity detector: create 0x4ab408 (a 32-byte state at +0x4c of the encoder block), destroy
  0x4ab4b8, setters and getters of the halfwords +0x14..+0x1c and the enable byte +0x1e
  (0x4ab540..0x4ab860), the frame decision 0x4ab280 called by the encoder's frame analysis;
- decoder handle: 48 bytes, magic 0xface, type 11 (error 6115). Create 0x4ae890, destroy 0x4ae928,
  three decode entries 0x4ae828, 0x4ae840, 0x4ae868 over three decode paths, a byte getter
  0x4ae9b8, two checked setter wrappers 0x4aea68, 0x4aeab8 and an unchecked one 0x4aeb08 (returns
  6503) over `DecSC.c` lines 540..568, and 0x4ae728, which fills a description block (version
  "SC.01.01.00", 8000 Hz, 160-sample frames, 3200);
- hooks: 0x4afc08 allocate (default `calloc` 0x420fb0), 0x4afc28 free (`free` 0x424028), both
  refused with 6220 while an encoder or decoder exists (count 0x558bc0); 0x4afc48 memset, 0x4afc58
  memcpy, 0x4afc68 cos, 0x4afc78 sin. These are the words list f found at $gp-0x6e48..-0x6e34
  (S2's $gp is 0x55f9f0, set by crt0 at 0x180170).

## The line (0.70)

| similarity band | below-line pairs in the list | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 0 | - | - |
| 0.30 to 0.50 | 0 | - | - |
| 0.50 to 0.70 | 0 | - | - |
| 0.70 and above (sampled) | 0 | - | - |

The list has no pair of any kind; the range has no committed pair either (the first settled row
after it is 0x4afc90).

## Findings

1. **The list is a complete voice codec new in SOCOM 2:** the encoder SaseEncVad (its last 93
   functions here), the shared FFT library (14), the encoder's voice-activity detector (27), the
   decoder SaseDec (47) and the hook setters (6). All asserts test against `NellyNull` (Nellymoser's
   SASE codec, as net-e calls it; a vendor name by that spelling, no string names the vendor); the codec
   is SOCOM 2's replacement for libptt's LPC-10 push-to-talk, which S1 had (the LPC-10 code itself
   lives on in Medius at 0x48f1d8..0x494478).
2. **No missed pair.** None of the 229 functions of `removed-library.md` fits: the 36 libptt
   functions are the push-to-talk client and server and the LPC-10 entry points, the Medius ones
   are message handlers and the MSL one is `__sinit_iostream.cpp`. S1 has no `0xface` handle
   check (`ori` with 0xface: 0 hits) and no string of this codec (`Nelly`, `SaseDec`, `fftIf`: none).
3. **The FFT runs on VU0.** 0x4aae10 uploads the microprogram 0x503fa0..0x504d70 into VU0 micro
   memory and fft4CFG.c's 2016-byte table into VU0 data memory; 0x4aad58 copies the arrays to
   0x11004000/0x11004400, starts the microprogram and copies them back; 0x4aa940 is the CPU
   version. fftIf.c's mode word 0x558ba0 chooses between them, and 0x4aa6e8 reloads the
   microcode (mode 1) at the start of every encoded frame and of decode path 1;
   0x4aa758 sets the mode (0 CPU, 1 and 2 VU0; 2 uploads once).
4. **The decoder borrows encoder objects.** SaseDec calls SaseEncVad's `libtran.c` FFT drivers
   (0x4a6730, 0x4a7820), `PostFilt.c` 0x4a88a8, `libquan.c` 0x4a3fb8 and the log2/exp2 helpers
   0x4aa498, 0x4aa510, so a caller does not tell which library a helper sits in.
5. **No data cut as code.** The smallest rows (0x4abbb0, 8 bytes; 0x4a9980, 20; the 12-byte hook
   setters) are real functions.

## New and removed

Really new: all 187 rows, unnamed (the image has no public name for any of them; the API roles
are in the block). Really removed: none from this list.

## Still unsure

No row: every row is settled `new`. Open points of placement (the object, not the verdict):

- 16 functions without a string whose object is open: 0x4a6430 (libspeech.c or libtran.c), the five
  functions 0x4a7cd0..0x4a8128 and the encoder API (their file names sort between `libvect.c` and
  `PackSC.c`, perhaps one file), 0x4a98a0 (QP0SC3.c by its role, a guess), 0x4a9980 (QP0SC3.c or
  RefineC0.c), the six helpers 0x4aa2f8..0x4aa510 (VoicLD.c, a later SaseEncVad file or a shared
  helper object; 0x4aa498 and 0x4aa510 are also used by SaseDec), 0x4aee50 and 0x4aef40 (SetAmps.c
  or SWSynth.c);
- the detector, the decoder API and the hook setters have no file string at all; "VAD" is a name
  by role (the library is called SaseEncVad, the block attaches to the encoder and has an enable
  flag and a per-frame level decision).

## Conflicts

None. No address of the block is in `docs/apache-proto/settled-pairs.tsv` or in the blocks of
net-a, net-b, net-c and net-f.

## Hints for other checkers

- List f: its open 0x4a1290 reads rFft2G.c's table pointer (small data 0x558ba4, the 256-entry
  window 0x544348), and 0x4a16d8 reads RefineC0.c's table pointer 0x558b98, as do 0x4a7448 and
  PostFilt.c's 0x4a88a8; both are uses of another object's data, not placements. The encoder
  block's +0x4c holds the voice-activity detector's state (create 0x4ab408).
- Game code (owner of 0x3950e0..0x395530): the voice code calls the codec only through the
  entries listed under "The codec's interfaces" above: 0x395530 sets the allocate and free hooks,
  reads the description block 0x4ae728 and creates the encoder and decoder; 0x395450
  encodes; 0x3953a0 decodes and reads the decoder byte; 0x3954d0 destroys both; 0x395120 (re)creates
  and enables the detector, 0x395190 sets its four halfwords; 0x3950e0 reads its result.
- Tooling: `functions.find_gp` finds no $gp for `s2_proto.elf` (the copied `lib.py` of check-g42
  gets `None`), so $gp-relative references go unresolved; S2's $gp is 0x55f9f0 (crt0 sets it at
  0x180170 from 0x560000-1552). The copy in `build/apache-proto/check-g43/lib.py` falls back to it.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| new | 187 | 187 | 0 missed pairs |

- Sample: none in the list.
- Cross-check: no committed pair in the range. The tool's `copy` flags on 0x4a9980 (a 20-byte
  tail call) and 0x4abbb0 (an 8-byte getter) mark same-shaped functions elsewhere, not partners.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner empty,
library rows; no flags). All 187 rows of the list, in address order, all new.

```tsv
0x4a4220	new	SaseEncVad, libquan.c (lines 709-711: iMBest <= MAX_NUMCAND, pfData, pfCB, piMBestCand): M-best search, the indices of the nearest codebook entries (distance 0x4a4cc0); caller the two-stage VQ 0x4a4708	apache-proto-check-g43	2026-12-17		
0x4a43e0	new	SaseEncVad, libquan.c (lines 938, 939: pfCodeBook, iLength > 0): scalar quantiser, the index of the nearest entry of a float table; callers 0x4a13d8, CodePv.c 0x4a1420, RefineC0.c 0x4a9998	apache-proto-check-g43	2026-12-17		
0x4a44a8	new	SaseEncVad, libquan.c (lines 978-981: pfCodeBook, 0 <= iIndex < iLength): scalar dequantiser, the table value of an index; callers 0x4a13f8, CodePv.c 0x4a14a8	apache-proto-check-g43	2026-12-17		
0x4a4570	new	SaseEncVad, libquan.c (lines 1070, 1071: pfVector, pfCodeBook): vector-quantiser search, the nearest codebook vector; callers 0x4a3ce8, 0x4a4708	apache-proto-check-g43	2026-12-17		
0x4a4650	new	SaseEncVad, libquan.c (lines 1118-1120: pfCodeBook, pfVector, iIndex < iEntries): copies codebook vector iIndex out; callers 0x4a3ce8, 0x4a3fb8, 0x4a4708, 0x4a49b0	apache-proto-check-g43	2026-12-17		
0x4a4708	new	SaseEncVad, libquan.c (lines 472-476: iNumCand, pfStage1CB, pfRotScaleCB, pfStage2InCellCB, pfStage2OutCellCB, piIndexOfStage2OutCell): two-stage rotated-and-scaled VQ encoder (0x4a4220, 0x4a4c10, 0x4a4d38, 0x4a4e10, 0x4a4570, 0x4a4650); caller the split VQ 0x4a3ce8	apache-proto-check-g43	2026-12-17		
0x4a49b0	new	SaseEncVad, libquan.c (lines 632-635, the same codebook names): the two-stage VQ decoder, indices to data (0x4a4650, 0x4a4e10, 0x4a4d38); caller the inverse split VQ 0x4a3fb8	apache-proto-check-g43	2026-12-17		
0x4a4b30	new	SaseEncVad, libquan.c (line 362: pfZMCoef, pfPredCoef): zero-mean and prediction step of the coefficients; callers 0x4a3ce8, 0x4a3fb8	apache-proto-check-g43	2026-12-17		
0x4a4c10	new	SaseEncVad, libquan.c (line 784: pfIn, pfRSMatrix, pfOut): applies the rotation-scale matrix; caller 0x4a4708	apache-proto-check-g43	2026-12-17		
0x4a4cc0	new	SaseEncVad, libquan.c (line 892: pfIn, pfRef): distance of a vector to a reference; callers 0x4a4220, 0x4a4708	apache-proto-check-g43	2026-12-17		
0x4a4d38	new	SaseEncVad, libquan.c (line 818: pfIn, pfRSMatrix, pfOut): applies the rotation-scale matrix the other way, it seems; callers 0x4a4708, 0x4a49b0	apache-proto-check-g43	2026-12-17		
0x4a4e10	new	SaseEncVad, libquan.c (line 855: piIndexOfOutCell): stage-2 out-of-cell index lookup; callers 0x4a4708, 0x4a49b0	apache-proto-check-g43	2026-12-17		
0x4a4eb0	new	SaseEncVad, libsigproc.c (lines 159, 164: x, half_length > 2): builds a symmetric window with cosf; caller 0x4a5118	apache-proto-check-g43	2026-12-17		
0x4a5118	new	SaseEncVad, libsigproc.c (line 103: iLength > 0): window set-up through 0x4a4eb0; callers 0x4a1f60, EncSC.c 0x4a26f8, 0x4a7dc8	apache-proto-check-g43	2026-12-17		
0x4a5198	new	SaseEncVad, libsigproc.c (line 62: pIn, pWin, pOut): multiplies a signal by a window; caller 0x4a2668	apache-proto-check-g43	2026-12-17		
0x4a5290	new	SaseEncVad, libsnd.c by position and by its free 0x4a5308 (no string): creates the 12-byte circular-buffer state through the allocator hook; caller the encoder create 0x4a1e50	apache-proto-check-g43	2026-12-17		
0x4a5308	new	SaseEncVad, libsnd.c (line 119: pvCircMblk): frees the circular-buffer state; caller the encoder destroy 0x4a2248	apache-proto-check-g43	2026-12-17		
0x4a5380	new	SaseEncVad, libsnd.c (line 164: pfInBuff, pvCircMblk): writes input samples into the circular buffer (memcpy hook); caller the frame analysis 0x4a1c70	apache-proto-check-g43	2026-12-17		
0x4a5490	new	SaseEncVad, libsnd.c (line 250: pvCircMblk, pfOutBuff): reads samples out of the circular buffer; callers 0x4a1f60, 0x4a2668, 0x4a26f8, 0x4a2948, 0x4a7dc8	apache-proto-check-g43	2026-12-17		
0x4a5580	new	SaseEncVad, libsnd.c by position (no string): circular index arithmetic, ((a mod n) + b + n) mod n; callers 0x4a5380, 0x4a5490	apache-proto-check-g43	2026-12-17		
0x4a55a8	new	SaseEncVad, libspeech.c (lines 73-75: iLpcOrder <= MAX_LPC_ORDER, pAutoCorr, pfLPCoef, pfPARCOR, pfResidEnrg): Levinson-Durbin, autocorrelation to LPC and PARCOR coefficients and residual energy; callers LDPDA.c 0x4a2ed0, 0x4a6430	apache-proto-check-g43	2026-12-17		
0x4a57a8	new	SaseEncVad, libspeech.c (lines 332, 344: fPitchDFT < 1500 Hz, iSeePeakCount > 0): pitch estimate from the DFT peaks (0x4a59e8, the log2/exp2 helpers 0x4aa498, 0x4aa510); caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4a59e8	new	SaseEncVad, libspeech.c by position (no string): the peak-matching step of 0x4a57a8; caller 0x4a57a8	apache-proto-check-g43	2026-12-17		
0x4a5bd0	new	SaseEncVad, libspeech.c (lines 170, 172, 256: pfMag, piNPeaks, the parabolic-peak test): spectral peak picking on the power of 0x4a7a90; caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4a5e50	new	SaseEncVad, libspeech.c by position (no string): a spectral helper of the voicing analysis; caller Voicing.c 0x4a9c20	apache-proto-check-g43	2026-12-17		
0x4a5ff0	new	SaseEncVad, libspeech.c by position (no string): bandwidth expansion, out[i] = in[i] * g^i; caller LDPDA.c 0x4a2ed0	apache-proto-check-g43	2026-12-17		
0x4a6030	new	SaseEncVad, libspeech.c (lines 170-172: pfMag, piPeakFreq, piNPeaks): finds the peaks of a magnitude spectrum; caller LDPDA.c 0x4a2ed0	apache-proto-check-g43	2026-12-17		
0x4a6158	new	SaseEncVad, libspeech.c (line 256: (fY0 >= fY_1) && (fY0 >= fY1)): parabolic interpolation of a peak from three points; caller 0x4a7f10	apache-proto-check-g43	2026-12-17		
0x4a6220	new	SaseEncVad, libspeech.c (line 584: 0 <= fSTFTphase <= TWOPI): phase of a short-time Fourier coefficient (atan2f); no caller	apache-proto-check-g43	2026-12-17		
0x4a6430	new	SaseEncVad, between libspeech.c and libtran.c (no string): LPC of a frame from its warped power spectrum (0x4aa338, exp2 0x4aa510, the inverse FFT 0x4aa8c0, Levinson 0x4a55a8); caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4a6578	new	SaseEncVad, libtran.c (lines 235, 236: 0 <= iOrder_Cs <= MAX_CS_TABLE_ORDER): cosine-series transform from a table (DecVcFry.c's 13 cepstral coefficients); caller DecVcFry.c 0x4a1af0	apache-proto-check-g43	2026-12-17		
0x4a6730	new	SaseEncVad, libtran.c (lines 819-822: pfInOut, 8 <= N <= TWIDDLE_PERIOD, log2N >= 3): real FFT driver (0x4a7270, 0x4a7900, 0x4a6c78); callers the SaseDec synthesis 0x4ad3f0, 0x4ad748	apache-proto-check-g43	2026-12-17		
0x4a6878	new	SaseEncVad, libtran.c (lines 910-913, 1039, 1069, 1070: N <= TWIDDLE_PERIOD/2, twiddle index): complex FFT butterfly passes; caller the FFT driver 0x4a7820	apache-proto-check-g43	2026-12-17		
0x4a6c78	new	SaseEncVad, libtran.c (lines 1153-1156, 1287-1318): complex FFT butterfly passes, the other direction; caller the FFT driver 0x4a6730	apache-proto-check-g43	2026-12-17		
0x4a70c8	new	SaseEncVad, libtran.c (lines 1361-1363: pfInOut, 8 <= N <= TWIDDLE_PERIOD): real-FFT split step; caller 0x4a7820	apache-proto-check-g43	2026-12-17		
0x4a7270	new	SaseEncVad, libtran.c (lines 1449-1452): the matching real-FFT merge step; caller 0x4a6730	apache-proto-check-g43	2026-12-17		
0x4a7448	new	SaseEncVad, libtran.c by position (no string): a search over RefineC0.c's tables (small-data words 0x558b94..0x558b9c); no caller	apache-proto-check-g43	2026-12-17		
0x4a7590	new	SaseEncVad, libtran.c by position (no string): splits interleaved pairs into two arrays; caller EncSC.c 0x4a26f8	apache-proto-check-g43	2026-12-17		
0x4a75d8	new	SaseEncVad, libtran.c (lines 503, 504: pfk, pfASK, iLPCorder > 0): reflection coefficients to arcsine coefficients (asinf); caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4a7680	new	SaseEncVad, libtran.c (lines 548, 549: pfASK, pfk): arcsine coefficients back to reflection coefficients (sinf); no caller	apache-proto-check-g43	2026-12-17		
0x4a7728	new	SaseEncVad, libtran.c (line 604: iOrder <= MAX_LPC_ORDER): an LPC order recursion (reflection to direct-form coefficients, it seems); no caller	apache-proto-check-g43	2026-12-17		
0x4a7820	new	SaseEncVad, libtran.c (lines 758-761: pfInOut, N >= 8, log2N > 0): real FFT driver (0x4a7900, 0x4a6878, 0x4a70c8); caller SaseDec 0x4ac1d0	apache-proto-check-g43	2026-12-17		
0x4a7900	new	SaseEncVad, libtran.c by position and callers (no string): the reorder step (bit reversal, it seems) of both FFT drivers; callers 0x4a6730, 0x4a7820	apache-proto-check-g43	2026-12-17		
0x4a79b8	new	SaseEncVad, libvect.c (lines 397, 398: pfX, piMaxIndex, pfXmax, iLength >= 1): maximum of a vector and its index; callers LDPDA.c 0x4a2c68, PostFilt.c 0x4a88a8, PtchCand.c 0x4a8fe0 and 0x4a91b0, Voicing.c 0x4a9c20	apache-proto-check-g43	2026-12-17		
0x4a7a90	new	SaseEncVad, libvect.c (line 192: iLength > 0): power of two arrays, re^2 + im^2; caller 0x4a5bd0	apache-proto-check-g43	2026-12-17		
0x4a7af8	new	SaseEncVad, libvect.c (line 220: iLength > 0): power of an interleaved complex array; caller LDPDA.c 0x4a2c68	apache-proto-check-g43	2026-12-17		
0x4a7b60	new	SaseEncVad, libvect.c (line 264: iLength >= 0): scales a vector by a constant; callers 0x4a1f60, 0x4a26f8, 0x4a6430	apache-proto-check-g43	2026-12-17		
0x4a7bf0	new	SaseEncVad, libvect.c (line 264, as 0x4a7b60): scales a vector by 1/x, then maps each element through libmath.c 0x4a3c10; caller Voicing.c 0x4a9c20	apache-proto-check-g43	2026-12-17		
0x4a7cd0	new	SaseEncVad, after libvect.c, before the encoder API (no string): an encoder frame stage, pitch tracking it seems (0x4a7dc8, 0x4a7f10, 0x4a7e30, 0x4a8128); caller the frame analysis 0x4a1c70	apache-proto-check-g43	2026-12-17		
0x4a7dc8	new	SaseEncVad, after libvect.c, before the encoder API (no string): reads a pitch-sized window from the circular buffer (length 0x4aa408, libsnd.c 0x4a5490, window 0x4a5118); caller 0x4a7cd0	apache-proto-check-g43	2026-12-17		
0x4a7e30	new	SaseEncVad, after libvect.c, before the encoder API (no string): a threshold decision between pitch values; caller 0x4a7cd0	apache-proto-check-g43	2026-12-17		
0x4a7f10	new	SaseEncVad, after libvect.c, before the encoder API (no string): correlation peak search (dot product 0x4a1c20, peak interpolation 0x4a6158, sqrtf); callers 0x4a1f60, 0x4a7cd0	apache-proto-check-g43	2026-12-17		
0x4a8128	new	SaseEncVad, after libvect.c, before the encoder API (no string): chooses between two pitch values (ratio 1.25, limit 30); callers 0x4a7cd0, 0x4a9980	apache-proto-check-g43	2026-12-17		
0x4a81d8	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a22c8 (line 876); caller the game's voice code 0x395330	apache-proto-check-g43	2026-12-17		
0x4a8228	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2320 (line 895); caller the game 0x395330	apache-proto-check-g43	2026-12-17		
0x4a8278	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2398 (line 913); caller the game 0x395330	apache-proto-check-g43	2026-12-17		
0x4a82c8	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2410 (line 932); caller the game 0x395230	apache-proto-check-g43	2026-12-17		
0x4a8318	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2468 (line 950); caller the game 0x395290	apache-proto-check-g43	2026-12-17		
0x4a8368	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a24d0 (line 960); caller the game 0x395300	apache-proto-check-g43	2026-12-17		
0x4a83b8	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2518 (line 967); caller the game 0x3952d0	apache-proto-check-g43	2026-12-17		
0x4a8408	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2558 (line 976); no caller	apache-proto-check-g43	2026-12-17		
0x4a8458	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a25a0 (line 985); caller the game 0x395260	apache-proto-check-g43	2026-12-17		
0x4a84a8	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a25e0 (line 994); no caller	apache-proto-check-g43	2026-12-17		
0x4a84f8	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): checks the encoder handle (magic 0xface, type 10; errors 6100, 6110) and calls the EncSC.c setter 0x4a2628 (line 1003); caller the game 0x395200	apache-proto-check-g43	2026-12-17		
0x4a8548	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): encodes one frame: checks the packet descriptor (errors 6125..6150, 6170) and the handle, then the frame analysis 0x4a1c70, Coder.c 0x4a1560 and PackSC.c 0x4a87a8; caller the game 0x395450	apache-proto-check-g43	2026-12-17		
0x4a8650	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): create, allocates the 48-byte handle (magic 0xface, type 10, then 100 and 3000) and the encoder 0x4a1e50, counts instances (small data 0x558bc0); error 6000; caller the game 0x395530	apache-proto-check-g43	2026-12-17		
0x4a86f0	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): destroy, checks the handle, the encoder destroy 0x4a2248, frees the handle, counts down; callers the game 0x3954d0, the create 0x4a8650	apache-proto-check-g43	2026-12-17		
0x4a8780	new	SaseEncVad encoder API, between libvect.c and PackSC.c (no string): sets up the FFT mode through fftIf 0x4aa758 (error 6165); no caller	apache-proto-check-g43	2026-12-17		
0x4a87a8	new	SaseEncVad, PackSC.c (lines 99, 100: piQuanIndex, pchPacketBuffer, psByteOffset, pchBitOffset): packs the index array into the packet (BitPackC.c 0x4a1160); caller the encode call 0x4a8548	apache-proto-check-g43	2026-12-17		
0x4a88a8	new	SaseEncVad, PostFilt.c (line 131: pfLogEnv, pfKS): post-filter of a log spectral envelope; caller the SaseDec envelope 0x4ac1d0	apache-proto-check-g43	2026-12-17		
0x4a8af8	new	SaseEncVad, PreProc.c (lines 95, 96: psIn, pfOut, hPreProcMblk): input pre-processing, 16-bit samples to filtered floats; caller the frame analysis 0x4a1c70	apache-proto-check-g43	2026-12-17		
0x4a8c18	new	SaseEncVad, PreProc.c by position and by its free 0x4a8c78 (no string): creates the 12-byte pre-processor state through the allocator hook; caller the encoder create 0x4a1e50	apache-proto-check-g43	2026-12-17		
0x4a8c78	new	SaseEncVad, PreProc.c by position (no string): frees it; caller the encoder destroy 0x4a2248	apache-proto-check-g43	2026-12-17		
0x4a8cb8	new	SaseEncVad, PtchCand.c (lines 162-165: pfMag, piPeakFreq, pfPitchCand, piHP_Index): pitch candidates from the spectral peaks (0x4a1290, 0x4a95b0, 0x4a8fe0, 0x4a91b0, 0x4a93c8, 0x4a96f8); caller LDPDA.c 0x4a2c68	apache-proto-check-g43	2026-12-17		
0x4a8fe0	new	SaseEncVad, PtchCand.c (lines 393-395: pfCostFunc, piIndCand, piHPIndex): candidate selection on the cost function (maximum 0x4a79b8); caller 0x4a8cb8	apache-proto-check-g43	2026-12-17		
0x4a91b0	new	SaseEncVad, PtchCand.c (lines 519-522: pfCostFunc, piIndCand, piNumCand, piHPIndex): candidate selection, a second rule; caller 0x4a8cb8	apache-proto-check-g43	2026-12-17		
0x4a93c8	new	SaseEncVad, PtchCand.c (lines 657-660, the same names): candidate selection, a third rule; caller 0x4a8cb8	apache-proto-check-g43	2026-12-17		
0x4a95b0	new	SaseEncVad, PtchCand.c (lines 314, 315: pfCostFunc, pfNewBackCost): backward cost of the candidates; caller 0x4a8cb8	apache-proto-check-g43	2026-12-17		
0x4a96f8	new	SaseEncVad, PtchCand.c (lines 780-782: piPeakFreq, pfMag, pfMaxCost): the highest cost over the peaks (score 0x4a1290); caller 0x4a8cb8	apache-proto-check-g43	2026-12-17		
0x4a98a0	new	SaseEncVad, between PtchCand.c and QP0SC3.c (no string; QP0SC3.c by its role, a guess): quantises the pitch in the log domain (logf); caller Coder.c 0x4a1560	apache-proto-check-g43	2026-12-17		
0x4a9928	new	SaseEncVad, QP0SC3.c (line 134: 0 <= iIndex < 1<<BITS_PITCH_SC3): pitch index back to a value (expf); caller Coder.c 0x4a1560	apache-proto-check-g43	2026-12-17		
0x4a9980	new	SaseEncVad, between QP0SC3.c and RefineC0.c (no string): 20-byte tail call to 0x4a8128; caller Coder.c 0x4a1560	apache-proto-check-g43	2026-12-17		
0x4a9998	new	SaseEncVad, RefineC0.c (line 97: deltapitch > 0): pitch refinement around the coarse value (LDPDA.c's pitch table 0x4a3480, libquan.c 0x4a43e0, 0x4a16d8); caller Voicing.c 0x4a9c20	apache-proto-check-g43	2026-12-17		
0x4a9c20	new	SaseEncVad, Voicing.c (line 139: iBaseBand <= NFFT): voicing analysis by band (0x4a79b8, 0x4a7bf0, 0x4a5e50, RefineC0.c 0x4a9998, 0x4aa008); caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4a9f30	new	SaseEncVad, Voicing.c by position (no string): a voicing-state update from thresholds; caller 0x4a1f60	apache-proto-check-g43	2026-12-17		
0x4aa008	new	SaseEncVad, Voicing.c by position and caller (no string): band levels in decibels (log10f 0x1a8ec0); caller Voicing.c 0x4a9c20	apache-proto-check-g43	2026-12-17		
0x4aa0b0	new	SaseEncVad, VoicLD.c (line 110: pfSW): a voicing measure from the windowed spectrum pfSW; caller LDPDA.c 0x4a2c68	apache-proto-check-g43	2026-12-17		
0x4aa2f8	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): frequency to FFT bin, x * 512 / fs + 0.5, capped at its first argument; caller LDPDA.c 0x4a2c68	apache-proto-check-g43	2026-12-17		
0x4aa338	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): maps a spectrum onto a warped frequency scale in fixed-point steps; caller 0x4a6430	apache-proto-check-g43	2026-12-17		
0x4aa3c0	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): piecewise frequency warping (linear below 97, scaled above); no caller	apache-proto-check-g43	2026-12-17		
0x4aa408	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): window length for a pitch value, 161..261 in steps of 20 by thresholds 48..96; callers EncSC.c 0x4a26f8, 0x4a7dc8	apache-proto-check-g43	2026-12-17		
0x4aa498	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): fast log2 from the float's exponent and mantissa; callers 0x4a3808, 0x4a57a8, 0x4a6430, PostFilt.c 0x4a88a8, SaseDec 0x4af6d8	apache-proto-check-g43	2026-12-17		
0x4aa510	new	SaseEncVad, between VoicLD.c and the shared fftIf.c (no string; object open: VoicLD.c or a helper object): fast exp2 built from the exponent bits; callers 0x4a57a8, 0x4a6430, SaseDec 0x4af888	apache-proto-check-g43	2026-12-17		
0x4aa5a8	new	shared FFT library (../../shared/), fftIf.c (lines 25, 27: pfSig, pfSW, iNfft >= iLength + iHalfLen): FFT front end, zero-pads the signal into the work buffer and runs the forward FFT (0x4aa7b8, 0x4aa838, 0x4aa7f8); callers EncSC.c 0x4a2668, 0x4a26f8	apache-proto-check-g43	2026-12-17		
0x4aa6e8	new	shared FFT library (../../shared/), fftIf.c by position (no string): reloads the VU0 FFT microcode (0x4aae10) when the VU0 mode (small data 0x558ba0) is set; callers the encoder frame 0x4a1c70, the decoder frame 0x4acab8	apache-proto-check-g43	2026-12-17		
0x4aa758	new	shared FFT library (../../shared/), fftIf.c by position (no string): sets the FFT mode (0 CPU, 1 or 2 VU0) and uploads the microcode; caller the encoder API 0x4a8780	apache-proto-check-g43	2026-12-17		
0x4aa7b8	new	shared FFT library (../../shared/), fftIf.c by position (no string): de-interleaves a complex array into two arrays; callers 0x4a30f8, 0x4a3268, 0x4a6430, 0x4aa5a8, SaseDec 0x4ad1d0	apache-proto-check-g43	2026-12-17		
0x4aa7f8	new	shared FFT library (../../shared/), fftIf.c by position (no string): interleaves two arrays into one; callers 0x4a30f8, 0x4a3268, 0x4a6430, 0x4aa5a8, SaseDec 0x4ad1d0	apache-proto-check-g43	2026-12-17		
0x4aa838	new	shared FFT library (../../shared/), fftIf.c by position (no string): forward FFT, complex FFT on VU0 (0x4aad58) or the CPU (0x4aa940), then the real split 0x4aaff8; callers 0x4a3268, 0x4aa5a8	apache-proto-check-g43	2026-12-17		
0x4aa8c0	new	shared FFT library (../../shared/), fftIf.c by position (no string): inverse FFT, the real merge 0x4ab130, then the complex FFT on VU0 or the CPU; callers 0x4a30f8, 0x4a6430, SaseDec 0x4ad1d0	apache-proto-check-g43	2026-12-17		
0x4aa940	new	shared FFT library (../../shared/), fft4CFG.c (line 127: (size==256) || (size==64)): complex FFT on the CPU; callers 0x4aa838, 0x4aa8c0	apache-proto-check-g43	2026-12-17		
0x4aad58	new	shared FFT library (../../shared/), fft4CFG.c by position (no string): the same FFT on VU0, copies both arrays into VU0 data memory (0x11004000, 0x11004400), starts the microprogram, copies them back; callers 0x4aa838, 0x4aa8c0	apache-proto-check-g43	2026-12-17		
0x4aae10	new	shared FFT library (../../shared/), fft4CFG.c by its data (no string): uploads the VU0 microprogram 0x503fa0..0x504d70 to VU0 micro memory and the 2016-byte table 0x543610 (fft4CFG.c's data, up to its file string) to VU0 data memory; callers 0x4aa6e8, 0x4aa758	apache-proto-check-g43	2026-12-17		
0x4aaef8	new	shared FFT library (../../shared/), fft4CFG.c by position (no string): scales two float arrays by a factor; no caller	apache-proto-check-g43	2026-12-17		
0x4aaf50	new	shared FFT library (../../shared/), fft4CFG.c by position (no string): bit-reversal permutation of two arrays; no caller	apache-proto-check-g43	2026-12-17		
0x4aaff8	new	shared FFT library (../../shared/), rFft2G.c by its assert: sets N to 64 unless it is 256, the compiled form of the file's assert "(N==256) || (N=64)" (string 0x544330, no call left); real-FFT split after the complex FFT, twiddle tables 0x543e28 (256) and 0x544220 (64); caller 0x4aa838	apache-proto-check-g43	2026-12-17		
0x4ab130	new	shared FFT library (../../shared/), rFft2G.c (the same N = 64 unless 256 and the same tables): the inverse merge before the complex FFT; caller 0x4aa8c0	apache-proto-check-g43	2026-12-17		
0x4ab280	new	SaseEncVad VAD, after the shared FFT objects (no file string; its constant, the double 0.45 at 0x544748, follows rFft2G.c's data; "Vad" by role, a guess): voice-activity decision of a frame (levels in decibels with pow and log10f, smoothing, thresholds; 0x4ab8b0 .. 0x4ac070); caller the encoder frame analysis 0x4a1c70	apache-proto-check-g43	2026-12-17		
0x4ab408	new	SaseEncVad VAD API (no string): create, checks the encoder handle (0xface, type 10) and hangs a 32-byte state at +0x4c of its encoder block (sub-states 0x4ac0e0, 0x4abbb8; 8000 Hz, 160 samples); error 6000; caller the game 0x395120	apache-proto-check-g43	2026-12-17		
0x4ab4b8	new	SaseEncVad VAD API (no string): destroy, frees the sub-states (0x4ac190, 0x4abc30; error 6120) and the state; caller the game 0x395120	apache-proto-check-g43	2026-12-17		
0x4ab540	new	SaseEncVad VAD API (no string): sets the halfword +0x1a of the state (handle checks 6100, 6110); caller the game 0x395190	apache-proto-check-g43	2026-12-17		
0x4ab590	new	SaseEncVad VAD API (no string): gets the halfword +0x1a; no caller	apache-proto-check-g43	2026-12-17		
0x4ab5e0	new	SaseEncVad VAD API (no string): sets the halfword +0x18; caller the game 0x395190	apache-proto-check-g43	2026-12-17		
0x4ab630	new	SaseEncVad VAD API (no string): gets the halfword +0x18; no caller	apache-proto-check-g43	2026-12-17		
0x4ab680	new	SaseEncVad VAD API (no string): gets the halfword +0x1c (the decision, it seems); caller the game 0x3950e0	apache-proto-check-g43	2026-12-17		
0x4ab6d0	new	SaseEncVad VAD API (no string): sets the enable byte +0x1e; caller the game 0x395120	apache-proto-check-g43	2026-12-17		
0x4ab720	new	SaseEncVad VAD API (no string): clears +0x14 and the enable byte +0x1e; caller the game 0x395120	apache-proto-check-g43	2026-12-17		
0x4ab770	new	SaseEncVad VAD API (no string): sets the halfword +0x16; caller the game 0x395190	apache-proto-check-g43	2026-12-17		
0x4ab7c0	new	SaseEncVad VAD API (no string): gets the halfword +0x16; no caller	apache-proto-check-g43	2026-12-17		
0x4ab810	new	SaseEncVad VAD API (no string): sets the halfword +0x14; caller the game 0x395190	apache-proto-check-g43	2026-12-17		
0x4ab860	new	SaseEncVad VAD API (no string): gets the halfword +0x14; caller the game 0x3950e0	apache-proto-check-g43	2026-12-17		
0x4ab8b0	new	SaseEncVad VAD (no string): frame level in decibels through pow (double arithmetic); caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4aba28	new	SaseEncVad VAD (no string): smoothed level tracking (factor 0.96875); caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abb48	new	SaseEncVad VAD (no string): an update over a history of 84 values, it seems; caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abbb0	new	SaseEncVad VAD (no string): returns the float +4 of a sub-state; caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abbb8	new	SaseEncVad VAD (no string): creates a sub-state through the allocator hook; caller the VAD create 0x4ab408	apache-proto-check-g43	2026-12-17		
0x4abc30	new	SaseEncVad VAD (no string): frees it; caller the VAD destroy 0x4ab4b8	apache-proto-check-g43	2026-12-17		
0x4abca0	new	SaseEncVad VAD (no string): the decision logic, thresholds 0.25..1.125 over the tracked levels; caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abe50	new	SaseEncVad VAD (no string): a threshold update (362.0); caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abeb8	new	SaseEncVad VAD (no string): a threshold update (42.5); caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4abf48	new	SaseEncVad VAD (no string): adds a level in double precision and clamps it (32700); caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4ac070	new	SaseEncVad VAD (no string): compares a level with the double 0.45 (dpcmp) when the state flags match; caller 0x4ab280	apache-proto-check-g43	2026-12-17		
0x4ac0e0	new	SaseEncVad VAD (no string): creates a second sub-state (24 entries initialised) through the allocator hook; caller the VAD create 0x4ab408	apache-proto-check-g43	2026-12-17		
0x4ac190	new	SaseEncVad VAD (no string): frees it; caller the VAD destroy 0x4ab4b8	apache-proto-check-g43	2026-12-17		
0x4ac1d0	new	SaseDec voice decoder, AskToEnvInline.c (line 90: pfASK), inside the DecSC.c object (it uses DecSC.c's data 0x5449e0 and 0x544ee4): spectral envelope from the arcsine coefficients (0x4ac548, 0x4ac420, libtran.c FFT 0x4a7820, PostFilt.c 0x4a88a8, 0x4ac5e0); callers the frame decoders 0x4acab8, 0x4acce0	apache-proto-check-g43	2026-12-17		
0x4ac420	new	SaseDec, DecSC.c object (no string): cepstrum of the LPC filter, 44 terms by the LPC recursion over 12 coefficients, weighted by the table 0x544750 (1/(2k ln 2)); caller 0x4ac1d0	apache-proto-check-g43	2026-12-17		
0x4ac548	new	SaseDec, DecSC.c object (no string): order-12 recursion from reflection to direct-form coefficients; caller 0x4ac1d0	apache-proto-check-g43	2026-12-17		
0x4ac5e0	new	SaseDec, DecSC.c object (no string): resamples the 65-point envelope by a warp factor; caller 0x4ac1d0	apache-proto-check-g43	2026-12-17		
0x4ac680	new	SaseDec, DecSC.c object (no string): reads a bit field from the packet (the decoder's bit unpacker); callers 0x4acab8, 0x4acce0	apache-proto-check-g43	2026-12-17		
0x4ac758	new	SaseDec, DecSC.c object (no string): creates the decoder state (pMemBlkD) and SWSynth.c's state 0x4af630 through the allocator hook, sets defaults (80, 100); caller the decoder create 0x4ae890	apache-proto-check-g43	2026-12-17		
0x4ac8c0	new	SaseDec, DecSC.c object (no string): dequantises a frame's parameters (expf, libquan.c 0x4a3fb8, the constants of the pitch rule 0x4a8128 again); callers 0x4acab8, 0x4acce0	apache-proto-check-g43	2026-12-17		
0x4acab8	new	SaseDec, DecSC.c object (no string): decodes one frame, path 1 (FFT reload 0x4aa6e8, unpacking 0x4ac680, 0x4ac8c0, envelope 0x4ac1d0, synthesis 0x4aee50); caller 0x4adb88	apache-proto-check-g43	2026-12-17		
0x4acce0	new	SaseDec, DecSC.c object (no string): decodes one frame, path 2 (synthesis 0x4aef40); callers 0x4adce8, 0x4ae150	apache-proto-check-g43	2026-12-17		
0x4acf10	new	SaseDec, DecSC.c object (no string): frees the decoder state and SWSynth.c's state (0x4af698); caller the decoder destroy 0x4ae928	apache-proto-check-g43	2026-12-17		
0x4acfd8	new	SaseDec, DecSC.c (line 526: pMemBlkD): setter, a float at +0x1c of the decoder state; no caller	apache-proto-check-g43	2026-12-17		
0x4ad028	new	SaseDec, DecSC.c (line 540): setter, a float at +0x20; API wrapper 0x4aea68	apache-proto-check-g43	2026-12-17		
0x4ad078	new	SaseDec, DecSC.c (line 554): setter, a float at +0x24; API wrapper 0x4aeab8	apache-proto-check-g43	2026-12-17		
0x4ad0c8	new	SaseDec, DecSC.c (line 568): setter, a float at +0x28; API wrapper 0x4aeb08	apache-proto-check-g43	2026-12-17		
0x4ad118	new	SaseDec, DecSC.c object (no string): the decoder's copy of the encoder's pitch rule 0x4a8128 (ratio 1.25, limit 30); no caller	apache-proto-check-g43	2026-12-17		
0x4ad1d0	new	SaseDec, DecSC.c object (no string): synthesis through the inverse FFT 0x4aa8c0 to 16-bit samples; caller SWSynth.c 0x4af0e0	apache-proto-check-g43	2026-12-17		
0x4ad3f0	new	SaseDec, DecSC.c object (no string): synthesis through the libtran.c FFT 0x4a6730 to 16-bit samples; caller 0x4adce8	apache-proto-check-g43	2026-12-17		
0x4ad748	new	SaseDec, DecSC.c object (no string): the same for decode path 3; caller 0x4ae150	apache-proto-check-g43	2026-12-17		
0x4adb88	new	SaseDec, DecSC.c object (no string): decode, path 1: checks the decoder handle (0xface, type 11; errors 6100, 6115) and the packet descriptor (6125..6170), decodes frame by frame with 0x4acab8; caller the API 0x4ae828	apache-proto-check-g43	2026-12-17		
0x4adce8	new	SaseDec, DecSC.c object (no string): decode, path 2 (0x4acce0, synthesis 0x4ad3f0); caller the API 0x4ae840	apache-proto-check-g43	2026-12-17		
0x4ae150	new	SaseDec, DecSC.c object (no string): decode, path 3 (0x4acce0, synthesis 0x4ad748); caller the API 0x4ae868	apache-proto-check-g43	2026-12-17		
0x4ae728	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): fills the codec's description block, version "SC.01.01.00" (string 0x544ee8, in DecSC.c's data), 8000 Hz, 160-sample frames, 3200 (bit/s, it seems) and frame sizes; caller the game 0x395530	apache-proto-check-g43	2026-12-17		
0x4ae828	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): decode through path 1 0x4adb88 (tail call, third argument null); caller the game 0x3953a0	apache-proto-check-g43	2026-12-17		
0x4ae840	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): decode through path 2 0x4adce8 (extra arguments null); no caller	apache-proto-check-g43	2026-12-17		
0x4ae868	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): decode through path 3 0x4ae150 (extra arguments null); no caller	apache-proto-check-g43	2026-12-17		
0x4ae890	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): create, allocates the 48-byte handle (0xface, type 11) and the decoder state 0x4ac758, counts instances (0x558bc0); error 6000; caller the game 0x395530	apache-proto-check-g43	2026-12-17		
0x4ae928	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): destroy (0x4acf10), frees the handle, counts down; callers the game 0x3954d0, the create 0x4ae890	apache-proto-check-g43	2026-12-17		
0x4ae9b8	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): returns the state byte +0x40 through a pointer; caller the game 0x3953a0	apache-proto-check-g43	2026-12-17		
0x4ae9d0	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): checks a packet descriptor (6125..6170) and clears its buffer through the memset hook; no caller	apache-proto-check-g43	2026-12-17		
0x4aea68	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): checks the handle (type 11, error 6115) and calls the DecSC.c setter 0x4ad028; no caller	apache-proto-check-g43	2026-12-17		
0x4aeab8	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): checks the handle and calls the DecSC.c setter 0x4ad078; no caller	apache-proto-check-g43	2026-12-17		
0x4aeb08	new	SaseDec decoder API, after DecSC.c's functions, before SetAmps.c (no string): calls the DecSC.c setter 0x4ad0c8 without a check and returns 6503; no caller	apache-proto-check-g43	2026-12-17		
0x4aeb28	new	SaseDec, SetAmps.c (lines 140-171: pfEnv, pfPhase, fWarpedFreq >= 0, sIndex < CSENV_NFFT_2; printf "a mess in SetAmp"): harmonic amplitudes and phases from the envelope on the warped frequency scale; callers SWSynth.c 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4aedf0	new	SaseDec, SetAmps.c by position and constants (no string): the frequency warping SetAmps uses (97, 1.40234, 1.78906, 1.26953); no caller	apache-proto-check-g43	2026-12-17		
0x4aee50	new	SaseDec, between SetAmps.c and SWSynth.c (no string): synthesis front of decode path 1 (160 samples, 0.75) into SWSynth.c 0x4af0e0; caller the frame decoder 0x4acab8	apache-proto-check-g43	2026-12-17		
0x4aef40	new	SaseDec, between SetAmps.c and SWSynth.c (no string): the same for path 2 into 0x4af398; caller 0x4acce0	apache-proto-check-g43	2026-12-17		
0x4af040	new	SaseDec, SWSynth.c (line 359: "*plSeed != 0"): Park-Miller random number (16807) on a seed; no caller	apache-proto-check-g43	2026-12-17		
0x4af0e0	new	SaseDec, SWSynth.c (lines 166-168: hHFRegenMblk, psSynSpeech, pfMemBuffer, plUVPhaseRandSeed): sine-wave synthesis of a frame, path 1 (SetAmps.c 0x4aeb28, 0x4af6d8, 0x4af770, 0x4af888, 0x4af988, 0x4afa70, 0x4afb80, the FFT synthesis 0x4ad1d0); caller 0x4aee50	apache-proto-check-g43	2026-12-17		
0x4af398	new	SaseDec, SWSynth.c (lines 273-275, the same names): sine-wave synthesis, path 2; caller 0x4aef40	apache-proto-check-g43	2026-12-17		
0x4af630	new	SaseDec, SWSynth.c by position (no string): creates the 12-byte high-frequency-regeneration state (5.0) through the allocator hook; caller the decoder state create 0x4ac758	apache-proto-check-g43	2026-12-17		
0x4af698	new	SaseDec, SWSynth.c by position (no string): frees it; caller 0x4acf10	apache-proto-check-g43	2026-12-17		
0x4af6d8	new	SaseDec, SWSynth.c by position (no string): a gain through log2 0x4aa498; callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4af770	new	SaseDec, SWSynth.c (lines 437, 438: pvHFRegenMblk, pfOnsetPhase): onset phases (2 pi and 1/(2 pi) constants); callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4af888	new	SaseDec, SWSynth.c by position (no string): phase computation with exp2 0x4aa510 (1/pi, 1/(2 pi)); callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4af988	new	SaseDec, SWSynth.c by position (no string): a synthesis loop helper; callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4afa70	new	SaseDec, SWSynth.c (line 359: "*plSeed != 0"): fills a vector with Park-Miller random numbers (16807), the unvoiced phases; callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4afb80	new	SaseDec, SWSynth.c by position (no string): scales a vector down when its sum exceeds 32767; callers 0x4af0e0, 0x4af398	apache-proto-check-g43	2026-12-17		
0x4afc08	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the allocate hook (default calloc 0x420fb0), refused with 6220 while an encoder or decoder exists (count 0x558bc0); caller the game 0x395530	apache-proto-check-g43	2026-12-17		
0x4afc28	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the free hook (default free 0x424028), refused with 6220 while instances exist; caller the game 0x395530	apache-proto-check-g43	2026-12-17		
0x4afc48	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the memset hook (default memset 0x424d58); no caller	apache-proto-check-g43	2026-12-17		
0x4afc58	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the memcpy hook (default memcpy 0x424ba0); no caller	apache-proto-check-g43	2026-12-17		
0x4afc68	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the cos hook (default cos 0x1a7e90); no caller	apache-proto-check-g43	2026-12-17		
0x4afc78	new	codec hook setters, after SaseDec (no string; their small data 0x558ba8..0x558bc0 follows rFft2G.c's 0x558ba4): sets the sin hook (default sin 0x1a8478); no caller	apache-proto-check-g43	2026-12-17		
```
