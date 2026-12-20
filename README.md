ROB RUN - External (source)
Made by "broskie_king."

External overlay + manually mapped kernel driver. Nothing is injected into the
game process, no D3D/DXGI hook is used.

LAYOUT
  BRSK-external\    the project (overlay, features, sdk, driver user-mode side, kernel module, dumper)
  imgui\            ImGui master, already in place

  keep both folders next to each other - the project includes ..\imgui and ..\km,
  so moving the project out of this layout will break the build.

BUILD - OVERLAY
  open BRSK-external\BRSK-external.sln, select x64 / Release, build.
  output: BRSK-external\build\Release\BRSK-external.exe
  or just run BRSK-external\build.bat (same thing through MSBuild)

BUILD - DRIVER
  run BRSK-external\km\build_km.bat
  needs WDK 10.0.28000 and the MSVC x64 toolchain
  output: BRSK-external\km\bin\Release\*.sys

RUN
  1. map the driver with any mapper
  2. start the overlay, it connects to the driver and verifies the build id
  3. INSERT or F2 opens the menu

OFFSETS
  game\offsets.hpp holds the offsets the SDK uses. When the game updates,
  regenerate it with the dumper:
    cd BRSK-external\dumper
    run.bat
  The 41 MB static dump from reversing is not shipped - nothing reads it."# 242323" 
