# Charge Boots

Windows x64 add-on for Ratchet & Clank 2 on PAL and both NTSC-U revisions. PAL was tested in-game. The NTSC-U builds use the matching OpenRAC addresses and 60 Hz timings. In-game tests for the two NTSC-U revisions are pending.

Double-tap and hold the charge button as usual. The left stick steers from launch, and the boots keep their burst speed through the cruise. Release the charge button to stop.

Under **Fire while charging** in the mod settings, turn on a weapon to allow it to fire during a charge. Each switch starts off and applies to the weapon's upgrades too. The **TELT II / RYNO II** switch covers both language names.

Import the release ZIP in the OpenRAC Launcher Mods tab.

## Build

The release uses OpenRAC mod API 1.36. The build requires CMake 3.24 or newer, a C++17 compiler, and Python 3 for fetching and packaging the SDK.

```sh
python tools/fetch_sdk.py
cmake -S . -B build
cmake --build build --config Release
python .sdk/openrac-mod-sdk-1.36.0/tools/package_mod.py build/package/rac2_charge_boots -o dist
```
