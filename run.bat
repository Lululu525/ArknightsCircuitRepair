@echo off
chcp 65001 >nul
cd /d "%~dp0"
if exist dist\ArknightsCircuitRepair.exe (
  dist\ArknightsCircuitRepair.exe 8080
) else (
  echo 尚未找到 dist\ArknightsCircuitRepair.exe
  echo 請先執行 build.bat 編譯 Windows exe。
  pause
)
