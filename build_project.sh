#!/usr/bin/env bash
set -euo pipefail

cd "/c/Users/ACS/Documents/Codex/data_s/Data Security"

export PATH="/usr/bin:/mingw64/bin:$PATH"
export HOME="C:/Users/ACS/Documents/Codex/data_s/Data Security/build-temp"
export TMP="$HOME"
export TEMP="$TMP"
export TMPDIR="$TMP"

CXX=/mingw64/bin/g++
WINDRES=/mingw64/bin/windres
CXXFLAGS=(-std=c++17 -O2 -Wall -Wextra -static -static-libgcc -static-libstdc++)
WINFLAGS=(-mwindows)
LIBS=(-lbcrypt -lcrypt32 -lcomdlg32 -lole32 -loleaut32 -luuid -lshell32 -lshlwapi)

"$WINDRES" "app_icon.rc" -O coff -o "build-temp/app_icon.res"
"$CXX" "${CXXFLAGS[@]}" "${WINFLAGS[@]}" "Data Security.cpp" "build-temp/app_icon.res" -o "bin/DataSecurity.exe" "${LIBS[@]}"
"$CXX" "${CXXFLAGS[@]}" "${WINFLAGS[@]}" "UsbDetection.cpp" -o "bin/UsbControl.exe"
"$CXX" "${CXXFLAGS[@]}" "${WINFLAGS[@]}" "UnlockUsb.cpp" -o "bin/UnlockUsb.exe" "${LIBS[@]}"
"$CXX" "${CXXFLAGS[@]}" "Extenc.cpp" -o "bin/Enc.exe"
"$CXX" "${CXXFLAGS[@]}" "Extdec.cpp" -o "bin/Dec.exe"
"$CXX" "${CXXFLAGS[@]}" "EncryptUsbfiles.cpp" -o "bin/CryptoEnc.exe"
"$CXX" "${CXXFLAGS[@]}" "test2.cpp" -o "bin/CryptoDec.exe"
"$CXX" "${CXXFLAGS[@]}" "startexe.cpp" -o "bin/12345.exe"

cp -f bin/*.exe .
