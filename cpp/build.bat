@echo off
rem Сборка игры. Нужен w64devkit; путь к нему можно поменять в следующей строке.
if "%W64%"=="" set "W64=%USERPROFILE%\cpp-tools\w64devkit"
set "PATH=%W64%\bin;%PATH%"
cd /d "%~dp0"
if not exist obj mkdir obj
for %%f in (game audio gfx draw ui main) do (
  echo %%f.cpp
  g++ -std=c++20 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -c src\%%f.cpp -o obj\%%f.o || exit /b 1
)
g++ obj\game.o obj\audio.o obj\gfx.o obj\draw.o obj\ui.o obj\main.o -o NightDelivery.exe -static -s -municode -mwindows -ld2d1 -ldwrite -lwinmm -lcomdlg32 -lole32 || exit /b 1
move /y NightDelivery.exe "НочнаяДоставка.exe" >nul || exit /b 1
echo Готово: НочнаяДоставка.exe
