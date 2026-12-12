# Headless C++ build

This target builds an archive from the reconstructed C++ and links a small
gameplay test. It has no asset dependency. The complete game still requires
host services and the original Windows target remains available.

## Running checks

Run these commands from the repository root with Python 3.9 or later.

| Command | Requirements and result |
| --- | --- |
| `python3 portable/build.py services` | Native POSIX C++17 compiler. Runs the service tests in a temporary directory. |
| `python3 portable/build.py linux32` | GCC with 32-bit C++ development files, GNU binutils and an i386-capable Linux runtime. Builds the archive, checks symbol resolution and runs the gameplay test. |
| `python3 portable/build.py wasm` | Emscripten with em++, emar, pthread support and Node.js. Builds the archive and runs the gameplay test under Node. |

Use `-j 2` to limit concurrency. Use `--archive-only` to skip the executable.
The Linux option `--link-check` links the test without startup code or runtime
libraries on machines that cannot run i386 executables. The resulting probe
has no process startup code. Do not execute it.

Outputs go to `build-portable/<target>/`. The Linux build combines every
object with a relocatable link to detect duplicate definitions, checks for
unresolved legacy aliases and records external symbols in `imports.txt`.
This includes C++ and system libraries as well as host dependencies.

## Coverage

The generator reads the same source tree as the Windows build. It writes
temporary C++ with fixed-width types, explicit method arguments and GCC/Clang
linkage names in place of MSVC linker directives. Keep edits in the source
tree or generator. Generated files are replaced on each build.

The target includes AI, route search, vehicle dynamics, terrain, game rules,
scripts, resource handling and the frame update. It skips directdraw, input,
spans and video_mode. It selects sections of renderer, force_feedback, mfc,
crt and main_loop to retain path geometry, pools, collision queries, runtime
helpers and frame processing. Mixed units can still reference device methods.

The service tests cover synchronization, random sequences, paths, directory
searches, configuration, file mapping and Windows-1251 conversion. The gameplay
test links seven subsystem objects with dead code elimination. It exercises
vector math, torque, ramps, grid indices, complex multiplication, material time
wraparound and intrusive lists. It does not launch a world or validate every
function in the archive.

## Remaining work

* The data image and raw offsets require little-endian 32-bit pointers and
  32-bit long. Keep layout assertions enabled. Raw virtual tables and indirect
  calls still need signature checks under WebAssembly. A 64-bit host can run
  the standalone service tests.
* Some Win32 spellings remain as compatibility functions implemented with
  C++17 and POSIX. The file mapper supports whole writable views with writeback
  on unmap. The simulation defaults to a CPU factor of 1 and 128 MiB reported
  memory. A host may call `ht2_configure` before initialization. CD detection,
  the process mutex and loading desktop DLLs are disabled.
* The full data image references MFC lifecycle and UI methods, compound
  storage for saves, audio and video codecs, graphics and input. Some are
  declared in `host.h`, others are referenced directly by legacy tables.
  No dummy implementations are linked. Socket calls still require a browser
  transport. A browser host must also provide files, persistent saves and
  arrange worker scheduling for blocking code.
