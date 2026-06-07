#!/usr/bin/env bash
set -euo pipefail

cd "/c/Users/ACS/Documents/Codex/data_s/Data Security"

export PATH="/usr/bin:/mingw64/bin:$PATH"
export HOME="C:/Users/ACS/Documents/Codex/data_s/Data Security/build-temp"
export TMP="$HOME"
export TEMP="$TMP"
export TMPDIR="$TMP"

/mingw64/bin/windres "Program Installer/installer_icon.rc" -O coff -o "build-temp/installer_icon.res"
/mingw64/bin/g++ -std=c++17 -O2 -Wall -Wextra -static -static-libgcc -static-libstdc++ -mwindows \
    "Program Installer/DataSecurityInstaller.cpp" "build-temp/installer_icon.res" \
    -o "Program Installer/DataSecurity_Setup.exe" \
    -lcomctl32 -lole32 -lshell32 -luuid
