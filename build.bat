@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist dist mkdir dist
where g++ >nul 2>nul
if errorlevel 1 (
  echo [Error] 找不到 g++，請先安裝 MinGW-w64，並把 bin 加到 PATH。
  pause
  exit /b 1
)
g++ -std=c++20 -O2 -pthread -o dist\ArknightsCircuitRepair.exe main.cpp -lws2_32
if errorlevel 1 (
  echo [Error] 編譯失敗，請檢查 g++ 安裝或原始碼。
  pause
  exit /b 1
)
echo [OK] 已建立 dist\ArknightsCircuitRepair.exe
pause
