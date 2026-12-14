# Stage 2: Sony SDK lists (SOCOM 2 prototype lane, 2026-12-13)

Lists checked: `(provider: SCE)` list a (141 uncertain rows: 25 exact `identical-copy`, 29
deviating `below-line`, 7 unsure, 40 new, 40 removed; 15 sampled deviating rows; 605 exact rows
not listed), and the small lists `(provider: SCE libusbkb)` (5 uncertain, 10 sampled),
`(provider: SCE ezNetCnf)` (5 uncertain, 5 sampled), `(provider: SCE crt0)` (1 sampled) and
`(provider: SCE libinet)` (1 sampled). `libcdvd`, `libkernel`, `libnet` and `libnetb` hold
exact rows only and have no uncertain row. Pairing by `python tools/release/compare.py --lane
apache-proto` at commit dacbfb50; checked by `apache-proto-check-sce`, who did not write the
tool. Addresses: "SOCOM 2" is the prototype `s2_proto.elf` (the tool's "release"), "SOCOM 1"
is the release `SCUS_971.34` (the tool's "prototype"). Ghidra was used read-only for one
question (the ten functions in the data, below).

Evidence used, in this order: the RPC function number passed to `sceSifCallRpc` or `CallRpc`
(libmc, libinet; equal on both sides for every pair); strings used by exactly one function on
each side; the caller or the function that loads the address; the slot between exact
neighbours in an unbroken run with a constant address offset; the body.

## Checked rows

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 25 rows 0x197168 to 0x48aac8 | | exact, identical-copy | confirmed | twins of equal code (syscall stubs, empty `open`/`ioctl`, cache helpers, MPEG getters); each sits in an unbroken run of exact pairs with the same address offset on both sides (+0x3e400 kernel, +0x3e428 libmpeg, +0x3e508 SIF, +0x5a790 libnetb), so the order decides; callers agree where there are any |
| 0x196e30 | 0x158a40 `sceMpegAddBs` | deviating 0.667, below-line | confirmed | same rounding and `_sendDataToIPU` call, now returns 1 |
| 0x197108, 0x197120, 0x197138 | - | new | corrected to 0x158ce8 `sceMpegSetDefaultPtsGap`, 0x158d00 `sceMpegResetDefaultPtsGap`, 0x158d10 `sceMpegSetImageBuff` | the same three setters in the same order after `_dispatchMpegCbNodata`, same field stores; each now returns 1 |
| - | 0x158ce8, 0x158d00, 0x158d10 | removed | corrected (above) | |
| 0x196f50 | - | new | confirmed | sets +0x10a0, no counterpart |
| 0x197198 | 0x158d70 `sceSetPtm` | deviating 0.364, slot-only | confirmed | same stores, returns 1 |
| 0x198210, 0x198238 | 0x159de8 `_defStopDMA`, 0x159df8 `_defRestartDMA` | deviating 0.333 | confirmed | loaded by `sceMpegCreate`; the callee tells the twins apart |
| 0x198260, 0x1982d8 | 0x159e08 `setD3_CHCR`, 0x159e70 `setD4_CHCR` | deviating 0.370 | confirmed | callers `sceIpuStopDMA`/`RestartDMA`; channel register 0xb000 / 0xb400 |
| 0x19b940 | 0x15d4e0 `_request_rdata` | deviating 0.132 | confirmed | loaded by `sceSifInitRpc`; retry alarm added |
| 0x19b8e0 | - | new | confirmed | that retry alarm handler |
| 0x19c6b0, 0x19cbb0 | 0x15e1e0 `_sceFs_Rcv_Intr`, 0x15e6f8 `sceFsInit` | deviating 0.249, 0.678 | confirmed | same calls and callers |
| 0x1ab958, 0x1abaf8, 0x1abbb0, 0x1abd08, 0x1abd88 | `_Cdvd_cbLoop`, `_sceCd_cd_read_intr`, `cmd_sem_init`, `sceCdPOffCallback`, `_sceCd_Poff_Intr` | deviating 0.09 to 0.70 | confirmed | loaders, callers, one unique string |
| 0x1ac618, 0x1acba0 | - | new | confirmed | see New |
| 0x1ada68 to 0x1aee30 (7 libmc rows) | `sceMcChangeThreadPriority`, `GetSlotMax`, `Close`, `Seek`, `Format`, `Flush`, `Unformat` | deviating 0.50 to 0.62 | confirmed | RPC function 0x14, 0x15, 0x3, 0x4, 0x10, 0xa, 0x11 on both sides |
| 0x1ae1f8, 0x1ae200 | `mcHearAlarm`, `mcDelayThread` | deviating 0.182, 0.323 | confirmed | the alarm delay now waits on a semaphore |
| 0x41d288 | 0x3c9b58 `GetRomName` | deviating 0.537 | confirmed | caller `IsT10K`, `rom0:ROMVER` |
| 0x42dde8 | 0x432070 `exitEzNetCtl` | deviating 0.455 | confirmed | calls, callers, `eznetctl` |
| 0x42e260 | 0x4324e0 `dmaIOP` | unsure (1.000, call-conflict) | confirmed, deviating | equal code; `printf` became `scePrintf` throughout libezctl |
| 0x452768 | 0x1707b0 `scePadGetModVersion` | deviating 0.522, below-line | **wrong**: split | libdbc's version query, not libpad's |
| 0x4527c0, 0x452a48, 0x453828, 0x4539f0, 0x453ac8 | `scePadInit`, `scePadInit2`, `scePadEnd`, `scePadRead`, `scePadSetActDirect` | unsure 0.19 to 0.35 | **wrong**: split | libpad is replaced by libpad2 and libdbc (see below) |
| 0x454068 | 0x16fd98 `scePadReqIntToStr` | exact (not a list row) | **wrong**: split | found by the cross-check: equal code, but its table holds the libpad2 states NOLINK, STABLE, EXECCMD, ERROR |
| 28 new rows 0x452a00 to 0x453fb8 | - | new | confirmed | libdbc and libpad2 |
| 23 removed rows 0x16f4e8 to 0x170818 | libpad | removed | confirmed | libpad is gone |
| - | 12 `sceVif1Pk*` rows | removed | confirmed | the only caller `C2DLine::MakePacket` builds its packet itself now |
| - | 0x15a418 `scePcStart`, 0x15a480 `scePcStop` | removed | confirmed | their only caller, the push-to-talk library, is gone |
| 0x18f048, 0x18f088 | - | new | confirmed | libgraph IMR helpers |
| 0x489210 | 0x4316b8 `libnetb_udp_calc_avail` | unsure 0.092 | confirmed | caller; recursion became a loop |
| 0x489800, 0x489990, 0x48a4c0 | `sceInetName2Address`, `sceInetAddress2Name`, `libnet_init` | deviating 0.600, 0.380, 0.693 | confirmed | CallRpc function 6 and 18 on both sides; callers |
| 0x489758, 0x48a448, 0x48aa18 | - | new | confirmed | CallRpc functions 20, 0x35, 0x23 have no SOCOM 1 counterpart |
| 0x42e5a8, 0x42e670, 0x42eb98, 0x42f5f0 | `sceUsbKbEnd`, `GetInfo`, `Sync`, `CnvRawCode` | deviating 0.59 to 0.65 | confirmed | unique strings, callers |
| 0x42ec38 | 0x43dd80 `usbkb_rpc_end_callback` | unsure (1.000, ref-kind) | confirmed | loaded by the six paired RPC wrappers |
| 0x42d930, 0x42da78 | `ezNetCnfExit`, `ezNetCnfGetCombinationList` | deviating 0.455, 0.694 | confirmed | caller, `eznetcnf`, unique string |
| 0x42db48, 0x42dbc8 | `ezNetCnfGetCombination`, `ezNetCnfGetDefault` | unsure (1.000, call-conflict) | confirmed, deviating | equal code; `printf` became `scePrintf` |
| - | 0x431e08 `ezNetCnfSetDefault` | removed | confirmed | its string is gone from SOCOM 2 |

Sampled rows at 0.70 and above (all confirmed): `_ch3dmaCSC`, `_ch4dma` (loader), `sceMpegInit`,
`sceMpegReset` (calls and callers), `sceCdMmode` (caller `RebootIOP`), `sceMcOpen`,
`sceMcWrite`, `sceMcGetEntSpace` (RPC 0x2, 0x6, 0x12), `sceBInetRecv` (string, caller),
`libnetb_alloc_bufs` (caller), six libusbkb rows (unique strings), `sub_431a40`,
`ezNetCnfGetCount`, `ezNetCnfGetNetcnfifData` (strings), `ENTRYPOINT` (the entry) and
`CallRpc` (every libinet wrapper calls it). The 11 sampled rows below the line are counted
with the below-line rows.

## Settled pairs

```tsv
0x197168	0x158d40	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e428 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x197178	0x158d50	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e428 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1989d0	0x15a5d0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e30	0x15aa30	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e40	0x15aa40	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e50	0x15aa50	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e60	0x15aa60	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e70	0x15aa70	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x198e90	0x15aa90	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199060	0x15ac60	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1993a0	0x15afa0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1993d0	0x15afd0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1994e0	0x15b0e0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199508	0x15b108	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1995d8	0x15b1d8	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199658	0x15b258	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199718	0x15b318	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199798	0x15b398	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199960	0x15b560	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x199980	0x15b580	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1999a0	0x15b5a0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1999c0	0x15b5c0	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x19ae48	0x15ca48	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e400 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x1a0940	0x162438	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x3e508 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x48aac8	0x430338	identical-copy: twins of equal code; unbroken run of exact pairs at offset +0x5a790 on both sides keeps the order	apache-proto-check-sce	2026-12-13		
0x196e30	0x158a40	same length rounding and call to _sendDataToIPU, now returns 1; slot between exact sceMpegDelete and sceMpegGetPicture	apache-proto-check-sce	2026-12-13		
0x197198	0x158d70	same stores (+0xf8 = 1, +0xf0 = a1), now returns 1; after exact sceSetBrokenLink	apache-proto-check-sce	2026-12-13		
0x198210	0x159de8	address loaded by paired sceMpegCreate; calls sceIpuStopDMA(+0x4c), now returns 1	apache-proto-check-sce	2026-12-13		
0x198238	0x159df8	address loaded by paired sceMpegCreate; calls sceIpuRestartDMA(+0x4c), now returns 1	apache-proto-check-sce	2026-12-13		
0x198260	0x159e08	callers sceIpuStopDMA and sceIpuRestartDMA; same D3_CHCR write under DIntr, EIntr now conditional	apache-proto-check-sce	2026-12-13		
0x1982d8	0x159e70	callers sceIpuStopDMA and sceIpuRestartDMA; same D4_CHCR write under DIntr, EIntr now conditional	apache-proto-check-sce	2026-12-13		
0x19b940	0x15d4e0	address loaded by paired sceSifInitRpc; same rdata reply via isceSifSendCmd, adds _sceRpcGetFPacket2 and a retry alarm	apache-proto-check-sce	2026-12-13		
0x19c6b0	0x15e1e0	address loaded by paired sceFsInit; same memcpy x2 and iSignalSema	apache-proto-check-sce	2026-12-13		
0x19cbb0	0x15e6f8	the same 12 calls in order and the same 17 callers	apache-proto-check-sce	2026-12-13		
0x1ab958	0x16d950	address loaded by paired sceCdInitEeCB; unique string sceCdCbfunc= %d sceCdCbfunc_num= %d	apache-proto-check-sce	2026-12-13		
0x1abaf8	0x16dae8	address loaded by paired sceCdRead; same two copy loops, tail call _sceCd_cd_callback	apache-proto-check-sce	2026-12-13		
0x1abbb0	0x16db88	the same five callers (and new 0x1acba0); one more CreateSema	apache-proto-check-sce	2026-12-13		
0x1abd08	0x16dcb8	caller TRC_PreparePowerOff; calls PowerOffCB, DIntr, EIntr	apache-proto-check-sce	2026-12-13		
0x1abd88	0x16dd30	address loaded by paired PowerOffCB; same guarded callback call, now with a $gp switch	apache-proto-check-sce	2026-12-13		
0x1ada68	0x170aa8	libmc RPC function 0x14 on both sides; slot after exact _lmcGetClientPtr	apache-proto-check-sce	2026-12-13		
0x1adb20	0x170b60	libmc RPC function 0x15 on both sides	apache-proto-check-sce	2026-12-13		
0x1add48	0x170d90	libmc RPC function 0x3 on both sides; caller Close__10CMemCardIO	apache-proto-check-sce	2026-12-13		
0x1ade00	0x170e48	libmc RPC function 0x4 on both sides; callers fseek and ftell of CMemCardIO	apache-proto-check-sce	2026-12-13		
0x1ae1f8	0x171250	address loaded by paired mcDelayThread; iWakeupThread became iSignalSema	apache-proto-check-sce	2026-12-13		
0x1ae200	0x171278	caller sceMcSync (exact); SetAlarm(mcHearAlarm), SleepThread became WaitSema	apache-proto-check-sce	2026-12-13		
0x1ae870	0x171920	libmc RPC function 0x10 on both sides	apache-proto-check-sce	2026-12-13		
0x1aea58	0x171b10	libmc RPC function 0xa on both sides; caller fflush__10CMemCardIO	apache-proto-check-sce	2026-12-13		
0x1aee30	0x171f08	libmc RPC function 0x11 on both sides	apache-proto-check-sce	2026-12-13		
0x41d288	0x3c9b58	caller IsT10K; sceOpen, sceRead, sceClose of rom0:ROMVER; the error prints are gone	apache-proto-check-sce	2026-12-13		
0x42d930	0x431b08	caller Uninit__7CNetCnf; search, stop, unload of module eznetcnf	apache-proto-check-sce	2026-12-13		
0x42da78	0x431c48	unique string ezNetCnfGetCombinationList returned %d; caller UINetCnfOpen	apache-proto-check-sce	2026-12-13		
0x42db48	0x431d08	equal code; printf became scePrintf; unique strings ezNetCnfGetCombination: ...	apache-proto-check-sce	2026-12-13		
0x42dbc8	0x431d88	equal code; printf became scePrintf; unique strings ezNetCnfGetDefault: ...; caller UINetCnfCurrCombo	apache-proto-check-sce	2026-12-13		
0x42dde8	0x432070	the same three callers and three calls; string eznetctl	apache-proto-check-sce	2026-12-13		
0x42e260	0x4324e0	equal code; libezctl calls scePrintf where SOCOM 1 called printf; strings libezctl.c, caller ezNetCtlSetProperties	apache-proto-check-sce	2026-12-13		
0x42e5a8	0x43d760	unique strings libusbkb.a : DeleteSema() / RemoveIntcHandler() --> error	apache-proto-check-sce	2026-12-13		
0x42e670	0x43d808	unique string sceUsbKbGetInfo: sceSifCallRpc -> %d; callers GetKeyReadThisFrame, sceUsbKbInit	apache-proto-check-sce	2026-12-13		
0x42eb98	0x43dcf0	callers GetKeyReadThisFrame and sceUsbKbInit; same WaitSema, sceSifCheckStatRpc, usbkb_dispatch_result	apache-proto-check-sce	2026-12-13		
0x42ec38	0x43dd80	equal code; address loaded by the six paired RPC wrappers on both sides	apache-proto-check-sce	2026-12-13		
0x42f5f0	0x43e738	caller usbkb_convert_codes; unique string Arrangement error!	apache-proto-check-sce	2026-12-13		
0x489210	0x4316b8	caller libnetb_udp_create_space; same walk over 64-byte headers, the recursion became a loop	apache-proto-check-sce	2026-12-13		
0x489800	0x42f1f0	the same three callers; CallRpc function 6 on both sides; varargs added	apache-proto-check-sce	2026-12-13		
0x489990	0x42f340	CallRpc function 18 on both sides; slot between exact sceInetAddress2String and sceInetCreate	apache-proto-check-sce	2026-12-13		
0x48a4c0	0x42fdc0	the same four callers; sceSifMBindRpcParam; unbind replaced by a print	apache-proto-check-sce	2026-12-13		
0x197108	0x158ce8	corrected from new: same stores (+0x78 = a1, +0x70 = 1), now returns 1; first of three setters after _dispatchMpegCbNodata, same order	apache-proto-check-sce	2026-12-13		
0x197120	0x158d00	corrected from new: same stores (+0x78 = 0, +0x70 = 0), now returns 1; second setter in the slot	apache-proto-check-sce	2026-12-13		
0x197138	0x158d10	corrected from new: same store (+0xd8 = a1), now returns 1; third setter in the slot	apache-proto-check-sce	2026-12-13		
0x452768	new	split from scePadGetModVersion: libdbc, not libpad: gets the dbcman.irx version for sceDbcInit (guess sceDbcGetModVersion)	apache-proto-check-sce	2026-12-13		
removed	0x1707b0	split from 0x452768: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x4527c0	new	split from scePadInit: libdbc, not libpad: string libdbc: Module version mismatch [libdbc.a ..., dbcman.irx ...] (sceDbcInit)	apache-proto-check-sce	2026-12-13		
removed	0x16f600	split from 0x4527c0: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x452a48	new	split from scePadInit2: libdbc, not libpad: string sceDbcSetWorkAddr: rpc error	apache-proto-check-sce	2026-12-13		
removed	0x16f740	split from 0x452a48: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x453828	new	split from scePadEnd: libpad2, not libpad: clears the init flag and deletes every open pad2 socket via 0x453998 (guess scePad2End)	apache-proto-check-sce	2026-12-13		
removed	0x16f7e0	split from 0x453828: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x4539f0	new	split from scePadRead: libpad2, not libpad: copies a socket's received data and builds the button table (guess scePad2Read)	apache-proto-check-sce	2026-12-13		
removed	0x16fbb0	split from 0x4539f0: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x453ac8	new	split from scePadSetActDirect: libpad2, not libpad: copies a socket's button profile (guess scePad2GetButtonProfile)	apache-proto-check-sce	2026-12-13		
removed	0x170200	split from 0x453ac8: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x454068	new	split from scePadReqIntToStr: exact code but a libpad2 table: NOLINK/STABLE/EXECCMD/ERROR, not COMPLETE/FAILED/BUSY (guess scePad2StateIntToStr)	apache-proto-check-sce	2026-12-13		
removed	0x16fd98	split from 0x454068: libpad is gone from SOCOM 2 (no libpad or padman string; libpad2 and libdbc replace it)	apache-proto-check-sce	2026-12-13		
0x18f048	new	libgraph, next to sceGsExecStoreImage: returns iGsGetIMR, sets iGsPutIMR(a0); called by new 0x36feb0 (guess sceGsPutIMR)	apache-proto-check-sce	2026-12-13		
0x18f088	new	libgraph: returns iGsGetIMR; called by new 0x36feb0 (guess sceGsGetIMR)	apache-proto-check-sce	2026-12-13		
0x196f50	new	libmpeg: sets the decoder field +0x10a0 to 1, returns 1; no caller; no SOCOM 1 counterpart in the slot	apache-proto-check-sce	2026-12-13		
0x19b8e0	new	SIF RPC: alarm handler that resends the rdata reply and re-arms itself until isceSifSendCmd succeeds	apache-proto-check-sce	2026-12-13		
0x1ac618	new	libcdvd: returns the address of an internal variable by id 0x8001-0x8004, 0x8011-0x8014; no caller	apache-proto-check-sce	2026-12-13		
0x1acba0	new	libcdvd: developer copy of sceCdDiskReady (string NEW DiskReady Call; sceCdDiskReady itself now prints OLD DiskReady Call); called by strFileOpen in its place	apache-proto-check-sce	2026-12-13		
0x452a00	new	libdbc: deletes the semaphore and clears the init flag; caller ClosePadIO (guess sceDbcEnd)	apache-proto-check-sce	2026-12-13		
0x452ab8	new	libdbc: string sceDbcCreateSocket: rpc error	apache-proto-check-sce	2026-12-13		
0x452b90	new	libdbc: string sceDbcDeleteSocket: rpc error	apache-proto-check-sce	2026-12-13		
0x452c18	new	libdbc: string sceDbcGetDepNumber: rpc error	apache-proto-check-sce	2026-12-13		
0x452d60	new	libdbc: flushes the dbc buffers with interrupts off; no caller	apache-proto-check-sce	2026-12-13		
0x452e58	new	libdbc: string sceDbcInitSocket: rpc error	apache-proto-check-sce	2026-12-13		
0x452ec8	new	libdbc: string sceDbcResetSocket: rpc error	apache-proto-check-sce	2026-12-13		
0x452f38	new	libdbc: string sceDbcGetDeviceStatus: rpc error (RPC 0x80001317)	apache-proto-check-sce	2026-12-13		
0x452fa8	new	libdbc: another RPC (0x8000131d) that reuses the sceDbcGetDeviceStatus message; no name	apache-proto-check-sce	2026-12-13		
0x453030	new	libdbc: string sceDbcSRData: rpc error	apache-proto-check-sce	2026-12-13		
0x453178	new	libdbc: string sceDbcSendData: rpc error	apache-proto-check-sce	2026-12-13		
0x4532a8	new	libdbc: string sceDbcSendData2: rpc error	apache-proto-check-sce	2026-12-13		
0x453408	new	libdbc: strings libdbc: SendData3 ... / dbcman : SendData3 BUSY (guess sceDbcSendData3)	apache-proto-check-sce	2026-12-13		
0x453560	new	libdbc: string sceDbcReceiveData: rpc error	apache-proto-check-sce	2026-12-13		
0x453650	new	libdbc: empty varargs print stub that takes the rpc error messages	apache-proto-check-sce	2026-12-13		
0x453678	new	libpad2: builds a request word and calls sceDbcReceiveData; caller CPad::Tick	apache-proto-check-sce	2026-12-13		
0x4536f8	new	libpad2: copies two blocks and sends them with sceDbcSendData2; caller CPad::Tick (actuator data, a guess)	apache-proto-check-sce	2026-12-13		
0x4537e8	new	libpad2: sets the init flag and clears 16 sockets of 820 bytes; caller OpenPadIO (guess scePad2Init)	apache-proto-check-sce	2026-12-13		
0x453890	new	libpad2: string libpad2: buffer addr is not 64 byte align; calls sceDbcCreateSocket (guess scePad2CreateSocket)	apache-proto-check-sce	2026-12-13		
0x453998	new	libpad2: sceDbcDeleteSocket and clears the socket; callers CPad destructor, 0x453828 (guess scePad2DeleteSocket)	apache-proto-check-sce	2026-12-13		
0x453b98	new	libpad2: updates a socket's state (receive, reset buffers); callers CPad::Tick, 0x453ac8 (guess scePad2GetState)	apache-proto-check-sce	2026-12-13		
0x453cd8	new	libpad2: one button's value from the last data by the profile; callers CPad::Tick, GetFireButtonPressure, CSealCtrl::PreTick, playPss	apache-proto-check-sce	2026-12-13		
0x453db8	new	libpad2: clears a socket's two receive buffers (memset)	apache-proto-check-sce	2026-12-13		
0x453e30	new	libpad2: stores sceDbcGetDepNumber in the socket and marks it ready; callers 0x4539f0, 0x453ac8, 0x453b98	apache-proto-check-sce	2026-12-13		
0x453e88	new	libpad2: returns the newer of the two receive buffers of a socket (counter +0x7c) after SyncDCache	apache-proto-check-sce	2026-12-13		
0x453ef0	new	libpad2: the same over the second pair of buffers of a socket, after SyncDCache	apache-proto-check-sce	2026-12-13		
0x453f58	new	libpad2: tells whether the counter of the newest buffer changed (new data); caller 0x453b98	apache-proto-check-sce	2026-12-13		
0x453fb8	new	libpad2: expands a 5-byte button bitmap into a 40-entry table	apache-proto-check-sce	2026-12-13		
0x489758	new	libinet: CallRpc function 20 with an array of 8-byte poll records in and out (guess sceInetPoll)	apache-proto-check-sce	2026-12-13		
0x48a448	new	libnet: CallRpc function 0x35, after the 0x34 wrapper; no caller	apache-proto-check-sce	2026-12-13		
0x48aa18	new	libnet: CallRpc function 0x23 returning two words; no caller	apache-proto-check-sce	2026-12-13		
removed	0x151308	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151318	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151328	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151380	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151398	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x1513f0	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151448	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151478	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151490	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x151538	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x1515b8	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x1515d0	libvifpk: the only caller C2DLine::MakePacket now builds its packet itself; no copy of the body in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x15a418	performance counter: only caller PTT_Heartbeat (the push-to-talk library) is gone; no copy in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x15a480	performance counter: only caller PTT_Heartbeat (the push-to-talk library) is gone; no copy in SOCOM 2	apache-proto-check-sce	2026-12-13		
removed	0x16f4e8	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16f860	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fa48	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fb00	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fb60	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fc30	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fca8	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fce0	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fd48	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fdd0	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x16fef0	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170010	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170148	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x1702c0	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170398	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170450	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170500	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170560	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x1705b8	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170610	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x1706e0	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170748	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x170818	libpad: replaced by libpad2 and libdbc in SOCOM 2 (no libpad or padman string left)	apache-proto-check-sce	2026-12-13		
removed	0x431e08	ezNetCnf: string ezNetCnfSetDefault returned %d absent from SOCOM 2; its caller UINetSaveCombo is unpaired	apache-proto-check-sce	2026-12-13		
```

156 rows: 67 pairs (25 identical-copy, 39 checked deviating or unsure, 3 corrected from new and
removed), 44 new, 45 removed. The owner and flags columns are empty: these are library rows.

## New and removed

**The pad library was replaced.** SOCOM 1 links Sony's `libpad` (strings `libpad: ...`,
module `padman.irx`). SOCOM 2 links `libpad2` on top of `libdbc` instead (strings `libpad2: ...`,
`libdbc: ...`, module `dbcman.irx`; no `libpad:` or `padman` string is left). The game's
`CInput::OpenPadIO`, `ClosePadIO`, `CPad::Tick` and the `CPad` destructor call the new library
where they called the old one, which is how the tool came to pair them. The roles correspond
(init, end, read, socket open and close), but the functions are another library's with other
names, so every libpad row is removed and every libdbc and libpad2 row is new. The libdbc
names come from their own error strings (`sceDbcCreateSocket: rpc error` and so on); the libpad2
names are guesses from that library's interface and are marked so in the block above.

Other new functions: two libgraph IMR helpers (0x18f048, 0x18f088; a guess at `sceGsPutIMR`
and `sceGsGetIMR`), a libmpeg setter (0x196f50), the SIF RPC retry alarm (0x19b8e0), a libcdvd
lookup of internal variables (0x1ac618), a developer copy of `sceCdDiskReady` that prints
`NEW DiskReady Call` and is called by `strFileOpen` in place of the original (0x1acba0; the
original in SOCOM 2 now prints `OLD DiskReady Call`), and three libinet and libnet RPC
wrappers (0x489758 a guess at `sceInetPoll`; 0x48a448, 0x48aa18 unnamed).

Removed besides libpad: the twelve `sceVif1Pk*` functions (C2DLine's packet is built by hand
now), `scePcStart` and `scePcStop` (only the push-to-talk library called them), and
`ezNetCnfSetDefault`.

## Still unsure

None of the rows. The names marked "guess" in the block are proposals for the review; the
pairs and the new and removed verdicts do not depend on them.

## The line (0.70)

Every below-line pair of the nine lists was checked (35), and every pair of the lists was
cross-checked (below).

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 4 | 4 | 0 |
| 0.30 to 0.50 | 11 | 11 | 0 |
| 0.50 to 0.70 | 20 | 19 | 1 (`scePadGetModVersion`, 0.522) |
| 0.70 and above, sampled | 21 | 21 | 0 |
| 0.70 and above, all 51 (cross-check only) | 51 | no difference pointed to a wrong pair | 0 |

The tool's own unsure rows, which carry no `below-line` flag, went the other way: 10 rows, 5
right (four at 1.000 that only changed `printf` to `scePrintf` or the kind of reference, and
`libnetb_udp_calc_avail` at 0.092), 5 wrong (the libpad rows at 0.19 to 0.35). One exact row
was wrong too (`scePadReqIntToStr`, 1.000).

For this SDK code the line separates nothing: the plain similarity falls whenever registers
shift or a returned value is added (`_sceCd_cd_read_intr` 0.093 is the same function with one
store more per loop), while the operation similarity of the confirmed below-line pairs stays
at 0.51 to 0.93, apart from the tiny `mcHearAlarm`, `_defStopDMA` and `_defRestartDMA`. All
seven wrong pairs come from one cause, which no threshold would catch (below).

## How the tool did

- Exact: 656 rows, of which 25 `identical-copy` checked (all right) and one wrong found by the
  cross-check (`scePadReqIntToStr`: equal code, a different string table).
- Deviating: 86 rows (35 below the line, 51 at or above it); one wrong (`scePadGetModVersion`).
- Unsure: 10 rows; 5 right, 5 wrong.
- New: 40 in `(provider: SCE)`; 3 were the MPEG setters, now pairs; 37 right.
- Removed: 41 (40 and `ezNetCnfSetDefault`); 3 MPEG setters now pairs; 38 right.

What misled it:

1. **A replaced library.** Calls from paired game functions into a library that was swapped
   for another (libpad for libpad2 and libdbc) are paired slot by slot, and a byte-identical
   helper of the new library is called exact although the table it reads is different. All
   seven wrong pairs. A check of the strings each side's operands reach (or of the module
   strings `libpad:` against `libdbc:`) would have caught them.
2. **Equal slots with more than one function.** The three MPEG setters sat between the same
   two exact neighbours on both sides, in the same order, with no callers; the slot rule pairs
   only one against one, so they became three new and three removed rows.
3. **A library-wide callee change.** libezctl and eznetcnf call `scePrintf` in SOCOM 2 where
   SOCOM 1 called `printf`; the tool calls two equal functions unsure for it (`call-conflict`).
4. **A false reference.** At 0x1ac618 the tool pairs a `lui` with an `addiu` from another
   branch and reports a reference to 0x4f8b90, inside an unrelated function.

Sample: 15 rows in `(provider: SCE)` plus 17 in the small lists; all right.

Cross-check: 752 pairs compared (callers, address loaders and data words mapped through the
map; each pair's ordered calls; byte-identical twins; the strings each side's operands reach).
Differences looked at: 108 caller or loader sets, 50 call sequences, 50 twin groups, 9 string
sets. Nearly all are game-side changes (the push-to-talk library is gone; the memory-card,
video and rendering code was reworked; many new game callers), the `scePrintf` change, libmc
dropping one `SignalSema` path, or library version strings (`_fs_version` and `_lf_version`
2500 to 2710, libnetb's build stamp May 16 2002 to Jul 1 2003). Pairs wrong: 7, all from the
pad library; one of them (`scePadReqIntToStr`) was not on the list.

Tool defect outside the pairing: the module names contain a colon, and `compare.py --lists`
and `--sheet` write `build/apache-proto/lists/(provider: X)-a.md` as given. On NTFS that makes
an alternate data stream of an empty file named `(provider`, so every provider list and sheet
of every checker lands in the streams of that one file, invisible to the shell and the editor
(`names.py` already replaces such characters in its own file names). Read them by opening the
full name from Python.

## The ten functions Ghidra has in the data

`build/apache-proto/starts/starts-diff.tsv` lists ten functions that only Ghidra's
`s2_proto.elf` has, between 0x506550 and 0x51a3a0. None should be counted as a function.

- **Nine are libkernel code blobs, data that the kernel setup copies into kernel memory.** In
  the SOCOM 1 prototype they lie inside three data objects of `.data`: `tlbsrc` (816 bytes),
  `osdsrc` (1960 bytes) and `srcfile` (1856 bytes). All three are byte-identical in the three
  executables. In SOCOM 2 they start at 0x5063a8, 0x506a18 and 0x5071e0, and their addresses
  are loaded by `InitTLBFunctions`, `InitExecPS2` and `InitAlarm`. In the SOCOM 1 release they
  are at 0x443e20, 0x444490 and 0x444c58, already paired as data in
  `docs/release/data-map.tsv`, and its function map has no function in them. The ten starts
  and their SOCOM 1 release copies: 0x506550 = `tlbsrc`+0x1a8 (0x443fc8); 0x506c00, 0x506de0,
  0x506eb0 = `osdsrc`+0x1e8, +0x3c8, +0x498 (0x444678, 0x444858, 0x444928); 0x507238,
  0x507340, 0x507480, 0x507620, 0x507668 = `srcfile`+0x58, +0x160, +0x2a0, +0x440, +0x488
  (0x444cb0, 0x444db8, 0x444ef8, 0x445098, 0x4450e0). They belong in this lane's data pairing,
  not in its function map.
- **0x51a3a0 is not code.** It is the string `Char2Equip3Descr` (in the SOCOM 1 release at
  0x464f00; in the SOCOM 1 prototype the string literal `@2911`). Ghidra holds a
  `COMPUTED_CALL` to it from 0x1f0688 in `zAnimUIMenuTick`. That call goes through the
  16-byte entries {id, name, handler, 0} of the menu command table at 0x509bd0. Ghidra has
  resolved one target 200 entries further on, at 0x50a858, which is an entry of a separate
  array of string pointers (`Char2Equip1Descr`, `Char2Equip2Descr` and so on). The opening
  note's "0x51a3a0 is real" is therefore wrong. The Ghidra function there is false, and so is
  its call reference; removing them is the user's decision.

## Not done

Nothing of the three priorities is left open. I did not check the 605 exact rows of
`(provider: SCE)` one by one beyond the cross-check, nor the exact rows of `libcdvd`,
`libkernel`, `libnet` and `libnetb`.
