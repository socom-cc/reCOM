#!/bin/bash
# port/test-hooks/outcome/build.sh: TEST BUILD ONLY - SOCOM 2's prototype: missions that end by themselves (replay, success, failure, abort), with animation copies and heap checks.
# Sources: hook_outcome.cpp. Runs in the Linux side (WSL); see port/test-hooks/README.md.
# <pad> is a pad file (pad_*.txt here or in ../common) or a pad script; [flags] go to hook.sh
# after "--" (-D... to the compiler, -Wl,... to the linker).
set -u
D=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
HOOKSH=$D/../../tools/dev/hook.sh
# build.sh <build> <plan> [pad] [flags]     <plan>: one letter for each time the mission is played, R S F A
exec bash "$HOOKSH" "$1" "${3:-$D/pad_m51.txt}" "$D/hook_outcome.cpp" -- "-DSOCOM_HOOK_PLAN=${2:-S}" "${@:4}"
