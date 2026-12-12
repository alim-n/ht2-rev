# Hard Truck browser driving test

Open dist/HardTruck.html in a modern browser. The self-contained page embeds the Wasm module. No installation, server, game data, or network connection is required for the test drive.

Hold W or Up to start. Use A/D or Left/Right to steer, S/Down/Space to brake, P or Escape to pause, and R to restart. Touch controls appear on small screens. Reach Summit 3.2 km from the depot. The gearbox shifts automatically. Leaving the pavement slows the truck. Impacts reduce speed and count toward the delivery report.

## What runs

The six live Wasm exports are Car_RollingFactor, Car_EngineBrake, Car_EngineTorque, Car_ThrottleTorque, Car_WheelForce and Car_Resistance from src/truck/drivetrain.cpp. Car_Resistance invokes Car_RollingFactor. The record in linear memory uses the CarType layout in src/truck/car.h. The truck parameters are illustrative. The test uses rpm for both torque inputs and a brake coefficient selected for those units.

The browser host uses JavaScript, Canvas 2D, requestAnimationFrame, a 120 Hz fixed simulation step, keyboard and pointer events, and optional synthesized audio. The route, display, steering, speed integration, shifting policy and traffic are new. This build does not run WinMain, the original menus, full vehicle simulation, AI, map, or DirectX renderer. The original Windows target remains in the Makefile. Changes to the Windows build have not been compiled on Windows.

The Game folder button opens a local file picker. The page counts RES and B3D files, inspects B3D names and the node marker following Cluster_ReadFile, and tries to preview a supported DIB from the 32-bit king.exe resource directory. No executable code is run from that file. The page does not transmit any files. The selected files do not change the test route. Only synthetic resource fixtures have been tested.

## Rebuild from the repository root

Run `sh web/test.sh` using GCC 14 (g++-14), Python 3.10+ and Node 20+ on Linux. This runs the native clock, vector, matrix, plane and gearbox tests, builds the browser page, compares 401 input sets across six functions with the native code, and runs the simulation and file parser tests under Node. The Node host substitutes the DOM and canvas and therefore cannot verify rendering. An additional manual check is to open dist/HardTruck.html, accelerate and observe speed, gears and distance.

Run `python3 web/build.py` for the tested GCC 14 build alone. The fallback in web/gcc_wasm.py lowers only the specific straight-line and branching GCC optimized IR used here. It imports math functions from the browser, expands acyclic control flow, and assumes the checked record offsets. GCC dump formats vary. Do not extend this path to arbitrary engine code. The numeric comparison uses tolerance 1e-6 times the larger of one and the absolute reference value. It does not establish bit-for-bit equivalence to the Windows x87 build.

Run `python3 web/build.py --emcc` with an activated Emscripten SDK for the alternative direct C++ build. This path was not tested here. It uses the same HTML host and replaces the embedded module. The standalone drive.wasm file is an intermediate specific to the GCC path. Use the HTML for distribution.

## Integration work remaining

1. Test actual installation data with the file inspector. Use the source version v8.0 30.01.03 as the baseline. Confirm directory names, B3D markers, palettes and texture layouts before implementing scene decoding.
2. Port Scene_ReadNode and the matching RES loader, then render a single real mesh. Keep file reads restricted to the selected folder.
3. Replace the test vehicle record and integration with real type records, contacts and suspension. Validate against the Windows drive test. The portable math tests use -fno-strict-aliasing for legacy matrix row access.
4. Move the original frame logic behind a browser callback. Replace x86 linker aliases, memory image assumptions and untyped calls incrementally. WebAssembly indirect calls require matching signatures.
5. Replace the DirectDraw, DirectInput and audio paths, then integrate menus, world streaming, AI and saved games.
