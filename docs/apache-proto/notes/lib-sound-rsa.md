# Stage 2: the sound, USB-audio, RSA and push-to-talk libraries (2026-12-13)

Lists `(provider: 989snd)`, `(provider: lgAud)`, `(provider: RSA)` and `(provider: libptt)`, each
unsplit (list a), from `python tools/release/compare.py --lane apache-proto` at HEAD dacbfb50.
Checked by `apache-proto-check-snd`, who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| 989snd | 32 | 15 | 0 | 2 | 0 |
| lgAud | 2 | 24 | 0 | 2 | 0 |
| RSA | 8 | 20 | 8 | 38 | 12 |
| libptt | 0 | 0 | 0 | 0 | 64 |

Every non-exact row was checked, not only the uncertain and sampled ones. Exact rows were counted,
not read; the caller cross-check below covers them too. Evidence used, in this order: the call
sites in already paired callers (both images scanned for `jal`/`j` and loaded code addresses);
the IOP command number of each 989snd wrapper and the RPC function number of each lgAud wrapper;
the ordered list of paired callees; strings; the slot between paired neighbours; float constants
and shared data tables (libptt). Disassembly came from the tools' decoder on both executables.
Ghidra was not needed. Scratch scripts are in the checker's folder under `build/apache-proto/`.

## Checked rows

"S2" is the SOCOM 2 prototype, "S1" the SOCOM 1 release. Similarity is the tool's.

### 989snd

Each wrapper sends one IOP command through `snd_SendIOPCommand*`; the number is the identity.

| S2 | S1 symbol | tool | verdict | reason |
|---|---|---|---|---|
| 0x340e40 | 0x300c40 `snd_StartMovieSound` | deviating 0.615, below-line | confirmed | command 62; caller `audioDecStart` on both |
| 0x340ea0 | 0x300c90 `snd_InitMovieSound` | deviating 0.643 (position), below-line | confirmed | command 59; caller `audioDecCreate` |
| 0x340fd0 | 0x300dc0 `snd_StreamSafeCdSync` | deviating 0.340, below-line | confirmed | callers `CSnd::LoadBank`, `CFileCD::Read`; `FlushCache` became `InvalidDCache` |
| 0x3410c0 | 0x300e70 `snd_StreamSafeCdRead` | deviating 0.524, below-line | confirmed | command 56; caller `CFileCD::Read` |
| 0x341210 | 0x300f80 `snd_PlayVAGStreamByLoc_CB` | deviating 0.566, below-line | confirmed | command 44 (payload 28 to 32 bytes); caller `StreamSoundVolPan` |
| 0x341280 | 0x300ff0 `snd_CloseVAGStreaming` | deviating 0.435, below-line | confirmed | command 53; caller `CSnd::Close` |
| 0x3413b0 | 0x301100 `snd_InitVAGStreamingEx` | deviating 0.444, below-line | confirmed | command 42 (one more argument); callers `Open`, `UIOpen`, `NetOpen` |
| 0x341520 | 0x301260 `snd_SendIOPCommandNoWait` | deviating 0.595, below-line | confirmed | its strings; S1's 25 callers, plus the two new wrappers below |
| 0x3418c0 | 0x3015f0 `snd_SendIOPCommandAndWait` | deviating 0.556, below-line | confirmed | "RPC collision" string; the same 13 callers |
| 0x341db0 | 0x301aa0 `snd_SoundIsStillPlaying_CB` | deviating 0.833 (sampled) | confirmed | command 25; caller `CSndInstance::Tick` |
| 0x342100 | 0x301d80 `snd_BankLoadByLoc` | deviating 0.615, below-line | confirmed | "snd_BankLoadByLoc: CD BUSY!" and in-progress strings; caller `LoadBank` |
| 0x3422d0 | 0x301ef0 `snd_BankLoad` | deviating 0.359, below-line | confirmed | "snd_BankLoad: Load already in progress!"; caller `LoadBank`; the debug dump is gone |
| 0x342420 | 0x302220 `snd_StopSoundSystem` | deviating 0.295, slot-only, below-line | confirmed | command 1 and the same flag cleared; caller `IOPRebootHandler` (0x346a00) on both; the flush loops were dropped |
| 0x342450 | 0x3022f0 `snd_FlushSoundCommands` | deviating 0.592, below-line | confirmed | the same callers; string |
| 0x342840 | 0x302670 `snd_StartSoundSystem` | deviating 0.486, below-line | confirmed | "989snd.c:%d" line tags (109/129 to 175/196); callers `CSnd::Init`, `IOPRebootHandler` |
| 0x341f90 | - | new | confirmed new | sends command 100 (one int, no wait); S1 has no command 100 |
| 0x341fc0 | - | new | confirmed new | sends command 78 (three ints, no wait); S1 has no command 78 |

All 22 exact rows that send a command send the same number on both sides.

### lgAud

Each wrapper calls `sceSifCallRpc` with one function number; the number is the identity.

| S2 | S1 symbol | tool | verdict | reason |
|---|---|---|---|---|
| 0x41d978 | 0x3d4f40 `lgAudInit` | deviating 0.710 (sampled) | confirmed | RPC 16; callers `HeadsetAudioInit`, `SidInit`; S2 prints "lgAudInit version 1.08.002" |
| 0x41dda0 | 0x3d5260 `lgAudEnumerate` | deviating 0.744 (sampled) | confirmed | RPC 1; strings |
| 0x41df78 | 0x3d5430 `lgAudOpen` | deviating 0.600, below-line | confirmed | RPC 2; strings; caller `openmic` |
| 0x41e0e8 | 0x3d5598 `lgAudClose` | deviating 0.623, below-line | confirmed | RPC 3; caller `closemic` |
| 0x41e1c0 | 0x3d5670 `lgAudRead` | deviating 0.609 (position), below-line | confirmed | RPC 8; strings |
| 0x41e338 | 0x3d57d8 `lgAudWrite` | deviating 0.543 (position), below-line | confirmed | RPC 9; strings |
| 0x41e628 | 0x3d5940 `lgAudGetMixer` | deviating 0.534 (position), below-line | confirmed | RPC 11; strings |
| 0x41e750 | 0x3d5a60 `lgAudSetMixer` | deviating 0.521 (position), below-line | confirmed | RPC 12; string |
| 0x41e870 | 0x3d5b78 `lgAudGetRemainingPlaybackBytes` | deviating 0.649 (position), below-line | confirmed | RPC 19; string |
| 0x41e958 | 0x3d5c58 `lgAudGetAvailableRecordingBytes` | deviating 0.649 (position), below-line | confirmed | RPC 18; string |
| 0x41ea40 | 0x3d5d38 `lgAudStartRecording` | deviating 0.623, below-line | confirmed | RPC 4; caller `startrecording` |
| 0x41eb18 | 0x3d5e10 `lgAudStopRecording` | deviating 0.623, below-line | confirmed | RPC 5; caller `stoprecording` |
| 0x41ebf0 | 0x3d5ee8 `lgAudStartPlayback` | deviating 0.623 (position), below-line | confirmed | RPC 6 |
| 0x41ecc8 | 0x3d5fc0 `lgAudStopPlayback` | deviating 0.623 (position), below-line | confirmed | RPC 7 |
| 0x41eda0 | 0x3d6098 `lgAudResumePlayback` | deviating 0.623 (position), below-line | confirmed | RPC 17 |
| 0x41ee78 | 0x3d6170 `lgAudSetPlaybackVolume` | deviating 0.607 (position), below-line | confirmed | RPC 13 |
| 0x41ef78 | 0x3d6260 `lgAudSetRecordingVolume` | deviating 0.607, below-line | confirmed | RPC 14; caller `openmic` |
| 0x41f078 | 0x3d6350 `lgAudPrepareForReboot` | deviating 0.545 (position), below-line | confirmed | RPC 20; strings; now refuses while an async call runs; no caller left in S2 |
| 0x41f1b8 | 0x3d6468 `fnReadEndFunc` | deviating 0.351, below-line | confirmed | the completion callback `lgAudARead` passes on both |
| 0x41f238 | 0x3d64d0 `lgAudARead` | deviating 0.719 | confirmed | RPC 8, asynchronous |
| 0x41f378 | 0x3d65f8 `fnWriteEndFunc` | deviating 0.500, below-line | confirmed | the callback `lgAudAWrite` passes (and the new `lgAudAWriteVag`) |
| 0x41f3d0 | 0x3d6640 `lgAudAWrite` | deviating 0.503 (position), below-line | confirmed | RPC 9, asynchronous; strings |
| 0x41f6a0 | 0x3d6788 `fnCheckDeviceChangeEndFunc` | deviating 0.429, below-line | confirmed | the callback `lgAudAEnumHint` passes |
| 0x41f6f8 | 0x3d67d8 `lgAudAEnumHint` | deviating 0.871 (sampled) | confirmed | RPC 15; strings |
| 0x41e4b0 | - | new | confirmed new | `lgAudWriteVag` (its own strings); RPC 21; no caller |
| 0x41f538 | - | new | confirmed new | `lgAudAWriteVag` (its own strings); RPC 21 asynchronous, passes `fnWriteEndFunc`; no caller |

### RSA

| S2 | S1 symbol | tool | verdict | reason |
|---|---|---|---|---|
| 0x46a1d8 | 0x408700 `lintSetSmallValue` | deviating 0.255, below-line | confirmed | the same body with registers renamed; callers QUO, QRMOD, EMOD_Montgomery, MULT, XMOD at their places |
| 0x46a2a8 | - | new | corrected to 0x4087cc `IsZero` | same slot (after IsEven), same 56-byte body; callers are the pairs of S1's (GCD x2, RSAGenerateKeyPair, ...FromTable) |
| 0x46a2e0 | 0x408804 `IsOne` | deviating 0.526, below-line | confirmed | callers lintIsbSPRP x2, LucasTest x2 |
| 0x46a330 | 0x40884c `IsEqual` | unsure 0.242 | confirmed, deviating | the same loop; caller lintIsbSPRP x2 at the same places |
| 0x46a378 | 0x40888c `lintGetBit` | deviating 0.556, below-line | confirmed | `and`/`sltu` body; callers lintIsbSPRP, EMOD_Montgomery x5 |
| 0x46a3a0 | 0x4088b0 `lintSetBit` | deviating 0.222, below-line | confirmed | `or` body, registers renamed; callers QUO, QRMOD, EMOD_Montgomery, lintPrime |
| 0x46a3c8 | - | new | corrected to 0x4088d4 `lintClearBit` | same slot, same `nor`/`and` body, 40 bytes; no caller on either side |
| 0x46a3f0 | 0x4088fc `lintIncrement` | unsure 0.333 | confirmed, deviating | callers lintPrime x3, EMOD_Montgomery x2, lintPickTablePrime |
| 0x46a440 | 0x408954 `lintDecrement` | unsure 0.406 | confirmed, deviating | first call of lintIsbSPRP and of LucasTest |
| 0x46a4b8 | - | new | corrected to 0x4089e0 `lintAdd` | same slot; only call lintAddIP; 384 against 380 bytes; no caller on either side |
| 0x46a638 | - | new | corrected to 0x408b5c `lintSub` | same slot; only call lintSubIP; callers the two key generators |
| 0x46a7b8 | - | new | corrected to 0x408cd8 `MOD` | same slot; only call MODIP; callers EMOD and lintPrime (their pairs) |
| 0x46a938 | 0x408e54 `QUO` | deviating 0.703 (sampled) | confirmed | the same 10 callees in order |
| 0x46ac48 | 0x409150 `QRMOD` | deviating 0.702 | confirmed | the same 10 callees in order |
| 0x46aeb0 | - | new | corrected to 0x4093a0 `GCD` | same slot; calls MODIP, IsZero, MODIP, IsZero as S1; callers lintPrime x2 |
| 0x46b1b8 | - | new | corrected to 0x4096b4 `EMOD` | same slot; lintGetBits, MOD, lintSetSmallValue, XMOD, XMOD in order (IsZero and an assert added); now called by EMOD_Montgomery |
| 0x46b438 | 0x409864 `lintIsbSPRP` | deviating 0.706 (sampled) | confirmed | the same 9 callees in order |
| 0x46b630 | 0x409a5c `LucasTest` | deviating 0.810 (sampled) | confirmed | the same 7 callees in order |
| 0x46b780 | - | new | corrected to 0x409bac `lintRandomize` | same slot; setNewSeed, randomMT x2; caller lintPrime |
| 0x46b880 | - | new | corrected to 0x409c8c `lintPrime` | same slot; all 17 calls one for one in order; callers the key generator x2 |
| 0x46ba58 | 0x409f20 `lintKeepLowBits` | unsure 0.444 | confirmed, deviating | the same mask-and-clear loop; EMOD_Montgomery x6 |
| 0x46bac0 | 0x409f70 `EMOD_Montgomery` | deviating 0.311, below-line | confirmed | S1's 53 calls in order, with IsZero, IsEven and EMOD calls (and two asserts) added after the first two (an even-modulus fallback, by reading); callers lintIsbSPRP, LucasTest, RSADecryptBlock |
| 0x46c210 | 0x40a588 `lintGetBits` | deviating 0.588, below-line | confirmed | the same 17 call sites in paired callers |
| 0x46c478 | 0x40a800 `ShiftRight` | deviating 0.892 | confirmed | callers |
| 0x46c5b0 | 0x40a940 `ShiftLeft` | deviating 0.882 (sampled) | confirmed | callers QUO, QRMOD, EMOD_Montgomery x2 |
| 0x46c6fc | 0x40aaa0 `lintAddIP` | deviating 0.909 | confirmed | callers |
| 0x46c780 | 0x40ab28 `lintAddIPBits` | deviating 0.886 | confirmed | EMOD_Montgomery x5 |
| 0x46c81c | 0x40abcc `lintSubIP` | deviating 0.909 (sampled) | confirmed | callers |
| 0x46c8a0 | 0x40ac54 `lintSubIPBits` | deviating 0.886 (sampled) | confirmed | EMOD_Montgomery x2 |
| 0x46d110 .. 0x46da20 | - | new (26 rows) | confirmed new, not RSA | see New and removed: an MD5 block and Medius list/object helpers inserted between XMOD and lintPickTablePrime |
| 0x46da70 | 0x40b4c8 `lintPickTablePrime` | deviating 0.810 (sampled) | confirmed | setNewSeed, randomMT, lintIncrement; caller the table key generator x2 |
| 0x46dc68 | 0x40b688 `RCInitialize` | unsure 0.282 | confirmed, deviating | the same key schedule (step 3, key index mod 64); caller `KM_SetGameSessionKey` x2 |
| 0x46dcf8 | 0x40b718 `RCSaltyInitialize` | unsure 0.207 | confirmed, deviating | callers `KM_Encrypt` x2, `KM_Decrypt` x2 |
| 0x46dde0 | 0x40b800 `RCEncrypt` | unsure 0.145 | confirmed, deviating | the same stream cipher (i += 5); caller `KM_Encrypt` |
| 0x46de88 | 0x40b8a8 `RCDecrypt` | unsure 0.095 | confirmed, deviating | as RCEncrypt; caller `KM_Decrypt` |
| 0x46df30 | - | new | corrected to 0x40b950 `RSAGenerateKeyPair` | S1's 29 calls in order (lintPrime, lintSub, IsZero through their pairs) but for two spots: a set-and-add became lintIncrement, one lintSetSmallValue added; called by `KM_GenerateRSAKeyPair` (0x4730b8) |
| 0x46e310 | - | new | corrected to 0x40bd9c `RSAGenerateKeyPairFromTable` | as above with lintPickTablePrime x2 |
| 0x46e6e8 | - | new | corrected to 0x40c1dc `RSAEncryptBlock` | slot before RSADecryptBlock; passes a fixed table address and tail-jumps to RSADecryptBlock as S1 calls it |
| 0x46e710 | 0x40c208 `RSADecryptBlock` | deviating 0.512, below-line | confirmed | memset x3, EMOD_Montgomery; callers RSADecrypt and RSAEncryptBlock |
| 0x46e9a8 | 0x40c4a0 `RSAEncrypt` | deviating 0.500, below-line | confirmed | tail call to RSADecrypt; caller `KM_Encrypt` |
| 0x46e9d8 | 0x40c4d4 `RSADecrypt` | deviating 0.676, below-line | confirmed | calls RSADecryptBlock; callers RSAEncrypt, `KM_Decrypt` |
| - | 0x4087cc, 0x4088d4, 0x4089e0, 0x408b5c, 0x408cd8, 0x4093a0, 0x4096b4, 0x409bac, 0x409c8c, 0x40b950, 0x40bd9c, 0x40c1dc | removed (12) | all corrected | paired above |

### libptt

The push-to-talk client and server (23 functions) are gone; the LPC-10 codec (41 functions) is
in SOCOM 2, rebuilt inside the Medius voice code (see the answer below). The codec rows are paired
through `analys_`, whose 14 callees S2's 0x48f1d8 calls in the same order, and through `synths_`
and `decode_`, whose callees also map one for one; float constants confirm most of them.

| S1 | symbol | verdict | S2 | reason |
|---|---|---|---|---|
| 0x432890 .. 0x432e60 | `PTTServer_Init`, `_Shutdown`, `_IsNewCallOk`, `_PTTServer_SyncCallback`, `_Sync`, `_QueryWANAddress`, `_Start`, `_Stop`, `_PermitWANAddress` (9) | removed, confirmed | - | `pttsrvr.irx` is no longer loaded (`zNetLoadIRX` 0x392b60 lists every other module but not the two PTT ones); none of their strings is in S2; the only outside callers, `CZNetVoice`, are removed |
| 0x437b10 .. 0x4389a0 | `PTT_ReleaseTalk`, `PushToTalk`, `SetChannel`, `LeaveGame`, `JoinGame`, `QueryWANAddress`, `Status`, `Sync`, `_PTT_SyncCallback`, `Heartbeat`, `HeartbeatPrepare`, `_PTT_HeartbeatCallback`, `Destroy`, `Init` (14) | removed, confirmed | - | the same for `pttclnt.irx` |
| 0x432fc0 | `analys_` | corrected | 0x48f1d8 | 14 callees in S1's order; caller the encoder frame 0x491148 |
| 0x433810 | `bsynz_` | corrected | 0x48f7b0 | third callee of synths_; sqrtf x2; constants 0.125, 8, 2000 |
| 0x434680 | `chanrd_` | removed, confirmed | - | wrapper inlined: the decoder frame calls chanwr_0_ with 1 |
| 0x4346b0 | `chanwr_` | removed, confirmed | - | wrapper inlined: the encoder frame calls chanwr_0_ with 0 |
| 0x4346e0 | `chanwr_0_` | corrected | 0x48fd10 | called by both frame functions, mode 0 and 1 |
| 0x435040 | `dcbias_` | corrected | 0x48fee0 | tenth callee of analys_ |
| 0x4351d0 | `decode_` | corrected | 0x4914c0 | ham84_ x2, median_ x3 in order; constant 0.9688; second call of the decoder frame |
| 0x435fd0 | `deemp_` | corrected | 0x48ff60 | fourth callee of synths_ |
| 0x4360b0 | `difmag_` | corrected | 0x490070 | tbdm_ calls it three times on both sides |
| 0x4361e0 | `dyptrk_` | corrected | 0x490170 | eighth callee of analys_; constants 0.75, 0.984375, 8, 128 |
| 0x436640 | `encode_` | corrected | 0x491d68 | third call of the encoder frame; constant 32768 |
| 0x436c80 | `energy_` | corrected | 0x4904b8 | eleventh callee of analys_; sqrtf |
| 0x436de0, 0x436e70, 0x436ed0 | `i_nint`, `r_sign`, `pow_ii` | removed, confirmed | - | f2c helpers; no S2 counterpart calls them (rounding by `cvt.w.s` inline) |
| 0x436f70 | `ham84_` | corrected | 0x490548 | decode_ calls it twice on both sides |
| 0x437030 | `hp100_` | corrected | 0x4905d0 | its four filter constants (0.8633, 0.9023, 1.8516, 1.9297) and its own statics; no caller in S2 (dead) |
| 0x437120 | `invert_` | corrected | 0x490ac0 | thirteenth callee of analys_; constants +-0.9961 |
| 0x437550 | `irc2pc_` | corrected | 0x490d38 | second callee of synths_; sqrtf |
| 0x4379b0 | `ivfilt_` | corrected | 0x490ea0 | fifth callee of analys_ |
| 0x438b80 | `lpc10_decode` | still unsure | (0x4912d8) | see Still unsure |
| 0x438c20 | `lpc10_encode` | still unsure | (0x491148) | see Still unsure |
| 0x438ce0 | `init_lpc10_decoder_state` | still unsure | (0x4908f8) | see Still unsure |
| 0x438ef0 | `create_lpc10_decoder_state` | removed, confirmed | - | S2 allocates one zeroed block for the whole codec (0x4910b8) |
| 0x438f30 | `init_lpc10_encoder_state` | still unsure | (0x4907b0) | see Still unsure |
| 0x4392d0 | `create_lpc10_encoder_state` | removed, confirmed | - | as above |
| 0x439310 | `lpfilt_` | corrected | 0x4920c8 | fourth callee of analys_; nine filter constants shared, 30 adds and 16 multiplies on both |
| 0x439600 | `median_` | corrected | 0x492368 | decode_ calls it three times on both sides |
| 0x439670 | `mload_` | corrected | 0x4923c8 | twelfth callee of analys_ (S1's body is unrolled) |
| 0x43a040 | `onset_` | corrected | 0x4925a0 | second callee of analys_; constants 1.6953, 63 |
| 0x43a3a0 | `pitsyn_` | corrected | 0x492800 | first callee of synths_; logf x2, expf, logf x3, expf in S1's order |
| 0x43b270 | `placea_` | corrected | 0x492fe0 | ninth callee of analys_ |
| 0x43b740 | `placev_` | corrected | 0x4932c0 | third callee of analys_ |
| 0x43ba10 | `preemp_` | corrected | 0x4934e8 | first callee of analys_; the same one-multiply loop (S1 unrolled nine times) |
| 0x43bb70 | `prepro_` | removed, confirmed | - | the encoder frame calls the new 0x4906a8 (a fixed-point high-pass over 180 16-bit samples) instead; hp100_ is no longer called |
| 0x43bbb0 | `random_` | removed, confirmed | - | no counterpart; bsynz_ no longer calls a function (inlined, a guess) |
| 0x43bc30 | `rcchk_` | corrected | 0x493540 | fourteenth callee of analys_; constant 0.9883 |
| 0x43bd50 | `synths_` | corrected | 0x493600 | pitsyn_, irc2pc_, bsynz_, deemp_ in order; constant 0.9883; third call of the decoder frame |
| 0x43c140 | `tbdm_` | corrected | 0x493840 | sixth callee of analys_; difmag_ x3 |
| 0x43c4e0 | `voicin_` | corrected | 0x493b38 | seventh callee of analys_; calls vparms_; constants 20, 63, 64 |
| 0x43cef0 | `vparms_` | corrected | 0x494478 | voicin_'s callee on both sides; constant 90 |

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line and unsure pairs are listed so that their flag is lifted.

```tsv
0x340e40	0x300c40	snd_StartMovieSound: IOP command 62; caller audioDecStart	apache-proto-check-snd	2026-12-13
0x340ea0	0x300c90	snd_InitMovieSound: IOP command 59; caller audioDecCreate	apache-proto-check-snd	2026-12-13
0x340fd0	0x300dc0	snd_StreamSafeCdSync: callers LoadBank, CFileCD::Read	apache-proto-check-snd	2026-12-13
0x3410c0	0x300e70	snd_StreamSafeCdRead: IOP command 56; caller CFileCD::Read	apache-proto-check-snd	2026-12-13
0x341210	0x300f80	snd_PlayVAGStreamByLoc_CB: IOP command 44; caller StreamSoundVolPan	apache-proto-check-snd	2026-12-13
0x341280	0x300ff0	snd_CloseVAGStreaming: IOP command 53; caller CSnd::Close	apache-proto-check-snd	2026-12-13
0x3413b0	0x301100	snd_InitVAGStreamingEx: IOP command 42; callers Open, UIOpen, NetOpen	apache-proto-check-snd	2026-12-13
0x341520	0x301260	snd_SendIOPCommandNoWait: strings; S1's 25 callers plus the two new wrappers	apache-proto-check-snd	2026-12-13
0x3418c0	0x3015f0	snd_SendIOPCommandAndWait: RPC collision string; the same 13 callers	apache-proto-check-snd	2026-12-13
0x342100	0x301d80	snd_BankLoadByLoc: its strings; caller LoadBank	apache-proto-check-snd	2026-12-13
0x3422d0	0x301ef0	snd_BankLoad: "Load already in progress" string; caller LoadBank	apache-proto-check-snd	2026-12-13
0x342420	0x302220	snd_StopSoundSystem: IOP command 1, same flag cleared; caller IOPRebootHandler	apache-proto-check-snd	2026-12-13
0x342450	0x3022f0	snd_FlushSoundCommands: the same callers; string	apache-proto-check-snd	2026-12-13
0x342840	0x302670	snd_StartSoundSystem: 989snd.c line tags; callers CSnd::Init, IOPRebootHandler	apache-proto-check-snd	2026-12-13
0x41df78	0x3d5430	lgAudOpen: RPC 2; strings; caller openmic	apache-proto-check-snd	2026-12-13
0x41e0e8	0x3d5598	lgAudClose: RPC 3; caller closemic	apache-proto-check-snd	2026-12-13
0x41e1c0	0x3d5670	lgAudRead: RPC 8; strings	apache-proto-check-snd	2026-12-13
0x41e338	0x3d57d8	lgAudWrite: RPC 9; strings	apache-proto-check-snd	2026-12-13
0x41e628	0x3d5940	lgAudGetMixer: RPC 11; strings	apache-proto-check-snd	2026-12-13
0x41e750	0x3d5a60	lgAudSetMixer: RPC 12; string	apache-proto-check-snd	2026-12-13
0x41e870	0x3d5b78	lgAudGetRemainingPlaybackBytes: RPC 19; string	apache-proto-check-snd	2026-12-13
0x41e958	0x3d5c58	lgAudGetAvailableRecordingBytes: RPC 18; string	apache-proto-check-snd	2026-12-13
0x41ea40	0x3d5d38	lgAudStartRecording: RPC 4; caller startrecording	apache-proto-check-snd	2026-12-13
0x41eb18	0x3d5e10	lgAudStopRecording: RPC 5; caller stoprecording	apache-proto-check-snd	2026-12-13
0x41ebf0	0x3d5ee8	lgAudStartPlayback: RPC 6; slot	apache-proto-check-snd	2026-12-13
0x41ecc8	0x3d5fc0	lgAudStopPlayback: RPC 7; slot	apache-proto-check-snd	2026-12-13
0x41eda0	0x3d6098	lgAudResumePlayback: RPC 17; string	apache-proto-check-snd	2026-12-13
0x41ee78	0x3d6170	lgAudSetPlaybackVolume: RPC 13; slot	apache-proto-check-snd	2026-12-13
0x41ef78	0x3d6260	lgAudSetRecordingVolume: RPC 14; caller openmic	apache-proto-check-snd	2026-12-13
0x41f078	0x3d6350	lgAudPrepareForReboot: RPC 20; strings	apache-proto-check-snd	2026-12-13
0x41f1b8	0x3d6468	fnReadEndFunc: the callback lgAudARead passes	apache-proto-check-snd	2026-12-13
0x41f378	0x3d65f8	fnWriteEndFunc: the callback lgAudAWrite passes	apache-proto-check-snd	2026-12-13
0x41f3d0	0x3d6640	lgAudAWrite: RPC 9 asynchronous; strings	apache-proto-check-snd	2026-12-13
0x41f6a0	0x3d6788	fnCheckDeviceChangeEndFunc: the callback lgAudAEnumHint passes	apache-proto-check-snd	2026-12-13
0x46a1d8	0x408700	lintSetSmallValue: same body, registers renamed; callers QUO, QRMOD, MULT, XMOD, EMOD_Montgomery	apache-proto-check-snd	2026-12-13
0x46a2a8	0x4087cc	IsZero: slot after IsEven; same body; callers GCD x2 and the key generators through their pairs	apache-proto-check-snd	2026-12-13
0x46a2e0	0x408804	IsOne: callers lintIsbSPRP x2, LucasTest x2	apache-proto-check-snd	2026-12-13
0x46a330	0x40884c	IsEqual: same loop; caller lintIsbSPRP x2	apache-proto-check-snd	2026-12-13
0x46a378	0x40888c	lintGetBit: same body; callers lintIsbSPRP, EMOD_Montgomery x5	apache-proto-check-snd	2026-12-13
0x46a3a0	0x4088b0	lintSetBit: same body, registers renamed; callers QUO, QRMOD, EMOD_Montgomery, lintPrime	apache-proto-check-snd	2026-12-13
0x46a3c8	0x4088d4	lintClearBit: slot; same nor/and body; no caller on either side	apache-proto-check-snd	2026-12-13
0x46a3f0	0x4088fc	lintIncrement: callers lintPrime x3, EMOD_Montgomery x2, lintPickTablePrime	apache-proto-check-snd	2026-12-13
0x46a440	0x408954	lintDecrement: first call of lintIsbSPRP and of LucasTest	apache-proto-check-snd	2026-12-13
0x46a4b8	0x4089e0	lintAdd: slot; only call lintAddIP	apache-proto-check-snd	2026-12-13
0x46a638	0x408b5c	lintSub: slot; only call lintSubIP; callers the key generators	apache-proto-check-snd	2026-12-13
0x46a7b8	0x408cd8	MOD: slot; only call MODIP; callers EMOD, lintPrime	apache-proto-check-snd	2026-12-13
0x46aeb0	0x4093a0	GCD: slot; MODIP, IsZero, MODIP, IsZero; callers lintPrime x2	apache-proto-check-snd	2026-12-13
0x46b1b8	0x4096b4	EMOD: slot; lintGetBits, MOD, lintSetSmallValue, XMOD x2 in order	apache-proto-check-snd	2026-12-13
0x46b780	0x409bac	lintRandomize: slot; setNewSeed, randomMT x2; caller lintPrime	apache-proto-check-snd	2026-12-13
0x46b880	0x409c8c	lintPrime: slot; all 17 calls in order; caller the key generator x2	apache-proto-check-snd	2026-12-13
0x46ba58	0x409f20	lintKeepLowBits: same loop; EMOD_Montgomery x6	apache-proto-check-snd	2026-12-13
0x46bac0	0x409f70	EMOD_Montgomery: S1's 53 calls in order; callers lintIsbSPRP, LucasTest, RSADecryptBlock	apache-proto-check-snd	2026-12-13
0x46c210	0x40a588	lintGetBits: the same 17 call sites in paired callers	apache-proto-check-snd	2026-12-13
0x46dc68	0x40b688	RCInitialize: same key schedule; caller KM_SetGameSessionKey x2	apache-proto-check-snd	2026-12-13
0x46dcf8	0x40b718	RCSaltyInitialize: callers KM_Encrypt x2, KM_Decrypt x2	apache-proto-check-snd	2026-12-13
0x46dde0	0x40b800	RCEncrypt: same stream cipher; caller KM_Encrypt	apache-proto-check-snd	2026-12-13
0x46de88	0x40b8a8	RCDecrypt: same stream cipher; caller KM_Decrypt	apache-proto-check-snd	2026-12-13
0x46df30	0x40b950	RSAGenerateKeyPair: S1's 29 calls in order through their pairs, two small changes; caller KM_GenerateRSAKeyPair	apache-proto-check-snd	2026-12-13
0x46e310	0x40bd9c	RSAGenerateKeyPairFromTable: as RSAGenerateKeyPair, lintPickTablePrime x2	apache-proto-check-snd	2026-12-13
0x46e6e8	0x40c1dc	RSAEncryptBlock: slot before RSADecryptBlock; tail call to it with a fixed table	apache-proto-check-snd	2026-12-13
0x46e710	0x40c208	RSADecryptBlock: memset x3, EMOD_Montgomery; callers RSADecrypt, RSAEncryptBlock	apache-proto-check-snd	2026-12-13
0x46e9a8	0x40c4a0	RSAEncrypt: tail call to RSADecrypt; caller KM_Encrypt	apache-proto-check-snd	2026-12-13
0x46e9d8	0x40c4d4	RSADecrypt: calls RSADecryptBlock; callers RSAEncrypt, KM_Decrypt	apache-proto-check-snd	2026-12-13
0x48f1d8	0x432fc0	analys_: its 14 callees in order; libptt's LPC-10 rebuilt in the Medius voice codec	apache-proto-check-snd	2026-12-13
0x48f7b0	0x433810	bsynz_: third callee of synths_; sqrtf x2	apache-proto-check-snd	2026-12-13
0x48fd10	0x4346e0	chanwr_0_: called by both codec frames, mode 0 and 1	apache-proto-check-snd	2026-12-13
0x48fee0	0x435040	dcbias_: tenth callee of analys_	apache-proto-check-snd	2026-12-13
0x4914c0	0x4351d0	decode_: ham84_ x2, median_ x3 in order; second call of the decoder frame	apache-proto-check-snd	2026-12-13
0x48ff60	0x435fd0	deemp_: fourth callee of synths_	apache-proto-check-snd	2026-12-13
0x490070	0x4360b0	difmag_: tbdm_ calls it three times	apache-proto-check-snd	2026-12-13
0x490170	0x4361e0	dyptrk_: eighth callee of analys_; constants 0.75, 0.984375, 8, 128	apache-proto-check-snd	2026-12-13
0x491d68	0x436640	encode_: third call of the encoder frame; constant 32768	apache-proto-check-snd	2026-12-13
0x4904b8	0x436c80	energy_: eleventh callee of analys_; sqrtf	apache-proto-check-snd	2026-12-13
0x490548	0x436f70	ham84_: decode_ calls it twice	apache-proto-check-snd	2026-12-13
0x4905d0	0x437030	hp100_: its four filter constants and statics; no caller left	apache-proto-check-snd	2026-12-13
0x490ac0	0x437120	invert_: thirteenth callee of analys_; constants +-0.9961	apache-proto-check-snd	2026-12-13
0x490d38	0x437550	irc2pc_: second callee of synths_; sqrtf	apache-proto-check-snd	2026-12-13
0x490ea0	0x4379b0	ivfilt_: fifth callee of analys_	apache-proto-check-snd	2026-12-13
0x4920c8	0x439310	lpfilt_: fourth callee of analys_; nine filter constants	apache-proto-check-snd	2026-12-13
0x492368	0x439600	median_: decode_ calls it three times	apache-proto-check-snd	2026-12-13
0x4923c8	0x439670	mload_: twelfth callee of analys_	apache-proto-check-snd	2026-12-13
0x4925a0	0x43a040	onset_: second callee of analys_; constants 1.6953, 63	apache-proto-check-snd	2026-12-13
0x492800	0x43a3a0	pitsyn_: first callee of synths_; logf/expf sequence in S1's order	apache-proto-check-snd	2026-12-13
0x492fe0	0x43b270	placea_: ninth callee of analys_	apache-proto-check-snd	2026-12-13
0x4932c0	0x43b740	placev_: third callee of analys_	apache-proto-check-snd	2026-12-13
0x4934e8	0x43ba10	preemp_: first callee of analys_; same loop	apache-proto-check-snd	2026-12-13
0x493540	0x43bc30	rcchk_: fourteenth callee of analys_; constant 0.9883	apache-proto-check-snd	2026-12-13
0x493600	0x43bd50	synths_: pitsyn_, irc2pc_, bsynz_, deemp_ in order	apache-proto-check-snd	2026-12-13
0x493840	0x43c140	tbdm_: sixth callee of analys_; difmag_ x3	apache-proto-check-snd	2026-12-13
0x493b38	0x43c4e0	voicin_: seventh callee of analys_; calls vparms_	apache-proto-check-snd	2026-12-13
0x494478	0x43cef0	vparms_: voicin_'s callee	apache-proto-check-snd	2026-12-13
```

All these are deviating. The other rows stand as the map has them (the 30 new and 32 removed rows
confirmed above keep their class).

## New and removed

New in these lists:

| S2 | what it does | name (basis) |
|---|---|---|
| 0x341f90 | 989snd: sends IOP command 100 with one int, no wait; called by `CSnd::Init` and both `IOPRebootHandler` copies | none (no string; S1 has no command 100) |
| 0x341fc0 | 989snd: sends IOP command 78 with three ints, no wait; same callers | none |
| 0x41e4b0 | lgAud: synchronous VAG write, RPC 21 | `lgAudWriteVag` (its strings) |
| 0x41f538 | lgAud: asynchronous VAG write, RPC 21 | `lgAudAWriteVag` (its strings) |
| 0x46d200 | stores the four MD5 initial words, zeroes the bit count | `MD5Init` (the constants; the reference interface's name, a guess at the spelling) |
| 0x46d240 | buffers input and calls the block transform (0x5365d0) | `MD5Update` (guess, by role) |
| 0x46d3a0 | pads, appends the length (encoder 0x537380), clears the context | `MD5Final` (guess, by role) |
| 0x46d110 | digest of one buffer (Init, Update, Final); called by Medius 0x4866b0 | none |
| 0x46d170 | digest of two buffers; called by Medius 0x4866b0 | none |
| 0x46d468, 0x46d4e0 | allocate (28 bytes, `rt_memory_allocate_init_zero`) and free a list node | none |
| 0x46d508 | unlink an object by id from a list, then destroy it (0x46d6b0) | none |
| 0x46d580, 0x46d5b0 | find by id (+0x34) in a circular list; count its elements | none |
| 0x46d5e8, 0x46d638 | allocate a 2144-byte object; create one and copy a 32-byte key into +0x20 | none |
| 0x46d6b0 | release four handles at +0x840..+0x84c of that object and free it | none |
| 0x46d768 | change a count at +0x30 and re-register through Medius 0x4559d8/0x469e50/0x469d20 | none |
| 0x46d7f0, 0x46d7f8, 0x46d808 | get, set and clear flag bits at +0x850 | none |
| 0x46d820 | look up or store an 8-byte entry in a table at +0x40 keyed by a halfword | none |
| 0x46d868, 0x46d8a8 | create an empty list head; clear and free one | none |
| 0x46d8d8, 0x46d958, 0x46d9b0, 0x46da20 | add an object unless its id is present; find a node by id; remove one; remove all | none |
| 0x46d9a0, 0x46d9a8 | return word +4 / word +0 (flagged copies; twins undecidable, only the name is in doubt) | none |

The 26 rows from 0x46d110 to 0x46da20 are not RSA: they sit between XMOD and lintPickTablePrime
(adjacent in S1), use the Medius runtime allocator, are called only from new Medius code
(0x454000..0x469f00, 0x4866b0), and are built by a different compiler (`beql`, unaligned
`ldl`/`ldr` copies). Their owner is open; the MD5 functions may belong to the RSA package. S1's
Medius had SHA-1 (`SHAInit` 0x413660, removed); S2 has MD5 and no SHA initial words.

Removed: the 23 PTT client and server functions, and from the codec `chanrd_`, `chanwr_`
(wrappers inlined), `i_nint`, `r_sign`, `pow_ii` (f2c helpers inlined), `prepro_` (replaced by the
fixed-point filter 0x4906a8), `random_` (inlined, a guess), `create_lpc10_encoder_state` and
`create_lpc10_decoder_state` (one allocation for the codec, 0x4910b8).

## The libptt answer

The push-to-talk library is not one thing in SOCOM 2:

- **The PTT client and server are gone.** `zNetLoadIRX` (0x392b60) loads the same network modules
  as S1 but not `pttclnt.irx` and `pttsrvr.irx`; no PTT string ("unable to bind to pttserver IOP
  module", the heartbeat and permit messages) is in the executable; their only outside callers,
  the `CZNetVoice` methods, are removed in the map. No `pttserver.cpp` string exists in
  `s2_proto.elf` (searched case-insensitively in the whole file); the voice strings it has are
  `headset.cpp`, `RUN\IRX\HEADSETO.IRX` (loaded by `RebootIOP` as in S1), `headset_controller`,
  `rt_lpc10 version: 1.00.0002`, `rt_lpc version: 1.00.0001` and asserts naming `NellyNull`.
- **The LPC-10 codec is present, rebuilt.** It sits in Medius's voice code at 0x48f1d8..0x494478,
  registered with the other codecs by 0x487918 (frame functions 0x491148 encode and 0x4912d8
  decode, reset 0x491108, create 0x4910b8, free 0x4910e0); its static data carries the
  `rt_lpc10` version string. The integer tables of S1's libptt data reappear byte for byte in S2
  (0x512aa8..0x512b9c and 0x53a3a8..0x53b998). The code is the same lpc10 source compiled
  without loop unrolling, f2c helpers inlined, so the tool's similarity stays at 0.2..0.45 and
  it left all 41 as removed and the S2 side as new without a module. 28 are paired above.
- **What replaced the rest**: S2 drives the headset through lgAud from new code
  (0x393990..0x394c10, string `headset_controller`) and moves voice packets through Medius;
  `Headset` (paired, deviating) remains.

## Still unsure

| S1 | symbol | candidate | why not settled |
|---|---|---|---|
| 0x438c20 | `lpc10_encode` | 0x491148 | 0x491148 makes lpc10_encode's calls (analys_, encode_, chanwr) but is the Medius codec's encode-frame entry (a table pointer of 0x487918): it converts 16-bit input, zeroes buffers and packs 54 bits into 7 bytes; whether lpc10_encode was inlined into it or extended in place is not shown |
| 0x438b80 | `lpc10_decode` | 0x4912d8 | the same for the decode frame (chanrd, decode_, synths_, then 0x490fd0 and float-to-16-bit conversion) |
| 0x438f30 | `init_lpc10_encoder_state` | 0x4907b0 | role only: reset of a state block, called first by 0x491108; its offsets (up to 0x31d0) do not match S1's encoder state (up to 0x2540) |
| 0x438ce0 | `init_lpc10_decoder_state` | 0x4908f8 | role only: tail-called second by 0x491108; offsets do not match either |

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 42 | not checked row by row; no conflict in the cross-check; all 22 exact 989snd wrappers send the same command | - |
| deviating | 59 | 59 | 0 |
| unsure | 8 | 8 counterparts right (now deviating) | 0 |
| new | 42 | 30 | 12 (RSA counterparts) |
| removed | 76 | 32 | 40 (12 RSA, 28 libptt); 4 left unsure |

The line of 0.70 on the deviating pairs of these lists (every row checked, not only the sample):

| band | pairs | right | wrong |
|---|---|---|---|
| below 0.30 | 3 | 3 | 0 |
| 0.30 to 0.50 | 8 | 8 | 0 |
| 0.50 to 0.70 | 32 | 32 | 0 |
| 0.70 and above | 16 (11 in the samples) | 16 | 0 |

The 8 unsure pairs (RSA) were all right: 5 below 0.30, 3 from 0.30 to 0.50.

- Sample: 44 sampled rows (989snd 14, lgAud 15, RSA 15), 0 wrong.
- Cross-check: 109 committed pairs compared by callers and loaded addresses; 49 differences
  looked at; 0 pairs wrong. The differences are callers that are themselves new or removed (the
  12 RSA corrections explain all RSA ones), the new headset layer calling lgAud, `CSnd` callers
  that moved (`FadeTo` to `FadeSounds`, `XferSectorsToCaller` gone, a new `IOPRebootHandler`
  call), and `lgAudPrepareForReboot` losing its caller.

What misled it:

- **Register allocation reads as change.** Byte-identical logic with renamed registers scores
  0.22..0.26 (lintSetSmallValue, lintSetBit, IsEqual); the operation similarity of the same rows
  is high. In these libraries "below-line" meant a compiler change, never a doubtful identity.
- **Unpaired caller chains.** The 12 RSA pairs it missed call only paired functions, in S1's
  order (lintPrime all 17 calls, RSAGenerateKeyPair 27 of 29), and sit in S1's order between paired
  neighbours, but their callers were unpaired too, so caller-to-callee propagation never reached
  them. Matching on the ordered list of paired callees would settle all 12.
- **A library recompiled and moved.** libptt's codec, rebuilt inside Medius without unrolling,
  scores 0.2..0.45 against its S1 bodies. Its byte-identical data tables and its call tree
  (analys_'s 14 callees) identify it; a data-anchor pass would have found it.
- **List range.** The RSA list holds 26 new functions that are not RSA (a Medius block between
  two RSA functions).

Hints for the Medius checker, not settled here: by the same call evidence, S1
`KM_AddSymmetricKey` 0x40dee4 looks like S2 0x472650 (calls RCInitialize twice), `KM_DigiSign`
0x40e2c4 like 0x472c78 (calls RSADecrypt), `KM_DigiVerify` 0x40e3a4 like 0x472d68 (calls
RSAEncrypt), `KM_GenerateRSAKeyPairFromTable` 0x40e71c like 0x4730f0 (tail call to the table key
generator); 0x473428 and 0x473958 are new variants of `KM_Encrypt`/`KM_Decrypt`.

One layout change shown by settled rows: the RC cipher context keeps its 256-byte table at +12
(was +6) and its two indices as words at +4 and +8 (were bytes at +4 and +5).

Not done: the exact rows were not read one by one; the 989snd commands 100 and 78 are not named;
the codec helpers outside these lists (0x4906a8, 0x4907b0, 0x4908f8, 0x490fd0, 0x4910b8..0x4912d8)
and the MD5 transform and encoder outside the code range (0x5365d0, 0x537380) were described, not
checked; the libptt pairs rest on call order, constants and floating-point profile, not on a
line-by-line reading.
