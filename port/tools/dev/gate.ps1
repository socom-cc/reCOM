param(
    [string]$Build = "",            # WSL build dir under ~/.cache/socom (kept between runs: incremental);
                                    # default gate-<scratch folder name without boot->, one per worker
    [int]$Missions = 4,             # missions (= returns to the menus) in the round trip
    [switch]$SkipBuild,             # boot the ELFs of the last gate run again
    [switch]$BuildOnly,             # build the four ELFs and stop (boot them later with -SkipBuild)
    [string[]]$Only = @(),          # run only these checks: default, frontend, win, roundtrip (-Socom2: default, replay, roundtrip)
    [switch]$Socom2,                # SOCOM_GAME is the disc of SOCOM 2's prototype (SCUS-973.68): the three checks below
    [switch]$Release                # SOCOM_GAME is the release disc (SCUS-971.34), not the demo: frontend starts
                                    # at the main menu with the release's pad script, win and roundtrip start
                                    # at the m8 briefing (the release's second mission)
)
# gate.ps1: the full behaviour check of one tree, in one command. It builds the isolated tree
# (tree.sh --fresh: HEAD plus the scratch folder's mine.txt / shared.txt; an empty mine.txt = HEAD
# alone) and boots four test builds side by side:
#   default    no hook, no fake pad: reaches the main menu
#   frontend   fake pad through the options screens (port/test-hooks/common/pad_fe.txt;
#              -Release: pad_fe_release.txt from the main menu, where OPTIONS is the third entry)
#   win        the scripted m8 playthrough (port/test-hooks/win): debrief with every primary
#              objective and 7 secondary ones (demo 3/7 of 3, release 4/7 of 4/8)
#   roundtrip  menus -> m8 -> menus, -Missions times (port/test-hooks/state, malloc traced):
#              in-use equal at every return from the second on
# With -Socom2 three test builds instead (port/test-hooks/outcome, mission m51; missions end by themselves):
#   default    as above
#   replay     "Replay mission", then success, the debrief, back to the main menu
#   roundtrip  success, failure and abort, each followed by the menus and the mission again: in-use
#              memory after each mission as after the first one, within 1 KB
#              (in both animation copies exist when a mission ends, every release of memory is
#              looked at and the heap is walked as the mission is taken down)
# All fail on a STOP, a TLB miss, a jump to a wild address, an assert or a hook's "BAD" in the log. The ELFs are built one after
# the other in ONE build dir (only the fake pad file and the link differ), copied to the scratch
# folder as gate-<check>.elf, and booted together through pcsx2-boot.ps1, so the wall-clock time is
# the longest run (the round trip), not the sum (with the disc in a DVD drive, which one emulator
# holds at a time, they boot one after the other). The build dir is -Build, by default gate-<scratch
# folder name without boot-> (e.g. gate-limiter for build\port\boot-limiter), so workers running the
# gate side by side never share one. Each run ends when its evidence is in the log
# (pcsx2-boot.ps1 -DonePattern), not at a fixed time. Prints a table and exits 0 only if all passed.
# Needs SOCOM_PCSX2 and SOCOM_GAME (user-local) as pcsx2-boot.ps1 does.
. (Join-Path $PSScriptRoot '_dev.ps1')
$ErrorActionPreference = 'Continue'
$dir = Get-SocomScratch
# the build dir: never a name another worker's gate run uses at the same time
if (-not $Build) { $Build = 'gate-' + ((Split-Path -Leaf $dir) -replace '^boot-', '') }
try { Get-SocomPcsx2 | Out-Null; Get-SocomDisc | Out-Null } catch { "$($_.Exception.Message)"; exit 2 }
$wsl = Join-Path $PSScriptRoot 'wsl.ps1'
$boot = Join-Path $PSScriptRoot 'pcsx2-boot.ps1'
$w = Get-SocomWslArgs

# Seconds is a time limit, generous because several emulators share the machine (a loaded host
# runs them slower than real time); each run ends as soon as Done has been seen Count times.
$checks = @(
    @{ Name = 'default';   Seconds = 150; Done = 'MENU: CMenuState::Init done'; Count = 1; Extra = 8
       Build = { & $wsl fake.sh $Build '-' } },
    @{ Name = 'frontend';  Seconds = 300; Done = 'UI: SwitchMenu'; Count = $(if ($Release) { 9 } else { 10 }); Extra = 15
       Args = $(if ($Release) { '-m dlgMenu.rdr' } else { '' })
       Build = { & $wsl fake.sh $Build $(if ($Release) { 'port/test-hooks/common/pad_fe_release.txt' } else { 'port/test-hooks/common/pad_fe.txt' }) } },
    @{ Name = 'win';       Seconds = 520; Done = 'EXIT: debrief open'; Count = 1; Extra = 8
       Args = $(if ($Release) { '-m dlgAlaska_mission3.rdr' } else { '' })
       Build = { & $wsl port/test-hooks/win/build.sh $Build 'port/test-hooks/win/pad_a1.txt' '-DSOCOM_HOOK_WIN' } },
    @{ Name = 'roundtrip'; Seconds = (120 + 160 * $Missions); Done = 'heap return \d+ to the menus: largest'; Count = $Missions; Extra = 5
       Args = $(if ($Release) { '-m dlgAlaska_mission3.rdr' } else { '' })
       Build = { & $wsl port/test-hooks/state/build.sh $Build 'port/test-hooks/state/pad_idle.txt' '-DSOCOM_HOOK_MALLOC' "-DSOCOM_HOOK_MISSIONS=$Missions" } }
)
if ($Socom2) {
    $outcome = 'port/test-hooks/outcome/build.sh'
    $checks = @(
        $checks[0],
        @{ Name = 'replay';    Seconds = 260; Done = 'PAD: anchor menu\.2 '; Count = 1; Extra = 5; Plan = 'RS'
           Build = { & $wsl $outcome $Build 'RS' } },
        @{ Name = 'roundtrip'; Seconds = 480; Done = 'PAD: anchor menu\.4 '; Count = 1; Extra = 5; Plan = 'SFA'
           Build = { & $wsl $outcome $Build 'SFA' } }
    )
    # a fault ends a run too: nothing worth waiting for comes after it
    foreach ($c in $checks) { $c.Done += '|(?-i:STOP:|TLB [Mm]iss|unaligned address|OUTCOME: BAD)' }
}
if ($Only.Count -gt 0) { $checks = @($checks | Where-Object { $Only -contains $_.Name }) }
$t0 = Get-Date

$headFile = Join-Path $dir 'gate-head.txt'
if (-not $SkipBuild) {
    # what the ELFs are built from: HEAD at build time (the report names this, not a later HEAD)
    Set-Content -Encoding ascii $headFile ((& git -C $SocomRepo log --oneline -1) -replace '^(.{70}).*$', '$1')
    $out = & $wsl tree.sh --fresh 2>&1
    $out | Select-Object -Last 3
    if ($LASTEXITCODE -ne 0) { "gate: tree.sh failed"; exit 2 }
    foreach ($c in $checks) {
        $elf = Join-Path $dir "gate-$($c.Name).elf"
        if (Test-Path $elf) { Remove-Item $elf }
        $out = & $c.Build 2>&1
        $welf = ConvertTo-SocomWslPath $elf
        & wsl.exe @w -e bash -c "cp `"`$HOME/.cache/socom/$Build/socom_port.elf`" '$welf'" 2>$null
        if (-not (Test-Path $elf)) { "gate: build of '$($c.Name)' failed:"; $out | Select-Object -Last 15; exit 2 }
        "built $($c.Name)  ($([int]((Get-Date) - $t0).TotalSeconds) s)"
    }
}

if ($BuildOnly) { "gate: built in $([int]((Get-Date) - $t0).TotalSeconds) s; boot with -SkipBuild"; exit 0 }
$procs = @()
# a disc in a DVD drive is opened by one emulator at a time: the boots then run one after the other
$serial = (Get-SocomDisc) -match '^[A-Za-z]:\\$'
foreach ($c in $checks) {
    $elf = Join-Path $dir "gate-$($c.Name).elf"
    if (-not (Test-Path $elf)) { "gate: no $elf (build first)"; exit 2 }
    $log = Join-Path $dir "gate-$($c.Name).log"
    $rep = Join-Path $dir "gate-$($c.Name).run.txt"
    $ga = if ($c.Args) { " -GameArgs '$($c.Args)'" } else { '' }
    $cmd = "& '$boot' -Elf '$elf' -Log '$log'$ga -Seconds $($c.Seconds) -DonePattern '$($c.Done)' -DoneCount $($c.Count) -DoneExtra $($c.Extra) > '$rep' 2>&1"
    $p = Start-Process powershell -WindowStyle Hidden -PassThru -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command', $cmd
    $procs += $p
    Start-Sleep -Seconds 3
    if ($serial) {
        $end = (Get-Date).AddSeconds($c.Seconds + 120)
        while ((Get-Date) -lt $end -and -not $p.HasExited) { Start-Sleep -Seconds 5 }
    }
}
$longest = ($checks | ForEach-Object { $_.Seconds } | Measure-Object -Maximum).Maximum
$deadline = (Get-Date).AddSeconds($longest + 120)
while ((Get-Date) -lt $deadline -and @($procs | Where-Object { -not $_.HasExited }).Count -gt 0) { Start-Sleep -Seconds 5 }

# -Socom2: the plays ended as planned (the state CMission reports: 2 success, 3 failure, 4 aborted or
# replayed), with animation copies there, the replay loaded the mission again, and every other play
# gave its memory back
function Test-OutcomeLog([string]$name, [string]$log) {
    $plan = @($checks | Where-Object { $_.Name -eq $name })[0].Plan
    $plays = @(Select-String -Path $log -Pattern 'OUTCOME: play \d+ ends: (\w), (\d+) copies')
    $did = -join ($plays | ForEach-Object { $_.Matches[0].Groups[1].Value })
    $states = -join (Select-String -Path $log -Pattern 'MISSION: complete, state (\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
    $want = -join ($plan.ToCharArray() | ForEach-Object { @{ 'S' = '2'; 'F' = '3'; 'A' = '4'; 'R' = '4' }["$_"] })
    $copies = @($plays | ForEach-Object { [int]$_.Matches[0].Groups[2].Value } | Measure-Object -Minimum).Minimum
    $again = @(Select-String -Path $log -Pattern 'MISSION: ReOpen_Load done').Count
    $use = @(Select-String -Path $log -Pattern 'CORE: UnInit done \[brk 0x[0-9a-f]+ use (\d+)\]' | ForEach-Object { [int64]$_.Matches[0].Groups[1].Value })
    $menus = @(Select-String -Path $log -Pattern 'PAD: anchor menu\.\d+ ').Count
    $replays = @($plan.ToCharArray() | Where-Object { $_ -eq 'R' }).Count
    $returns = $plan.Length - $replays
    $why = @()
    if ($did -ne $plan) { $why += "plays '$did', planned '$plan'" }
    if ($states -ne $want) { $why += "mission states '$states', expected '$want'" }
    if ($plays.Count -gt 0 -and $copies -lt 1) { $why += 'no animation copies at the end of a play' }
    if ($again -ne $replays) { $why += "$again reload(s) for $replays replay(s)" }
    if ($use.Count -lt $returns -or $menus -lt $returns + 1) { $why += "$($use.Count) of $returns missions unloaded, main menu opened $menus time(s)" }
    $grown = if ($use.Count -gt 0) { ($use | Measure-Object -Maximum).Maximum - $use[0] } else { 0 }
    if ($grown -gt 1024) { $why += "memory NOT given back: $($use -join ' ')" }
    if ($why.Count -gt 0) { return @{ Ok = $false; Note = $why -join '; ' } }
    return @{ Ok = $true; Note = "plays $did, at least $copies copies, $returns return(s) to the main menu, in use after a mission $($use -join ' ') B" }
}

function Test-GateLog([string]$name, [string]$log) {
    if (-not (Test-Path $log)) { return @{ Ok = $false; Note = 'no log' } }
    $bad = @(Select-String -Path $log -Pattern 'STOP:|TLB [Mm]iss|unaligned address|ssert|OUTCOME: BAD' -CaseSensitive)
    if ($bad.Count -gt 0) { return @{ Ok = $false; Note = "$($bad.Count) STOP / TLB / wild jump / assert / BAD line(s): $($bad[0].Line.Trim().Substring(0, [Math]::Min(90, $bad[0].Line.Trim().Length)))" } }
    if ($Socom2 -and $name -ne 'default') { return Test-OutcomeLog $name $log }
    switch ($name) {
        'default' {
            $m = Select-String -Path $log -Pattern 'MENU: CMenuState::Init done' | Select-Object -First 1
            if ($m -and $m.Line -match '^\[\s*([\d.]+)\]') { return @{ Ok = $true; Note = "main menu at $($Matches[1]) s" } }
            return @{ Ok = $false; Note = 'the main menu was not reached' }
        }
        'frontend' {
            $n = @(Select-String -Path $log -Pattern 'UI: SwitchMenu').Count
            if ($n -ge 4) { return @{ Ok = $true; Note = "$n menu switches" } }
            return @{ Ok = $false; Note = "only $n menu switches" }
        }
        'win' {
            $m = Select-String -Path $log -Pattern 'EXIT: debrief open \(objectives (\d+)/(\d+)' | Select-Object -First 1
            if (-not $m) { return @{ Ok = $false; Note = 'no debrief' } }
            $o = "$($m.Matches[0].Groups[1].Value)/$($m.Matches[0].Groups[2].Value)"
            $t = if ($m.Line -match '^\[\s*([\d.]+)\]') { $Matches[1] } else { '?' }
            # every primary objective done (demo: 3 of 3, with 7 secondary; release: 4 of 4, with 7 of 8)
            $of = if ($m.Line -match 'objectives \d+/\d+ of (\d+)/(\d+)') { "$($Matches[1])/$($Matches[2])" } else { '' }
            $ok = if ($of) { $m.Matches[0].Groups[1].Value -eq ($of -split '/')[0] -and $m.Matches[0].Groups[2].Value -eq '7' } else { $o -eq '3/7' }
            return @{ Ok = $ok; Note = "debrief at $t s, objectives $o$(if ($of) { " of $of" })" }
        }
        'roundtrip' {
            $use = @(Select-String -Path $log -Pattern 'heap return (\d+) to the menus: arena \d+ in use (\d+)' | ForEach-Object { [int64]$_.Matches[0].Groups[2].Value })
            $big = @(Select-String -Path $log -Pattern 'heap return \d+ to the menus: largest free block (\d+)' | ForEach-Object { [int64]$_.Matches[0].Groups[1].Value })
            if ($use.Count -lt $Missions) { return @{ Ok = $false; Note = "$($use.Count) of $Missions returns" } }
            $flat = @($use | Select-Object -Skip 1 | Sort-Object -Unique).Count -le 1
            $onTop = @($big | Where-Object { $_ -lt 3000000 }).Count
            return @{ Ok = $flat; Note = "$($use.Count) returns, in use $($use[-1]) B $(if ($flat) { 'flat' } else { 'NOT flat: ' + ($use -join ' ') }); menu buffer above the break at $onTop return(s)" }
        }
    }
}

$fail = 0
""
"gate: built from $(if (Test-Path $headFile) { Get-Content $headFile -TotalCount 1 } else { '?' })$(if (Test-Path (Join-Path $dir 'mine.txt')) { $m = @(Get-Content (Join-Path $dir 'mine.txt') | Where-Object { $_ -and $_ -notmatch '^\s*#' }); if ($m.Count) { " + $($m.Count) file(s) of mine.txt" } })"
foreach ($c in $checks) {
    $log = Join-Path $dir "gate-$($c.Name).log"
    $rep = Join-Path $dir "gate-$($c.Name).run.txt"
    $r = Test-GateLog $c.Name $log
    $focus = if ((Test-Path $rep) -and (Select-String -Path $rep -Pattern 'focus kept: False' -Quiet)) { ' [focus NOT kept]' } else { '' }
    if (-not $r.Ok) { $fail++ }
    "{0,-5} {1,-10} {2}{3}" -f $(if ($r.Ok) { 'PASS' } else { 'FAIL' }), $c.Name, $r.Note, $focus
}
"gate: $(if ($fail) { "$fail FAILED" } else { 'all passed' }) in $([int]((Get-Date) - $t0).TotalSeconds) s (logs: $dir\gate-*.log)"
exit $(if ($fail) { 1 } else { 0 })
