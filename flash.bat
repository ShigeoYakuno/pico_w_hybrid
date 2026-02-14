@echo off
rem === このバッチは build フォルダに置く想定 ===
cd /d "%~dp0"

"C:\Program Files\Raspberry Pi\Pico SDK v1.5.1\openocd\openocd.exe" ^
  -s "C:\Program Files\Raspberry Pi\Pico SDK v1.5.1\openocd\scripts" ^
  -f interface/cmsis-dap.cfg ^
  -f target/rp2040.cfg ^
  -c "adapter speed 5000" ^
  -c "program hyb_blink.elf verify reset exit"