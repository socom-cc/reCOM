# Stage 2: the C library and the compiler runtime (2026-12-13)

One list (a) for each of `(provider: MSL)`, `(provider: MW runtime)`, `(provider: newlib)`,
`(provider: libgcc)` and `(provider: unidentified GNU object)`, each made with
`compare.py --lane apache-proto --lists <module> --split 1` and checked from its sheet
(`--sheet <module> --list a`). Rows: MSL 82 uncertain (64 `below-line` deviating, 2 unsure, 3 new,
13 removed), 15 sampled, 37 exact; MW runtime 14 uncertain (12 `below-line`, 2 flagged exact), 15
sampled, 15 exact; newlib 22 uncertain (1 `below-line`, 1 unsure, 6 new, 6 removed, 8 flagged exact),
1 sampled, 187 exact; libgcc 2 removed, 26 exact; the GNU object 7 flagged exact, 52 exact. The
pairing is the lane's first map (`python tools/release/compare.py --lane apache-proto`, see
`comparison-start.md`); checked by `apache-proto-check-clib`, who did not write the tool, at HEAD
dacbfb50. Both executables were decoded with `tools/release/` (scratch scripts in
`build/apache-proto/check-clib/`): callers found by a scan of both images (`jal`/`j`, `lui` address
loads, data words), call lists aligned through the map, vtables compared slot by slot with their
neighbours, constants and strings read. Ghidra was not needed.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release"), "SOCOM 1" the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. In
the tables `T` stands for `Q23std14char_traits<c>` or `<w>`, and long symbols are cut.

## Why 124 MSL pairs deviate

Not wrong pairs: all 124 deviating MSL pairs are the same functions (67 of them sit in vtables or
other stored-pointer tables whose neighbouring slots pair up too; the rest by callers and ordered
calls through the map, one by a unique string). The two wrong MSL rows are both of class `unsure`. The cause is a different
Metrowerks compiler, and with it a revised MSL:

- **The code generator changed, for all Metrowerks-built code and for nothing built with GCC.**
  Over all paired functions, a `nop` right after a call's delay slot (before a branch target) is at
  1.2% of calls in SOCOM 1's MSL and 13.5% in SOCOM 2's; MW runtime 0.8% to 5.9%; the game's own
  code 1.3% to 8.2%. In the GCC-built objects it does not move: Sony's libraries 0.2% / 0.2%,
  newlib, libgcc and the GNU object 0% / 0%. The same split shows in the exact rates: GCC-built
  providers are 89 to 100% exact (newlib 187 of 189, libgcc 26 of 26, the GNU object 52 of 52),
  Metrowerks-built code 15 to 39% (game 15%, MSL 23%, MW runtime 39%); the 37 exact MSL rows are
  leaf functions (median 8 bytes). Other code-generation marks in the rows read: a structure
  return no longer hands back the hidden pointer in `v0` (`seekpos`/`seekoff`; a `move v0, a0`
  next to the return is in 14 SOCOM 1 MSL functions and 6 SOCOM 2 ones); functions with exception handlers keep `this` in a saved register
  instead of reloading it from the stack (the stream constructors, `flush`); SOCOM 1 unrolled
  `__PopStackFrame`'s copy loop 8 times and SOCOM 2 does not; the calls to libgcc's `fptoui` are
  gone (converted inline).
- **The library source changed in places** (about a dozen of the rows read): `basic_string` is a new
  implementation (a 12-byte object with a short form flagged in bit 0 of the first word, members
  built on one `replace` core; the old reference-counted members `init`, `change_size`, `append`,
  `replace(n, c)` and the old copy constructor are gone); `codecvt<wchar_t, char>` moves 4 bytes per
  character instead of 2 (`do_encoding` and `do_max_length` 2 to 4, `do_length`, `do_in`, `do_out`);
  `ctype<wchar_t>` masks are 16 bits instead of 8 and its table has one more range;
  `locale::classic()` allocates a 24-byte `__locale_imp` instead of 16 (its name string grew by 8);
  a `std::bad_alloc` class was added (vtable after `std::exception`, RTTI "std::bad_alloc").

So: a newer CodeWarrior release (compiler and the MSL shipped with it). Different settings alone
would not change `do_max_length` or the string layout; wrong pairs are not the cause.

## The 0.70 line

`below-line` pairs of these five modules, and the pairs at 0.70 and above (sampled, then all of
them in the cross-check):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 13 (MSL 11, MW runtime 2) | 13 | 0 |
| 0.30 to 0.50 | 28 (MSL 25, MW runtime 3) | 28 | 0 |
| 0.50 to 0.70 | 36 (MSL 28, MW runtime 7, newlib 1) | 35 | 1 (newlib `log`, 0.50) |
| 0.70 and above, sampled | 16 (MSL 10, MW runtime 6) | 16 | 0 |
| 0.70 and above, all (cross-check) | 71 (MSL 60, MW runtime 11) | 71 | 0 |

Similarity says little here: in the library code the compiler change alone pulls true pairs down
to 0.11 (`__PopStackFrame`), and structure (vtable slots, callers) carried every right pair below
the line. One pair above the line outside these lists is wrong (0x181130 at 0.731, under Findings).
The `unsure` class (not part of the line): 3 rows, 2 wrong, 1 right.

## (provider: MSL)

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x184080 | 0x145af0 `__dt__Q23std15__locale_imp<1>Fv` | deviating, call-deviating (below-line), 0.69 | confirmed | 11 callers agree; the string destructor it calls is now 0x181130 (the new MSL's `~basic_string`, see findings) |
| 0x185160 | 0x146bb0 `seekpos__Q23std41basic_streambuf<c,T>FQ23std7fpos<i>Q33st...` | deviating, vtable-slot (below-line), 0.44 | confirmed | vtable std::basic_streambuf<char> +0x18 on both sides, neighbouring slots paired |
| 0x185170 | 0x146bd0 `seekoff__Q23std41basic_streambuf<c,T>FlQ33std8ios_base7se...` | deviating, vtable-slot (below-line), 0.44 | confirmed | vtable std::basic_streambuf<char> +0x14 on both sides, neighbouring slots paired |
| 0x1851b0 | 0x146c20 `xsputn__Q23std41basic_streambuf<w,T>FPCwl` | deviating, vtable-slot (below-line), 0.47 | confirmed | vtable std::basic_streambuf<wchar_t> +0x34 on both sides, neighbouring slots paired |
| 0x185440 | 0x146e80 `xsgetn__Q23std41basic_streambuf<w,T>FPwl` | deviating, vtable-slot (below-line), 0.48 | confirmed | vtable std::basic_streambuf<wchar_t> +0x24 on both sides, neighbouring slots paired |
| 0x185660 | 0x147060 `seekpos__Q23std41basic_streambuf<w,T>FQ23std7fpos<i>Q33st...` | deviating, vtable-slot (below-line), 0.44 | confirmed | vtable std::basic_streambuf<wchar_t> +0x18 on both sides, neighbouring slots paired |
| 0x185670 | 0x147080 `seekoff__Q23std41basic_streambuf<w,T>FlQ33std8ios_base7se...` | deviating, vtable-slot (below-line), 0.44 | confirmed | vtable std::basic_streambuf<wchar_t> +0x14 on both sides, neighbouring slots paired |
| 0x1856a0 | 0x1470c0 `__ct__Q23std39basic_istream<c,T>FPQ23std41basic_streambuf...` | deviating, call-deviating (below-line), 0.51 | confirmed | 1 caller agrees; 5 calls in order |
| 0x1857f0 | 0x147220 `__ct__Q23std39basic_istream<w,T>FPQ23std41basic_streambuf...` | deviating, call-deviating (below-line), 0.54 | confirmed | 1 caller agrees; 5 calls in order |
| 0x185920 | 0x147370 `flush__Q23std39basic_ostream<c,T>Fv` | deviating, call-deviating (below-line), 0.57 | confirmed | 2 callers agree; 7 calls in order |
| 0x185ae0 | 0x147550 `__ct__Q23std39basic_ostream<c,T>FPQ23std41basic_streambuf...` | deviating, call-deviating (below-line), 0.55 | confirmed | 1 caller agrees; 5 calls in order |
| 0x185c00 | 0x147690 `flush__Q23std39basic_ostream<w,T>Fv` | deviating, call-deviating (below-line), 0.57 | confirmed | 2 callers agree; 7 calls in order |
| 0x185dc0 | 0x147870 `__ct__Q23std39basic_ostream<w,T>FPQ23std41basic_streambuf...` | deviating, call-deviating (below-line), 0.52 | confirmed | 1 caller agrees; 5 calls in order |
| 0x185ff0 | 0x147ab0 `sync__Q23std39basic_filebuf<c,T>Fv` | deviating, vtable-slot (below-line), 0.68 | confirmed | vtable std::basic_filebuf<char> +0x1c on both sides, neighbouring slots paired; 1 call in order |
| 0x1860b0 | 0x147b60 `seekpos__Q23std39basic_filebuf<c,T>FQ23std7fpos<i>Q33std8...` | deviating, vtable-slot (below-line), 0.66 | confirmed | vtable std::basic_filebuf<char> +0x18 on both sides, neighbouring slots paired; 3 calls in order |
| 0x186290 | 0x147d20 `seekoff__Q23std39basic_filebuf<c,T>FlQ33std8ios_base7seek...` | deviating, vtable-slot (below-line), 0.62 | confirmed | vtable std::basic_filebuf<char> +0x14 on both sides, neighbouring slots paired; 5 calls in order |
| 0x186500 | 0x147f70 `overflow__Q23std39basic_filebuf<c,T>Fi` | deviating, vtable-slot (below-line), 0.51 | confirmed | vtable std::basic_filebuf<char> +0x38 on both sides, neighbouring slots paired; 9 calls in order |
| 0x186980 | 0x148390 `pbackfail__Q23std39basic_filebuf<c,T>Fi` | deviating, vtable-slot (below-line), 0.69 | confirmed | vtable std::basic_filebuf<char> +0x30 on both sides, neighbouring slots paired; 1 call in order |
| 0x186e60 | 0x1487f0 `__ct__Q23std39basic_filebuf<c,T>FP7__sFILE` | deviating, vtable-store (below-line), 0.40 | confirmed | 1 caller agrees; 7 calls in order |
| 0x1870b0 | 0x148a40 `sync__Q23std39basic_filebuf<w,T>Fv` | deviating, vtable-slot (below-line), 0.68 | confirmed | vtable std::basic_filebuf<wchar_t> +0x1c on both sides, neighbouring slots paired; 1 call in order |
| 0x187170 | 0x148af0 `seekpos__Q23std39basic_filebuf<w,T>FQ23std7fpos<i>Q33std8...` | deviating, vtable-slot (below-line), 0.64 | confirmed | vtable std::basic_filebuf<wchar_t> +0x18 on both sides, neighbouring slots paired; 3 calls in order |
| 0x187340 | 0x148ca0 `do_encoding__Q23std14codecvt<w,c,i>CFv` | deviating, vtable-slot (below-line), 0.50 | confirmed | vtable std::codecvt<wchar_t, char, int> +0x18 on both sides, neighbouring slots paired |
| 0x187350 | 0x148cb0 `seekoff__Q23std39basic_filebuf<w,T>FlQ33std8ios_base7seek...` | deviating, vtable-slot (below-line), 0.60 | confirmed | vtable std::basic_filebuf<wchar_t> +0x14 on both sides, neighbouring slots paired; 5 calls in order |
| 0x1875d0 | 0x148f10 `overflow__Q23std39basic_filebuf<w,T>Fi` | deviating, vtable-slot (below-line), 0.64 | confirmed | vtable std::basic_filebuf<wchar_t> +0x38 on both sides, neighbouring slots paired; 9 calls in order |
| 0x187aa0 | 0x149390 `pbackfail__Q23std39basic_filebuf<w,T>Fi` | deviating, vtable-slot (below-line), 0.64 | confirmed | vtable std::basic_filebuf<wchar_t> +0x30 on both sides, neighbouring slots paired; 1 call in order |
| 0x187fa0 | 0x149810 `__ct__Q23std39basic_filebuf<w,T>FP7__sFILE` | deviating, vtable-store (below-line), 0.40 | confirmed | 1 caller agrees; 7 calls in order |
| 0x188240 | 0x149ac0 `unshift__Q23std39basic_filebuf<c,T>Fv` | deviating, call-deviating (below-line,call-and-slot), 0.46 | confirmed | 2 callers agree; 2 calls in order |
| 0x1884c0 | 0x149d20 `read2__Q23std39basic_filebuf<c,T>Fib` | deviating, call-deviating (below-line,call-and-slot), 0.47 | confirmed | 2 callers agree; 2 calls in order |
| 0x188650 | 0x149eb0 `read3__Q23std39basic_filebuf<c,T>Fb` | deviating, call-deviating (below-line,call-and-slot), 0.44 | confirmed | 2 callers agree; 2 calls in order |
| 0x188830 | 0x14a060 `write2__Q23std39basic_filebuf<c,T>Fic` | deviating, call-deviating (below-line,call-and-slot), 0.44 | confirmed | 1 caller agrees; 3 calls in order |
| 0x188db0 | 0x14a5d0 `write2__Q23std39basic_filebuf<w,T>Fiw` | deviating, call-deviating (below-line,call-and-slot), 0.44 | confirmed | 1 caller agrees; 3 calls in order |
| 0x188f80 | 0x14a790 `read3__Q23std39basic_filebuf<w,T>Fb` | deviating, call-deviating (below-line,call-and-slot), 0.44 | confirmed | 2 callers agree; 2 calls in order |
| 0x189160 | 0x14a940 `read2__Q23std39basic_filebuf<w,T>Fib` | deviating, call-deviating (below-line,call-and-slot), 0.47 | confirmed | 2 callers agree; 2 calls in order |
| 0x1892f0 | 0x14aad0 `unshift__Q23std39basic_filebuf<w,T>Fv` | deviating, call-deviating (below-line,call-and-slot), 0.46 | confirmed | 2 callers agree; 2 calls in order |
| 0x1894c0 | 0x14ac80 `__ct__Q33std39basic_ostream<c,T>6sentryFRQ23std39basic_os...` | deviating, call-deviating (below-line,call-and-slot), 0.32 | confirmed | 1 caller agrees; 17 calls in order |
| 0x1897a0 | 0x14afa0 `__ct__Q33std39basic_ostream<w,T>6sentryFRQ23std39basic_os...` | deviating, call-deviating (below-line,call-and-slot), 0.32 | confirmed | 1 caller agrees; 17 calls in order |
| 0x189a90 | 0x14b2d0 `do_length__Q23std14codecvt<c,c,i>CFRiPCcPCcUi` | deviating, vtable-slot (below-line), 0.24 | confirmed | vtable std::codecvt<char, char, int> +0x20 on both sides, neighbouring slots paired |
| 0x189ac0 | - `-` | new | new: `std::min<int>(const int&, const int&)` (`min<i>__3stdFRCiRCi`) | returns the address of the smaller of two ints (`slt`, `movz`); called by codecvt<char,char,int>::do_length, which inlined it in SOCOM 1 |
| 0x189ba0 | 0x14b3d0 `do_out__Q23std14codecvt<w,c,i>CFRiPCwPCwRPCwPcPcRPc` | deviating, vtable-slot (below-line), 0.55 | confirmed | vtable std::codecvt<wchar_t, char, int> +0xc on both sides, neighbouring slots paired |
| 0x189c40 | 0x14b460 `do_in__Q23std14codecvt<w,c,i>CFRiPCcPCcRPCcPwPwRPw` | deviating, vtable-slot (below-line), 0.37 | confirmed | vtable std::codecvt<wchar_t, char, int> +0x10 on both sides, neighbouring slots paired |
| 0x189ce0 | 0x14b4f0 `do_length__Q23std14codecvt<w,c,i>CFRiPCcPCcUi` | deviating, vtable-slot (below-line), 0.53 | confirmed | vtable std::codecvt<wchar_t, char, int> +0x20 on both sides, neighbouring slots paired |
| 0x189d20 | 0x14b530 `do_max_length__Q23std14codecvt<w,c,i>CFv` | deviating, vtable-slot (below-line), 0.50 | confirmed | vtable std::codecvt<wchar_t, char, int> +0x24 on both sides, neighbouring slots paired |
| 0x189d30 | 0x14b540 `__ct__Q23std8ctype<w>FUi` | deviating, vtable-store (below-line), 0.22 | confirmed | vtable store of ctype<wchar_t>; caller agrees; 15 range_map<w,Uc> inserts instead of 14 (one more range in the new MSL's table), then 4 range_map<w,w> |
| 0x18a0d0 | 0x14b8c0 `__dt__Q23std8ctype<w>Fv` | deviating, vtable-slot (below-line), 0.40 | confirmed | vtable ctype<wchar_t> +0x8 both sides; the three vector_deleter destructors it called are inlined (four operator delete calls) |
| 0x18a1e0 | 0x14b9a0 `do_is__Q23std8ctype<w>CFUcw` | deviating, vtable-slot (below-line), 0.67 | confirmed | vtable std::ctype<wchar_t> +0xc on both sides, neighbouring slots paired; 1 call in order |
| 0x18a2a0 | 0x14ba50 `do_scan_is__Q23std8ctype<w>CFUcPCwPCw` | deviating, vtable-slot (below-line), 0.56 | confirmed | vtable std::ctype<wchar_t> +0x14 on both sides, neighbouring slots paired; 1 call in order |
| 0x18a320 | 0x14bad0 `do_scan_not__Q23std8ctype<w>CFUcPCwPCw` | deviating, vtable-slot (below-line), 0.56 | confirmed | vtable std::ctype<wchar_t> +0x18 on both sides, neighbouring slots paired; 1 call in order |
| 0x18a520 | 0x14bcd0 `do_narrow__Q23std8ctype<w>CFwc` | deviating, vtable-slot (below-line), 0.50 | confirmed | vtable std::ctype<wchar_t> +0x34 on both sides, neighbouring slots paired |
| - | 0x14be00 `__dt__Q23std112__vector_deleter<Q310Metrowerks15range_map...` | removed | confirmed removed | inlined into ~ctype<wchar_t> (0x18a0d0 calls operator delete itself) |
| - | 0x14be70 `__dt__Q23std110__vector_deleter<Q310Metrowerks14range_map...` | removed | confirmed removed | the same |
| 0x18a5e0 | 0x14bd90 `resize__Q23std38__vector_pod<Ui,Q23std13allocator<Ui>>FUi...` | deviating, call-deviating (below-line), 0.54 | confirmed | 4 callers agree, 6 call sites in the same place; 2 callers new |
| 0x18a650 | 0x14bee0 `insert__Q210Metrowerks15range_map<w,Uc>FRCwRCwRCUcRCUc` | deviating, call-deviating (below-line,call-and-slot), 0.22 | confirmed | 1 caller agrees; 4 calls in order |
| 0x18a8b0 | 0x14c0d0 `insert__Q210Metrowerks14range_map<w,w>FRCwRCwRCwRCw` | deviating, call-deviating (below-line,call-and-slot), 0.24 | confirmed | 1 caller agrees; 4 calls in order |
| 0x18aaf0 | 0x14c2b0 `lower_bound<PQ310Metrowerks14range_map<w,w>5entry,Q310Met...` | deviating, call-deviating (below-line,call-and-slot), 0.24 | confirmed | 1 caller agrees |
| 0x18abb0 | 0x14c330 `lower_bound<PQ310Metrowerks15range_map<w,Uc>5entry,Q310Me...` | deviating, call-deviating (below-line,call-and-slot), 0.32 | confirmed | 1 caller agrees |
| 0x18ac80 | 0x14c3c0 `erase__Q23std38__vector_pod<Ui,Q23std13allocator<Ui>>FPUiPUi` | deviating, call-deviating (below-line,call-and-slot), 0.48 | confirmed | 9 callers agree; 4 SOCOM 1 callers' partners changed or inline it |
| 0x18ada0 | 0x14c460 `insert__Q23std38__vector_pod<Ui,Q23std13allocator<Ui>>FPU...` | deviating, call-deviating (below-line,call-and-slot), 0.45 | confirmed | 116 callers agree; 9 calls in order |
| 0x18b3a0 | 0x14c940 `insert__Q23std110__vector_imp<Q310Metrowerks15range_map<w...` | deviating, call-deviating (below-line,call-and-slot), 0.21 | confirmed | 1 caller agrees; 9 calls in order |
| - | 0x14d4f0 `clear__Q23std112__vector_deleter<Q310Metrowerks15range_ma...` | removed | confirmed removed | its only caller is the removed vector_deleter destructor |
| - | 0x14d540 `clear__Q23std110__vector_deleter<Q310Metrowerks14range_ma...` | removed | confirmed removed | the same (0x14be70) |
| 0x18baa0 | 0x14cf20 `insert__Q23std108__vector_imp<Q310Metrowerks14range_map<w...` | deviating, position (below-line,call-and-slot), 0.19 | confirmed | 1 caller agrees; 9 calls in order |
| 0x18c100 | 0x14d590 `__vc__Q210Metrowerks15range_map<w,Uc>CFRCw` | deviating, call-deviating (below-line,call-and-slot), 0.28 | confirmed | 4 callers agree; 1 call in order |
| 0x18c1f0 | 0x14d650 `__vc__Q210Metrowerks14range_map<w,w>CFRCw` | deviating, call-deviating (below-line,call-and-slot), 0.24 | confirmed | 4 callers agree; 1 call in order |
| 0x18c2e0 | 0x14d710 `lower_bound<PCQ310Metrowerks14range_map<w,w>5entry,w>__3s...` | deviating, call-deviating (below-line,call-and-slot), 0.24 | confirmed | 1 caller agrees |
| 0x18c3a0 | 0x14d790 `lower_bound<PCQ310Metrowerks15range_map<w,Uc>5entry,w>__3...` | deviating, call-deviating (below-line,call-and-slot), 0.32 | confirmed | 1 caller agrees |
| 0x18c550 | 0x14d8e0 `classic__Q23std6localeFv` | deviating, call-deviating (below-line), 0.60 | confirmed | 1 caller agrees |
| - | 0x14e8a0 `__ct__Q23std59basic_string<c,T>FRCQ23std59basic_string<c,T>` | removed | corrected to 0x18d170 | 0x18d170 is the new MSL's copy constructor (copies the 12-byte short form, else reserve + replace core); 111 call-site places of SOCOM 1 copy-constructor calls hold it |
| - | 0x14e9b0 `init__Q23std59basic_string<c,T>FPCcPCcRCQ23std12allocator...` | removed | confirmed removed | member of the old reference-counted string; its caller's place now calls the replace core 0x18ca30 |
| - | 0x14eab0 `change_size__Q23std59basic_string<c,T>FUib` | removed | confirmed removed | old string member; the new string has no change_size |
| 0x18c850 | 0x14e770 `__ct__Q23std59basic_string<c,T>FPCcRCQ23std12allocator<c>` | deviating, call-deviating (below-line,call-and-slot,moved), 0.23 | confirmed | 17 call sites in paired callers agree (11 callers); body rebuilt on the new string (strlen, reserve, replace core 0x18ca30) |
| 0x18c8d0 | - `-` | new | new: `basic_string<char>::assign(const char*)` (guess) | replace(0, size(), s) through 0x18c920; 71 callers, the places where SOCOM 1 called assign(const char*, size_type) after an inline strlen |
| - | 0x14e4d0 `end__Q23std59basic_string<c,T>Fv` | removed | confirmed removed | old string code (336 bytes, not a plain end()); only caller unpaired |
| - | 0x14e620 `begin__Q23std59basic_string<c,T>Fv` | removed | confirmed removed | the same (328 bytes) |
| 0x18c920 | 0x14e450 `resize__Q23std59basic_string<c,T>FUic` | unsure, global (ambiguous,moved), 0.58 | wrong pair: split | 0x18c920 is replace(pos, n1, const char* s): strlen(s), then the core with (pos, n1, s, s+len); resize's 6 callers (SOCOM 1 soft keyboard) are all unpaired |
| 0x18ca30 | - `-` | new | new: `basic_string<char>::replace(size_type, size_type, const char*, const char*)` core (guess) | the only users of "basic_string: out_of_range" / "basic_string: length_error" in the string code; short-string flag in bit 0; called by every new string member |
| - | 0x14dee0 `replace__Q23std59basic_string<c,T>FUiUiUic` | removed | confirmed removed | replace(pos, n1, n2, c) of the old string; the callers' places now call 0x18c8d0 / 0x18ca30 |
| 0x18cf10 | 0x14dcd0 `compare__Q23std59basic_string<c,T>CFUiUiPCcUi` | deviating, string (below-line,moved), 0.34 | confirmed | the only user of "string compare: pos > len" on each side; callees in order |
| 0x224570 | 0x14d9b0 `__dt__Q23std38__vector_pod<Ui,Q23std13allocator<Ui>>Fv` | deviating, call-deviating (below-line,moved), 0.69 | confirmed | same body (free +8, delete this by flag); its 2 callers agree; the other 93 SOCOM 1 call sites now call operator delete directly or inline it |
| - | 0x14e310 `std::basic_string<char,std::char_traits<char>,std::alloca...` | removed | confirmed removed | old string member; only caller unpaired |
| 0x40da00 | 0x14e2b0 `assign__Q23std59basic_string<c,T>FPCcUi` | unsure, call-deviating (low-similarity,moved), 0.35 | wrong pair: split | 0x40da00 is game code (two $gp globals, a virtual call at +0x38, SetFaderOpacity(0.5), eight new callees), not MSL; the 41 SOCOM 1 callers of assign now call 0x18c8d0 |
| - | 0x4814b0 `__sinit_iostream.cpp` | removed | still unsure | static initialiser setting one guard byte; SOCOM 2 has two unpaired initialisers of the kind (0x549cb0: two guard bytes; 0x549ce0: a 16-bit table and one guard); nothing else reads the bytes |
| - | 0x4814d0 `__sinit_locale.cpp` | removed | still unsure | three guard bytes; the same two candidates, counts differ |
| 0x183ce0 | 0x145750 `__dt__Q23std8ios_baseFv` | deviating, vtable-slot, 0.86 | confirmed | vtable std::ios_base +0x8 on both sides, neighbouring slots paired; 6 callers agree; 6 calls in order |
| 0x184bf0 | 0x146630 `__dt__Q23std39basic_istream<w,T>Fv` | deviating, vtable-slot, 0.87 | confirmed | vtable std::basic_istream<wchar_t> +0x8 on both sides, neighbouring slots paired; 1 caller agrees; 2 calls in order |
| 0x184ea0 | 0x1468e0 `uflow__Q23std41basic_streambuf<c,T>Fv` | deviating, vtable-slot, 0.88 | confirmed | vtable std::basic_streambuf<char> +0x2c on both sides, neighbouring slots paired |
| 0x184f10 | 0x146960 `xsputn__Q23std41basic_streambuf<c,T>FPCcl` | deviating, vtable-slot, 0.91 | confirmed | vtable std::basic_streambuf<char> +0x34 on both sides, neighbouring slots paired; 1 call in order |
| 0x186fa0 | 0x148940 `imbue__Q23std39basic_filebuf<w,T>FRCQ23std6locale` | deviating, vtable-slot, 0.85 | confirmed | vtable std::basic_filebuf<wchar_t> +0xc on both sides, neighbouring slots paired; 6 calls in order |
| 0x187f70 | 0x1497e0 `showmanyc__Q23std39basic_filebuf<w,T>Fv` | deviating, vtable-slot, 0.70 | confirmed | vtable std::basic_filebuf<wchar_t> +0x20 on both sides, neighbouring slots paired |
| 0x188a00 | 0x14a220 `__use_facet<Q23std8ctype<c>>__3stdFRCQ23std6localeQ23std1...` | deviating, call-deviating, 0.88 | confirmed | 2 callers agree; 3 calls in order |
| 0x189fc0 | 0x14b7b0 `replace__Q23std15__locale_imp<1>FRCQ33std6locale5facetUi` | deviating, call-deviating, 0.93 | confirmed | 4 callers agree; 3 calls in order |
| 0x18a550 | 0x14bd00 `do_narrow__Q23std8ctype<w>CFPCwPCwcPc` | deviating, vtable-slot, 0.91 | confirmed | vtable std::ctype<wchar_t> +0x38 on both sides, neighbouring slots paired |
| 0x18c990 | 0x14dc40 `__ct__Q23std80_RefCountedPtr<Q23std15__locale_imp<1>,Q23s...` | deviating, call-deviating, 0.83 | confirmed | 1 caller agrees; 4 calls in order |

## (provider: MW runtime)

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x1811c0 | 0x142f60 `__destroy_new_array` | deviating, call-deviating (below-line), 0.64 | confirmed | 2 callers agree; 1 call in order |
| 0x1812d0 | 0x143070 `__construct_array` | deviating, call-deviating (below-line), 0.65 | confirmed | 27 callers agree |
| 0x181400 | 0x1431a0 `__construct_new_array` | deviating, call-deviating (below-line,call-and-slot), 0.42 | confirmed | 4 callers agree |
| 0x1815e0 | 0x1432f0 `__dynamic_cast` | deviating, call-deviating (below-line), 0.28 | confirmed | 29 callers agree; 1 call in order |
| 0x181ab0 | 0x143600 `__throw_catch_compare` | deviating, call-deviating (below-line), 0.66 | confirmed | 2 callers agree |
| 0x181d90 | 0x1438d0 `duhandler__3stdFv` | exact, exact-position (identical-copy), 1.00 | confirmed | stored in the handler table at the same slot (SOCOM 1 0x443708, SOCOM 2 0x505b98); calls through the terminate-handler slot |
| 0x181dc0 | 0x143900 `dthandler__3stdFv` | exact, exact-position (identical-copy), 1.00 | confirmed | stored at the terminate-handler slot (0x443700 / 0x505b90); calls abort |
| 0x182060 | 0x143b80 `__end__catch` | deviating, call (below-line), 0.50 | confirmed | 12 callers agree |
| 0x1820a0 | 0x143bc0 `__ThrowHandler__FP12ThrowContext` | deviating, call (below-line), 0.67 | confirmed | 1 caller agrees; 9 calls in order |
| 0x182250 | 0x143d50 `FindExceptionHandler__FP12ThrowContextP13ExceptionInfoPl` | deviating, call-deviating (below-line), 0.60 | confirmed | 1 caller agrees; 11 calls in order |
| 0x182590 | 0x144080 `__unexpected` | deviating, call-deviating (below-line), 0.47 | confirmed | 17 callers agree; 10 calls in order |
| 0x182980 | 0x144440 `UnwindStack__FP12ThrowContextP13ExceptionInfoPc` | deviating, call-deviating (below-line), 0.59 | confirmed | 2 callers agree; 33 calls in order |
| 0x1831d0 | 0x144cb0 `NextAction__FP14ActionIterator` | deviating, call-deviating (below-line,call-and-slot), 0.49 | confirmed | 2 callers agree; 33 calls in order |
| 0x183910 | 0x1453b0 `__PopStackFrame__FP12ThrowContextP13ExceptionInfo` | deviating, call-deviating (below-line,call-and-slot), 0.11 | confirmed | 2 callers agree; same ThrowContext offsets (0x220..0x234) and register restore; SOCOM 1 unrolled the copy loop 8 times, SOCOM 2 does not |
| 0x181260 | 0x143000 `__destroy_arr` | deviating, call, 0.89 | confirmed | 38 callers agree |
| 0x181820 | 0x143590 `__dt__Q23std9exceptionFv` | deviating, vtable-slot, 0.84 | confirmed | vtable std::exception +0x8 on both sides, neighbouring slots paired; 1 call in order |
| 0x181fb0 | 0x143ae0 `__DecodeSignedNumber__FPcPi` | deviating, call-deviating, 0.76 | confirmed | 6 callers agree |
| 0x1827a0 | 0x144260 `__dt__Q23std13bad_exceptionFv` | deviating, call-deviating, 0.94 | confirmed | vtable std::bad_exception +0x8 on both sides, neighbouring slots paired; 1 caller agrees; 1 call in order |
| 0x183520 | 0x144fd0 `FindExceptionRecord__FPcP13ExceptionInfo` | deviating, call-deviating, 0.72 | confirmed | 3 callers agree; 5 calls in order |
| 0x183850 | 0x145300 `__SetupFrameInfo__FP12ThrowContextP13ExceptionInfo` | deviating, call-deviating, 0.97 | confirmed | 3 callers agree; 3 calls in order |

## (provider: newlib)

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| - | 0x1641e8 `__ieee754_log` | removed | confirmed removed | its only caller log is removed (the speech library now calls logf) |
| 0x1a4b10 | 0x166c18 `__ieee754_logf` | unsure, exact (ref-kind), 1.00 | confirmed (exact) | equal code; callers logf (paired) and the new log10f core |
| 0x1a4df0 | - `-` | new | new: `__ieee754_log10f` | constants ivln10 0x3ede5bd9, log10_2lo 0x355427db, log10_2hi; calls __ieee754_logf |
| 0x1a4ed8 | - `-` | new | new: `__ieee754_powf` | tables bp {1, 1.5}, dp_h {0, 0x3f15c000}, dp_l {0, 0x35d1cfdc}; calls __ieee754_sqrtf, fabsf, scalbnf |
| - | 0x169688 `atan` | removed | confirmed removed | only caller CreateFreqWindow no longer calls it |
| - | 0x169b50 `ceil` | removed | confirmed removed | the 3 paired callers now call ceilf |
| 0x1a85b0 | 0x16a4c8 `tan` | exact, exact (caller-mismatch), 1.00 | confirmed (exact) | the only tan on each side; 4 calls in order; the caller changed |
| 0x1a8ea8 | 0x16add8 `logf` | exact, position (ambiguous,identical-copy), 1.00 | confirmed (exact) | its jump goes to __ieee754_logf (paired); the twins jump elsewhere |
| 0x1a8ec0 | - `-` | new (copy) | new: `log10f` | wrapper jumping to __ieee754_log10f |
| 0x1a8ed8 | - `-` | new (copy) | new: `powf` | wrapper jumping to __ieee754_powf; callers in the speech library |
| 0x3d7778 | 0x16ad30 `log` | deviating, call-deviating (below-line,moved), 0.50 | wrong pair: split | 0x3d7778 is a speech-library helper (copies a word array with memcpy; caller ControlTriggerLR), paired by position; log's callers now call logf |
| - | 0x423d28 `fclose` | removed | confirmed removed | callers (zAnim SI-script loaders) unpaired |
| 0x422988 | 0x424130 `_cleanup` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | its call goes to the paired reentrant function |
| - | 0x424818 `fscanf` | removed | confirmed removed | callers unpaired (the same loaders) |
| 0x423ba0 | 0x4253a0 `setlocale` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | its call goes to the paired reentrant function |
| 0x425fd0 | - `-` | new | new: `_puts_r` | strlen, then __sfvwrite with a second iov of "\n" (0x5314e0) |
| 0x426058 | - `-` | new (copy) | new: `puts` | loads _impure_ptr and jumps to _puts_r; caller zSysFifoKick |
| 0x426a68 | 0x4281c0 `srand` | exact, exact (caller-mismatch), 1.00 | confirmed (exact) | the only srand on each side; caller changed |
| - | 0x428a60 `rewind` | removed | confirmed removed | caller load_si_script unpaired |
| 0x4276e8 | 0x428e78 `signal` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | its call goes to the paired reentrant function; block order kept |
| 0x427710 | 0x428ea0 `_init_signal` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | the same |
| 0x427730 | 0x428ec0 `__sigtramp` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | the same |

## (provider: libgcc)

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| - | 0x16c9e0 `fptosi` | removed | confirmed removed | all 5 callers are in the push-to-talk codec, absent from SOCOM 2 |
| - | 0x16cad0 `fptoui` | removed | confirmed removed | the 25 paired callers convert inline now (no call at 33 of the places): code generation |

## (provider: unidentified GNU object)

| SOCOM 2 | SOCOM 1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x1a1290 | 0x162d88 `kCopy` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | all 52 functions of the object equal, same order, constant displacement 0x3e508; stored pointer agrees |
| 0x1a13c0 | 0x162eb8 `iPutTLBEntry` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e508 |
| 0x1a1420 | 0x162f18 `GetTLBEntry` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e508 |
| 0x1a1450 | 0x162f48 `iProbeTLBEntry` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e508 |
| 0x1a1460 | 0x162f58 `ExpandScratchPad` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e508 |
| 0x1a1d08 | 0x163808 `kCopy` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e500; stored pointer agrees |
| 0x1a2128 | 0x163c28 `kCopy` | exact, exact-position (identical-copy), 1.00 | confirmed (exact) | same block, displacement 0x3e500 |

## Settled pairs

For `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1):

```text
release	prototype	basis	checker	date
0x184080	0x145af0	11 callers agree (istream/ostream/filebuf constructors, imbue, RefCountedPtr); calls in order but the string destructor (new MSL)	apache-proto-check-clib	2026-12-13
0x185160	0x146bb0	vtable std::basic_streambuf<char> +0x18 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x185170	0x146bd0	vtable std::basic_streambuf<char> +0x14 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x1851b0	0x146c20	vtable std::basic_streambuf<wchar_t> +0x34 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x185440	0x146e80	vtable std::basic_streambuf<wchar_t> +0x24 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x185660	0x147060	vtable std::basic_streambuf<wchar_t> +0x18 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x185670	0x147080	vtable std::basic_streambuf<wchar_t> +0x14 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x1856a0	0x1470c0	1 caller agrees; 5 calls in order	apache-proto-check-clib	2026-12-13
0x1857f0	0x147220	1 caller agrees; 5 calls in order	apache-proto-check-clib	2026-12-13
0x185920	0x147370	2 callers agree; 7 calls in order	apache-proto-check-clib	2026-12-13
0x185ae0	0x147550	1 caller agrees; 5 calls in order	apache-proto-check-clib	2026-12-13
0x185c00	0x147690	2 callers agree; 7 calls in order	apache-proto-check-clib	2026-12-13
0x185dc0	0x147870	1 caller agrees; 5 calls in order	apache-proto-check-clib	2026-12-13
0x185ff0	0x147ab0	vtable std::basic_filebuf<char> +0x1c on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x1860b0	0x147b60	vtable std::basic_filebuf<char> +0x18 on both sides, neighbouring slots paired; 3 calls in order	apache-proto-check-clib	2026-12-13
0x186290	0x147d20	vtable std::basic_filebuf<char> +0x14 on both sides, neighbouring slots paired; 5 calls in order	apache-proto-check-clib	2026-12-13
0x186500	0x147f70	vtable std::basic_filebuf<char> +0x38 on both sides, neighbouring slots paired; 9 calls in order	apache-proto-check-clib	2026-12-13
0x186980	0x148390	vtable std::basic_filebuf<char> +0x30 on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x186e60	0x1487f0	1 caller agrees; 7 calls in order	apache-proto-check-clib	2026-12-13
0x1870b0	0x148a40	vtable std::basic_filebuf<wchar_t> +0x1c on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x187170	0x148af0	vtable std::basic_filebuf<wchar_t> +0x18 on both sides, neighbouring slots paired; 3 calls in order	apache-proto-check-clib	2026-12-13
0x187340	0x148ca0	vtable std::codecvt<wchar_t, char, int> +0x18 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x187350	0x148cb0	vtable std::basic_filebuf<wchar_t> +0x14 on both sides, neighbouring slots paired; 5 calls in order	apache-proto-check-clib	2026-12-13
0x1875d0	0x148f10	vtable std::basic_filebuf<wchar_t> +0x38 on both sides, neighbouring slots paired; 9 calls in order	apache-proto-check-clib	2026-12-13
0x187aa0	0x149390	vtable std::basic_filebuf<wchar_t> +0x30 on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x187fa0	0x149810	1 caller agrees; 7 calls in order	apache-proto-check-clib	2026-12-13
0x188240	0x149ac0	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x1884c0	0x149d20	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x188650	0x149eb0	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x188830	0x14a060	1 caller agrees; 3 calls in order	apache-proto-check-clib	2026-12-13
0x188db0	0x14a5d0	1 caller agrees; 3 calls in order	apache-proto-check-clib	2026-12-13
0x188f80	0x14a790	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x189160	0x14a940	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x1892f0	0x14aad0	2 callers agree; 2 calls in order	apache-proto-check-clib	2026-12-13
0x1894c0	0x14ac80	1 caller agrees; 17 calls in order	apache-proto-check-clib	2026-12-13
0x1897a0	0x14afa0	1 caller agrees; 17 calls in order	apache-proto-check-clib	2026-12-13
0x189a90	0x14b2d0	vtable std::codecvt<char, char, int> +0x20 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x189ac0	new	std::min<int>: returns &b if b < a else &a; outlined copy called by codecvt<char,char,int>::do_length (inline in SOCOM 1)	apache-proto-check-clib	2026-12-13
0x189ba0	0x14b3d0	vtable std::codecvt<wchar_t, char, int> +0xc on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x189c40	0x14b460	vtable std::codecvt<wchar_t, char, int> +0x10 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x189ce0	0x14b4f0	vtable std::codecvt<wchar_t, char, int> +0x20 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x189d20	0x14b530	vtable std::codecvt<wchar_t, char, int> +0x24 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
0x189d30	0x14b540	stores the ctype<wchar_t> vtable; caller agrees; same insert sequence (one more range_map<w,Uc> range in the new MSL)	apache-proto-check-clib	2026-12-13
0x18a0d0	0x14b8c0	vtable ctype<wchar_t> +0x8 on both sides; the range_map vector_deleter destructors inlined	apache-proto-check-clib	2026-12-13
0x18a1e0	0x14b9a0	vtable std::ctype<wchar_t> +0xc on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x18a2a0	0x14ba50	vtable std::ctype<wchar_t> +0x14 on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x18a320	0x14bad0	vtable std::ctype<wchar_t> +0x18 on both sides, neighbouring slots paired; 1 call in order	apache-proto-check-clib	2026-12-13
0x18a520	0x14bcd0	vtable std::ctype<wchar_t> +0x34 on both sides, neighbouring slots paired	apache-proto-check-clib	2026-12-13
removed	0x14be00	inlined: SOCOM 2 ~ctype<wchar_t> 0x18a0d0 calls operator delete directly	apache-proto-check-clib	2026-12-13
removed	0x14be70	inlined: SOCOM 2 ~ctype<wchar_t> 0x18a0d0 calls operator delete directly	apache-proto-check-clib	2026-12-13
0x18a5e0	0x14bd90	4 callers agree, 6 call sites at the same place; 2 calls in order	apache-proto-check-clib	2026-12-13
0x18a650	0x14bee0	1 caller agrees; 4 calls in order	apache-proto-check-clib	2026-12-13
0x18a8b0	0x14c0d0	1 caller agrees; 4 calls in order	apache-proto-check-clib	2026-12-13
0x18aaf0	0x14c2b0	1 caller agrees	apache-proto-check-clib	2026-12-13
0x18abb0	0x14c330	1 caller agrees	apache-proto-check-clib	2026-12-13
0x18ac80	0x14c3c0	9 callers agree; the others' call sites changed or inlined	apache-proto-check-clib	2026-12-13
0x18ada0	0x14c460	116 callers agree; 9 calls in order	apache-proto-check-clib	2026-12-13
0x18b3a0	0x14c940	1 caller agrees; 9 calls in order	apache-proto-check-clib	2026-12-13
removed	0x14d4f0	only caller is the removed vector_deleter destructor 0x14be00	apache-proto-check-clib	2026-12-13
removed	0x14d540	only caller is the removed vector_deleter destructor 0x14be70	apache-proto-check-clib	2026-12-13
0x18baa0	0x14cf20	1 caller agrees; 9 calls in order	apache-proto-check-clib	2026-12-13
0x18c100	0x14d590	4 callers agree; 1 call in order	apache-proto-check-clib	2026-12-13
0x18c1f0	0x14d650	4 callers agree; 1 call in order	apache-proto-check-clib	2026-12-13
0x18c2e0	0x14d710	1 caller agrees	apache-proto-check-clib	2026-12-13
0x18c3a0	0x14d790	1 caller agrees	apache-proto-check-clib	2026-12-13
0x18c550	0x14d8e0	1 caller agrees	apache-proto-check-clib	2026-12-13
0x18d170	0x14e8a0	basic_string copy constructor rebuilt with the MSL version: short form copied inline, else replace core 0x18ca30; stands at the copy-constructor call sites of paired callers	apache-proto-check-clib	2026-12-13
removed	0x14e9b0	old (reference-counted) MSL string member; the caller's place now calls the new replace core 0x18ca30	apache-proto-check-clib	2026-12-13
removed	0x14eab0	old MSL string member; no counterpart in the new string implementation	apache-proto-check-clib	2026-12-13
0x18c850	0x14e770	17 call sites in paired callers agree; constructor from const char*, rebuilt on the new MSL string	apache-proto-check-clib	2026-12-13
0x18c8d0	new	new MSL string: replace(0, size(), s); stands where SOCOM 1 callers called assign(const char*, size_type); name a guess	apache-proto-check-clib	2026-12-13
removed	0x14e4d0	old MSL string code; only caller unpaired	apache-proto-check-clib	2026-12-13
removed	0x14e620	old MSL string code; only caller unpaired	apache-proto-check-clib	2026-12-13
0x18c920	new	new MSL string: replace(pos, n1, const char*) = strlen + replace core 0x18ca30; callers 0x18c8d0 and 0x2286c0; not resize	apache-proto-check-clib	2026-12-13
removed	0x14e450	resize(n, c): its 6 callers (soft keyboard) have no partner; no new-MSL counterpart found	apache-proto-check-clib	2026-12-13
0x18ca30	new	new MSL string core: (pos, n1, first, last), strings basic_string: out_of_range / length_error; name a guess	apache-proto-check-clib	2026-12-13
removed	0x14dee0	old MSL string member; paired callers now call 0x18c8d0 / 0x18ca30	apache-proto-check-clib	2026-12-13
0x18cf10	0x14dcd0	only user of the string "string compare: pos > len" on each side; 5 calls in order	apache-proto-check-clib	2026-12-13
0x224570	0x14d9b0	same destructor body; its 2 callers are partners of SOCOM 1 callers; the other call sites inline it	apache-proto-check-clib	2026-12-13
removed	0x14e310	old MSL string member; only caller unpaired	apache-proto-check-clib	2026-12-13
0x40da00	new	game code (not MSL): $gp globals, virtual call, SetFaderOpacity(0.5); paired only by position of its one call	apache-proto-check-clib	2026-12-13
removed	0x14e2b0	assign(const char*, size_type) of the old string; the 41 paired callers' places now call 0x18c8d0	apache-proto-check-clib	2026-12-13
0x1811c0	0x142f60	2 callers agree; 1 call in order	apache-proto-check-clib	2026-12-13
0x1812d0	0x143070	27 callers agree	apache-proto-check-clib	2026-12-13
0x181400	0x1431a0	4 callers agree	apache-proto-check-clib	2026-12-13
0x1815e0	0x1432f0	29 callers agree; 1 call in order	apache-proto-check-clib	2026-12-13
0x181ab0	0x143600	2 callers agree	apache-proto-check-clib	2026-12-13
0x181d90	0x1438d0	stored at the unexpected-handler slot (SOCOM 1 0x443708, SOCOM 2 0x505b98); calls through the terminate-handler word	apache-proto-check-clib	2026-12-13
0x181dc0	0x143900	stored at the terminate-handler slot (SOCOM 1 0x443700, SOCOM 2 0x505b90); calls abort	apache-proto-check-clib	2026-12-13
0x182060	0x143b80	12 callers agree	apache-proto-check-clib	2026-12-13
0x1820a0	0x143bc0	1 caller agrees; 9 calls in order	apache-proto-check-clib	2026-12-13
0x182250	0x143d50	1 caller agrees; 11 calls in order	apache-proto-check-clib	2026-12-13
0x182590	0x144080	17 callers agree; 10 calls in order	apache-proto-check-clib	2026-12-13
0x182980	0x144440	2 callers agree; 33 calls in order	apache-proto-check-clib	2026-12-13
0x1831d0	0x144cb0	2 callers agree; 33 calls in order	apache-proto-check-clib	2026-12-13
0x183910	0x1453b0	2 callers agree; same ThrowContext fields and lq/sq restore; only the loop unrolling differs	apache-proto-check-clib	2026-12-13
removed	0x1641e8	only caller log (0x16ad30) removed; the speech callers use float logf	apache-proto-check-clib	2026-12-13
0x1a4b10	0x166c18	equal code; called by logf (paired) and by the new __ieee754_log10f 0x1a4df0	apache-proto-check-clib	2026-12-13
0x1a4df0	new	__ieee754_log10f: newlib constants ivln10 0x3ede5bd9, log10_2lo 0x355427db; calls __ieee754_logf	apache-proto-check-clib	2026-12-13
0x1a4ed8	new	__ieee754_powf: newlib tables bp {1,1.5}, dp_h 0x3f15c000, dp_l 0x35d1cfdc; calls __ieee754_sqrtf, fabsf, scalbnf	apache-proto-check-clib	2026-12-13
removed	0x169688	the paired caller CreateFreqWindow no longer calls it	apache-proto-check-clib	2026-12-13
removed	0x169b50	the 3 paired speech callers now call ceilf	apache-proto-check-clib	2026-12-13
0x1a85b0	0x16a4c8	equal code, the only tan on each side; 4 calls in order; caller changed	apache-proto-check-clib	2026-12-13
0x1a8ea8	0x16add8	wrapper jumping to __ieee754_logf (paired); its twins jump to other cores	apache-proto-check-clib	2026-12-13
0x1a8ec0	new	log10f: wrapper jumping to __ieee754_log10f 0x1a4df0	apache-proto-check-clib	2026-12-13
0x1a8ed8	new	powf: wrapper jumping to __ieee754_powf 0x1a4ed8	apache-proto-check-clib	2026-12-13
0x3d7778	new	speech-library helper (count of words, then memcpy), caller ControlTriggerLR; not newlib log	apache-proto-check-clib	2026-12-13
removed	0x16ad30	log: its 20 speech callers now call logf (float)	apache-proto-check-clib	2026-12-13
removed	0x423d28	callers zAnimLoadObjectMotionSIScript, load_si_script have no partner	apache-proto-check-clib	2026-12-13
0x422988	0x424130	equal code; its one call goes to the paired reentrant function	apache-proto-check-clib	2026-12-13
removed	0x424818	callers zAnimLoadObjectMotionSIScript, load_si_script have no partner	apache-proto-check-clib	2026-12-13
0x423ba0	0x4253a0	equal code; its one call goes to the paired reentrant function	apache-proto-check-clib	2026-12-13
0x425fd0	new	_puts_r: strlen and __sfvwrite of the string and "\n"	apache-proto-check-clib	2026-12-13
0x426058	new	puts: _impure_ptr then _puts_r 0x425fd0; caller zSysFifoKick	apache-proto-check-clib	2026-12-13
0x426a68	0x4281c0	equal code, the only srand on each side; caller changed	apache-proto-check-clib	2026-12-13
removed	0x428a60	caller load_si_script has no partner	apache-proto-check-clib	2026-12-13
0x4276e8	0x428e78	equal code; its call goes to the paired reentrant function	apache-proto-check-clib	2026-12-13
0x427710	0x428ea0	equal code; its call goes to the paired reentrant function	apache-proto-check-clib	2026-12-13
0x427730	0x428ec0	equal code; its call goes to the paired reentrant function	apache-proto-check-clib	2026-12-13
removed	0x16c9e0	callers only in the push-to-talk codec and client, absent from SOCOM 2	apache-proto-check-clib	2026-12-13
removed	0x16cad0	paired callers convert float to unsigned inline now (new compiler)	apache-proto-check-clib	2026-12-13
0x1a1290	0x162d88	object unchanged: 52 equal functions in the same order at displacement 0x3e508	apache-proto-check-clib	2026-12-13
0x1a13c0	0x162eb8	object unchanged: 52 equal functions in the same order at displacement 0x3e508	apache-proto-check-clib	2026-12-13
0x1a1420	0x162f18	object unchanged: 52 equal functions in the same order at displacement 0x3e508	apache-proto-check-clib	2026-12-13
0x1a1450	0x162f48	object unchanged: 52 equal functions in the same order at displacement 0x3e508	apache-proto-check-clib	2026-12-13
0x1a1460	0x162f58	object unchanged: 52 equal functions in the same order at displacement 0x3e508	apache-proto-check-clib	2026-12-13
0x1a1d08	0x163808	object unchanged: equal functions in the same order at displacement 0x3e500	apache-proto-check-clib	2026-12-13
0x1a2128	0x163c28	object unchanged: equal functions in the same order at displacement 0x3e500	apache-proto-check-clib	2026-12-13
```

Two more, outside these lists (see Findings); they move rows of other modules, so the coordinator
should route them:

```text
0x181130	0x141f60	new MSL ~basic_string (short-form test, then delete); stands at 210 call-site places where paired SOCOM 1 callers call __dt__basic_string 0x141f60 (old reference-counted body, inlined game delete)	apache-proto-check-clib	2026-12-13
```

## New and removed

New, with names where the library's interface or its constants make them plain:

- 0x189ac0 `std::min<int>(const int&, const int&)`: outlined copy (inline in SOCOM 1).
- 0x18c8d0 `basic_string<char>::assign(const char*)` (guess: it is `replace(0, size(), s)`; it could
  be `operator=(const char*)`).
- 0x18c920 `basic_string<char>::replace(size_type, size_type, const char*)` (guess from its
  arguments).
- 0x18ca30 the new string's `replace(pos, n1, first, last)` core (guess), owner of the
  "basic_string: out_of_range" / "length_error" throws.
- 0x1a4df0 `__ieee754_log10f`, 0x1a8ec0 `log10f`, 0x1a4ed8 `__ieee754_powf`, 0x1a8ed8 `powf`,
  0x425fd0 `_puts_r`, 0x426058 `puts`: newlib, named by their constants and calls.
- 0x40da00: game code, not MSL (a fader/menu routine: `SetFaderOpacity(0.5)`, two `$gp` globals);
  for the game module that owns its neighbours.
- 0x3d7778: a speech-library helper (writes a word count, then `memcpy`), caller `ControlTriggerLR`;
  for the speech middleware list.

Removed: the four `vector_deleter` destructor/`clear` instances of the `ctype<wchar_t>` range maps
(inlined into `~ctype<wchar_t>`); the old string members (`replace(n, c)`, `assign(s, n)`,
`append`, `resize`, `init`, `change_size`, and the two 336/328-byte functions the record names `end`
and `begin`); newlib `log`, `__ieee754_log`, `atan`, `ceil` (the speech library now uses float math:
`logf`, `ceilf`); `fclose`, `fscanf`, `rewind` (their only callers, the zAnim SI-script loaders, are
gone); libgcc `fptosi` (only the push-to-talk codec called it) and `fptoui` (converted inline).

## Still unsure

- `__sinit_iostream.cpp` (SOCOM 1 0x4814b0, one guard byte) and `__sinit_locale.cpp` (0x4814d0, three
  guard bytes): SOCOM 2 has two unpaired static initialisers of the same kind, 0x549cb0 (two guard
  bytes) and 0x549ce0 (fills a table of 16-bit values at 0x505bb2, then one guard byte; perhaps the
  wide `ctype` masks). Nothing else reads the guard bytes on either side, and the counts differ:
  likely successors, not provable.

## Findings outside these lists

- **0x181130 is the new MSL's `~basic_string`** (it tests the short-form bit, then deletes the
  buffer at +8). The tool pairs it with SOCOM 1 0x316ad0 `__dt__vector_deleter<C2DFontEntry>`
  (`ztwod_font.cpp`) at 0.731, above the line: wrong. At 210 call-site places its callers' SOCOM 1
  partners call 0x141f60 `__dt__basic_string<c,...>Fv` (today a removed row, a template copy owned by
  `main.cpp`); 5 places only line up with the font vector. The zTwoD check should look at 0x316ad0.
- **0x18d170 is the new string's copy constructor** (copies the 12-byte short form, else the replace
  core). The tool pairs it `unsure` with 0x24d0f0 `__dt__3LODFv`; settled above to 0x14e8a0, which
  leaves 0x24d0f0 to the LOD module's check.
- **0x180ed0 is the new string's `reserve`** (guess: checks the size against the maximum, prints and
  aborts, rounds the capacity with an 11-character short form). The tool pairs it `unsure` with
  0x2234b0 `basic_string::CharArray::addRef` (`int_material.cpp`): wrong.
- Other new MSL / runtime functions near these ranges that no list holds: 0x18d0a0, 0x18d200, 0x18d370
  (string members calling the replace core; 0x18d370 looks like `assign(first, last)`), 0x181990
  `std::bad_alloc::~bad_alloc` and 0x1819f0 `bad_alloc::what` (returns "bad_alloc"), 0x1818f0 a plain
  `operator new[]` calling `operator new` (SOCOM 1's 0x141920 `__nwa__FUi` jumps to the game's debug
  allocator instead), 0x181910 (not read).

## How the tool did

- `below-line` deviating: 77 rows, 76 right. The wrong one (newlib `log` / 0x3d7778) is a speech
  helper put into the place of a call whose callee changed (`log` became `logf`).
- `unsure`: 3 rows, 1 right (`__ieee754_logf`, equal code), 2 wrong (0x18c920 and 0x40da00, both
  library functions whose implementation was replaced; the tool took the nearest name at a call
  place or the moved address).
- new 9, removed 21: all confirmed except one removed row that is a pair (0x14e8a0, the string copy
  constructor, which the tool gave to `__dt__3LODFv`). The two static initialisers stay unsure.
- Flagged exact rows (`identical-copy`, `caller-mismatch`, `ambiguous`): 17, all right; a stored
  handler pointer, the one call each makes, or the unchanged GNU object (constant displacement
  0x3e508 / 0x3e500) decides each.
- What misled it: a library reimplemented between the builds (the string) and callees replaced by
  others (`log` to `logf`). Three of the six rows flagged `moved` were wrong.
- Sample: 31 rows (MSL 15, MW runtime 15, newlib 1): 30 right, 1 wrong (`log`).
- Cross-check: 468 pairs compared (all paired rows of the five modules), 83 differences looked at
  (callers moved, inlined or new in the game code; vtables shifted by the new `bad_alloc`), no wrong
  committed pair inside the modules; tracing the string calls found the three wrong pairs outside
  them listed under Findings.
