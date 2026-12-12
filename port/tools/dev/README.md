# Port development tools

Helpers for the functional port lane (AGENTS.md "Functional port lane"): reading the reference ELF
and its DWARF, editing your test copy of the source, building isolated test builds with the pinned
ps2dev toolchain on the Linux side, and booting them in PCSX2. They are development aids only: none
of them is a public `python tools/socom.py` command, none mutates the tracker or Ghidra, and nothing
they produce is evidence for the matching stages. Test hooks live in
[`port/test-hooks/`](../../test-hooks/README.md).

All tools find the checkout from their own location. Outputs go to your scratch folder (ignored
`build/`) or to `~/.cache/socom` on the Linux side; the reference ELF is only read.

## How the pieces fit

```text
 checkout (HEAD + your files)                     Linux side (WSL), ~/.cache/socom
 ---------------------------                      --------------------------------
 tree.sh ------------------------------------->   tree-<name>/   isolated src/ + port/
   copy.txt / shared.txt / base.txt in scratch       |
 tb.sh (tree + test edits + fake + hook) ------>     v
 fake.sh <build> <pad>  ----------------------->  <build>/socom_port.elf  (fake-pad build)
 hook.sh / port/test-hooks/<f>/build.sh ------->  <build>/socom_port.elf  (+ --wrap test hook)
 default.sh <build> --------------------------->  <build>/socom_port.elf  (normal build check)
                                                     |
 Windows side                                        v
 run.ps1 -Build <build> -Name <run>   copies the ELF into the scratch folder, then
   pcsx2-boot.ps1                     boots it (second monitor, never takes focus, quiet), kills it
                                      after -Seconds, writes <run>.log and <run>-<t>.png
 lg.sh <run>.log                      the interesting log lines (HOOK / DIAG / STOP / exceptions)
```

From PowerShell, run any Linux-side script with `.\port\tools\dev\wsl.ps1 <script> [args]` (it
converts the path and forwards the variables below). From a WSL shell, run
`bash <checkout>/port/tools/dev/<script>` directly.

A typical test cycle:

```powershell
$env:SOCOM_SCRATCH = 'build\port\boot-mywork'      # your scratch folder (lists, edits, logs)
.\port\tools\dev\wsl.ps1 tree.sh --fresh             # isolated tree = HEAD + copy.txt files
.\port\tools\dev\wsl.ps1 tb.sh -k stance stc1 pad_s1.txt   # tree, fake pad, stance test hook
.\port\tools\dev\run.ps1 -Build stc1 -Name stc1 -Seconds 90 -Shots "60,85"
.\port\tools\dev\wsl.ps1 default.sh mywork-default  # the normal build still links
```

## Environment

| variable | used by | meaning |
| --- | --- | --- |
| `SOCOM_PCSX2` | pcsx2-boot, pcsx2-record, run, socom-run | PCSX2 executable or its folder (required to boot) |
| `SOCOM_GAME` | pcsx2-boot, pcsx2-record, run, socom-run, iso.py | the game disc image, or the root of the DVD drive holding the disc, e.g. `D:\` (required to boot; a drive is booted with PCSX2's `-disc` and reads much slower) |
| `SOCOM_WSL_DISTRO` | all WSL calls | WSL distribution (default: WSL's default), as `tools/_socom/port_toolchain.py` |
| `SOCOM_PS2DEV` | Linux-side scripts | pinned toolchain, default `$HOME/.local/share/socom/ps2dev-v2.0.0` (`python tools/socom.py port toolchain bootstrap`) |
| `SOCOM_SCRATCH` | all | your scratch folder: absolute, or relative to the checkout; default `build/port/dev` |
| `SOCOM_NAME` | Linux-side scripts | short worker name; default the scratch folder name without `boot-` |
| `SOCOM_TREE` / `TREE` | tree, fake, hook, tb, ccm, laycheck | isolated tree path / tree name under `~/.cache/socom` (default `tree-<name>`) |
| `SHARED` | tree.sh | another shared-edit list instead of `<scratch>/shared.txt` |
| `SOCOM_ELF` | ELF tools | reference ELF, default `support/socom.elf` |
| `SOCOM_DEV_CACHE` | DWARF tools | cache folder for `types.pkl`, default `build/port/cache` |

Emulator, disc image and BIOS paths are user-local: set them in your own shell or profile, never in
a tracked file, log or note.

## Tools

Reference ELF (`support/socom.elf`, read-only):

- `dx.ps1 <start> [end|+len]` - annotated disassembly of a function (PowerShell; size from the symbol table).
- `dis.sh [-z] [-r] <start> <end>` - raw objdump range (`-z` zero blocks, `-r` raw words).
- `disx.py [-f]` - annotates objdump output on stdin: lui/addiu and `$gp` targets with symbols and strings;
  `-f` (the audit packets) follows the branches, so a lui in a delay slot pairs with the use it reaches.
- `cz.py [-t reg=Class,...] [-k [-a] [-r 0xCALL=Class,...] [-p layouts.json]]` - compacts annotated output and
  names DWARF members on typed registers; `-k` (the audit packets) keeps every branch target's label,
  prints a delay-slot nop as `| nop`, names members only while the register still holds the typed value
  (also a call's result with `-r` and a loaded pointer member), bitfields by their bits; `-a` puts the
  address first on every line; `-p` adds the port's own member where its layout differs.
- `z.sh <start> <end|+size> [reg=Class]` - `dis.sh | disx.py | cz.py` (WSL, Linux or Git Bash).
- `nd.py` - on `cz.py` output: branches whose nop delay slot is followed by a real instruction.
- `zs.sh [-F] [-f file] <pattern> [n]` - search the cached full disassembly, with the containing function.
- `bitrd.sh <offset>` - `lbu` + `dsll32` bitfield readers of an offset.
- `od.sh <start> <end>` / `od.sh -h` - hex dump of ELF data / section headers.
- `sym.py <regex> | 0xADDR [n] | -s 0xVA...` - symbol lookup, word dump with pointer symbols, C strings.
- `symsize.py 0xADDR` - size of the symbol at an address (1024 when unknown).
- `xref.py 0xADDR...` - `jal` callers with their containing functions.
- `addrref.py 0xADDR...` - lui/addiu (lui/ori) pairs that build an address.
- `strref.py <regex>...` - strings matching a regex, with their code references.
- `fstr.py 0xADDR [n]` - strings and symbols a function references (hi/lo pairs and `$gp`).
- `fl.py 0xVA...` - 4-byte value as float / int / hex.
- `vt.py <vtable> <nslots>` - vtable slots to symbols.
- `sinitvals.py <asm> <off> [base]` - emulates a straight-line `__sinit` and prints the stored words.
- `ctree.py <addr> [depth] [--all]` - direct call tree with sizes and port status (W written, S stub).
- `reach.py <addr>... [--depth N]` - stubs reached from roots through written port functions.
- `animenum.py <value|name>...` - AnimType enumerator lookup (`src/gamez/zAnim/zanim.h`).

DWARF (rows generated once from `python tools/socom.py debug import-plan --rows`, cached):

- `dw.py <type>... [-a]` - compact DWARF layout of a type.
- `off.py <Class> <off>...` / `mem.py <Class> [off...]` - member at an offset (bases flattened).
- `denum.py <Enum>...` - DWARF enumerators.
- `lay.py <Class> <header>...` + `laycheck.sh [-a] <name>...` - compile-time port vs DWARF layout table.

Port source status (`src/` skeleton fences):

- `fences.py <regex>` - fence status (W/S/?) of functions; importable by the other tools.
- `status.py <mangled>... | -f <asm>` - port status of functions.
- `stubchk.py <regex>...` - which matching fences are still empty.
- `survey.py [file-regex]` - per file: fences with ELF address, size and status.
- `auditlist.py [--band large|medium|small] [--modules RE] [--split N | --fns N] [--out NAME] [--summary]` -
  lists of fenced functions still to judge for the correctness audit (`docs/port/AUDIT_PLAN.md`);
  writes `build/port/audit/<NAME>.md`; `--fns 300` makes lists of about 300 functions of whole files.
- `auditpack.py <list> [--rows 1,3-5] [--by-file] [--out DIR]` - one ready-to-read packet per function
  of an audit list (`build/port/audit/packets/<list>/<row>-<address>.md` + `INDEX.md`), or with
  `--by-file` one per source file (`f<n>-<file>.md`, for the small band) with the shared facts once:
  the `disx.py -f | cz.py -k -a` disassembly (the address on every line) with calls and data names
  demangled, float words, short strings, data words and small literal objects decoded, string pointers
  and jump tables resolved, members (bitfields by bit) named on typed registers, the port's layout
  beside DWARF's where they differ; the function's own definition (found by its demangled name) with
  line numbers; the bodies of the helpers it calls (same file, inline, `Base::` calls, inlined port
  helpers of other files, a forwarder's callees); DWARF and port header values of the enums it names;
  a return-value check against the ELF's callers; vtable slots of its virtual calls; the members and
  callee declarations it uses; ELF callers; lines of `docs/port/notes/*.md` naming it. Over 3,000
  bytes the disassembly is in `.part<k>.md` files cut at labels; a by-file packet of more than 40
  functions puts them in `.part<k>.md` files. Needs `<scratch>/ref.dis` (`refdis.sh`) and reads
  `<scratch>/fp/head.lay.json` (`portlay.sh`, made when missing; `--fp NAME`).
- `fpbuild.sh <commit> <name>` - "fingerprint" build of a commit for auditscan (`-O2 -g`, inlining,
  IPA cloning, tail merging and devirtualisation off): `<scratch>/fp/<name>.{elf,dis,syms,commit}`.
- `portlay.sh [name]` - the port's class layouts (members, bitfield bits, bases) from that build's debug
  info into `<scratch>/fp/<name>.lay.json` for `auditpack.py` (about 20 s).
- `auditscan.py [--build NAME] --list <list> | --all | --fn 0xADDR` - compares each fenced function
  with the ELF on compiler-independent features (calls by readable name, flattened where one side
  inlined; float words, one-ulp pairs; integer and compare constants; strings; member offsets
  loaded / stored and their width; globals stored / read; float operation counts; indirect calls)
  and writes `build/port/audit/scan-<list>.md` (ranked, differences in words) or `scan-all.md`.
  What a score means is measured in `build/port/audit/SCAN_VALIDATION.md` (`auditval.py --collect`
  / `--report`, on the verdicts of `docs/port/notes/audit-*.md`): it orders, it cannot see guards,
  float operation order or call arguments, and in functions of 700 bytes or more nothing scores 0.
- `auditlib.py` - the readers both share (ELF, objdump text, names, fences and definitions,
  features, typed registers, DWARF enumerators, vtables, verdict rows).
- `refdis.sh` - copies the cached full reference disassembly to `<scratch>/ref.dis`.
- `incpath.py <from-header> <to-suffix>` - include chains between headers.

Edits (on your own files or the isolated tree; keep each file's line endings):

- `rep.py <defs> [--dry]` - replace whole function definitions by fence name (`SOCOM_REP_ROOT` = tree).
- `srep.py <root> <edits>` - literal `@@@ file / old / @@= / new` replacements (`SREP_TOUCH=1` records them).
- `ed.py <edits>` - `=== FILE` / `<<< OLD` / `>>> NEW` block edits.
- `multi_replace.py <file> <edits>` - several fence-region replacements in one file.
- `splice.py <file> <marker> <tail>` - replace from a unique marker line to the end of a file.
- `fixnl.py <file>...` - repair inline-asm `\n\t` escapes broken by a shell layer; uniform line endings.
- `squash.py <decompile.c>` - compress Ghidra VU0 loops and copies in a decompile listing.
- `diag.py <tree> <spec>` - test-tree-only trace statements at the start of fenced functions.
- `stubcmd.py <tree>` - test-tree-only: empty command-tick stubs trace and `return 1`.

Isolated tree and builds (Linux side; `env.sh` holds the shared settings):

- `tree.sh [--fresh]` - isolated tree = HEAD + `copy.txt` files + `shared.txt` edits (+ `base.txt`).
- `gate.ps1 [-Only default,frontend,win,roundtrip] [-Missions n] [-BuildOnly | -SkipBuild] [-Build <dir>]` - the full behaviour check of the tree in one command: four test builds from one build dir (`-Build`, default `gate-<scratch folder name without boot->`, so parallel gate runs never share one), booted side by side (default boot, options screens with `port/test-hooks/common/pad_fe.txt`, the scripted winning playthrough, the menus round trip), a PASS / FAIL table from the logs. The coordinator runs it on each merged commit.
- `fake.sh <build> <pad|->` - configure and link a fake-pad (or plain) build of the tree.
- `hook.sh <build> <pad> <source>... [-- flags]` - fake-pad build plus test-hook sources with `--wrap`.
- `tb.sh [-d spec] [-s] [-k feature|source] <build> <pad> [edits] [-- flags]` - the whole test-build pipeline.
- `default.sh <build>` - fresh default tree and normal link (no hooks, no fake pad, no test edits).
- `ccm.sh [-r] <src files>` - syntax check with the port flags (errors only).
- `ccs.sh <file.cpp> [tree]` - one unit to assembly with the port flags.

Port build ELF (`<build>` = a name under `~/.cache/socom`, a build dir or an ELF path):

- `a2l.sh <build> <addr>...` - function and file:line of addresses.
- `pdis.sh <build> <start> <end> | <build> <regex>` - disassembly of a range or of matching functions.
- `pnm.sh [-m] <build> <a,b,c>` - symbols matching patterns (`-m` mangled, game library).
- `pword.sh <build> <addr> [n]` - words with the symbols they point to.
- `hdr.sh <build>` - section headers. `chk.sh <build>...` - wrap count and fake-pad setting.
- `flags.sh <build>` - the game library compile flags. `errctx.sh <build> <pattern> [n]` - lib.log context.

Emulator and data (Windows side):

- `run.ps1 -Build <b> -Name <run> [-Seconds n] [-Shots "t1,t2"]` - copy the ELF out of WSL and boot it once.
- `pcsx2-boot.ps1 -Elf <elf> -Log <log> [-Seconds] [-Shots] [-ShotPrefix]` - batch boot on the
  secondary monitor without taking focus (PrintWindow screenshots, watchdog, stale-run cleanup).
- `pcsx2-record.ps1 ... -Video <mp4> [-From] [-To] [-StartPattern]` - the same plus a window-only clip (ffmpeg).
- `set-appvolume.ps1 -ProcessId <pid> [-Level 0.15]` - one process's slider in the Windows mixer.
- `socom-run.ps1 [-WorkingTree] [-SkipBuild] [-Monitor2] [-NoLaunch]` - build the normal game from HEAD
  (or the working tree) and play it in PCSX2 (GUI left running; log `build/port/play/last-run.log`).
- `lg.sh <log> [n] [regex]` - interesting lines of a boot log.
- `zoom.py <png> <x0> <y0> <x1> <y1> [scale] [out]` - crop and upscale a screenshot region (Pillow).
- `iso.py [<image>] [ls [prefix] | get <path> <out>]` - read-only ISO9660 walk of the disc image, or of the disc in a DVD drive (`D:`, read raw).
- `zar.py <file> [tree|get|hex]`, `rdr.py <zar> <name>`, `zseq.py <zar> <anim>` - read game archives
  extracted to your scratch folder (never commit disc data).

Test-hook headers (include from a hook, see `port/test-hooks/README.md`):

- `hook_freecam.h` - test camera: look at a point or follow a node for chosen frames, then give it back.
- `hook_skipcams.h` - skip the m8 mission cameras with SELECT; tells a pad script to wait while they run.

Shared settings: `_dev.py` (Python: repo root, ELF, scratch, DWARF cache), `env.sh` (bash),
`_dev.ps1` (PowerShell: emulator, disc, WSL calls), `wsl.ps1` (run a Linux-side script).
