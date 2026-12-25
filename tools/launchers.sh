#!/bin/bash
D=$1
make_bat() { # name args
cat > "$D/$1" <<BAT
@echo off
setlocal
cd /d "%~dp0"
if not exist "xash3d.exe" (
    echo ERROR: xash3d.exe was not found.
    echo Extract this zip into your Xash3D folder, next to xash3d.exe and valve.
    pause
    exit /b 1
)
if not exist "valve\\maps\\c0a0.bsp" (
    echo ERROR: valve\\maps\\c0a0.bsp was not found - copy your Half-Life valve folder here.
    pause
    exit /b 1
)
start "" "%~dp0xash3d.exe" -game ultimate -console $2
BAT
sed -i 's/$/\r/' "$D/$1"
}
make_bat "Play Half-Life Ultimate.bat" "+map c0a0"
make_bat "Play Ultimate Menu.bat" ""
make_bat "Play Uplinked.bat" "+exec uplinked_start.cfg"
make_bat "Play Anti-Climax.bat" "+map anticlimax"
make_bat "Play Hazard Course.bat" "+map hazard01"
