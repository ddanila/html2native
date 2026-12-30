# html2native

Package a trusted, self-contained UTF-8 HTML app as a single Windows or Linux executable. Each output carries the unchanged page, a modified [Tilefinch](https://github.com/stjanovitz/tilefinch/tree/d8ec5f146ce80e2a49d516ddabd8103afe862de4) engine with QuickJS and WebAssembly, a DejaVu font and license notices. A packaged app needs no Python, browser, WebView2, installer, web server or Internet connection.

## Try it

Extract the [kit for your target platform](https://github.com/ddanila/html2native/releases) and run these commands from its directory with Python 3.10 or later. To package on another operating system, use the same Python commands with an explicit target and its matching template beside the script (`runtime.exe` for Windows x64, `runtime-x86.exe` for legacy Windows or `runtime` for Linux).

### Windows x64

```powershell
python html2native build examples/hello.html --target windows-x86_64 --title Counter -o counter.exe
python html2native verify counter.exe --html examples/hello.html
.\counter.exe
```

The Win32 GUI targets Windows 10 and 11. Only Windows system DLLs are allowed. The kit is unsigned and Windows may display a reputation warning. Check the SHA-256 with `Get-FileHash` before running downloads. Use the included notices or capture `--licenses` with stdout redirected. Pass `--icon ural-1` for the DAC console lamp icon.

### Linux x86-64

```sh
python3 html2native build examples/hello.html --target linux-x86_64 --title Counter -o counter
python3 html2native inspect counter
python3 html2native verify counter --html examples/hello.html
./counter --licenses
./counter
```

The static Linux build uses musl and XCB. It needs Linux procfs and a local 24-bit X11 or XWayland display.

Keep xp-imports.txt beside the converter for legacy verification. Use a new output path and pass `--notices credits.txt` to include your application's license and credits. The packer appends the title, optional notices, unchanged HTML, an H2NAPP01 footer with four little-endian lengths, and a SHA-256 digest. Verification checks the checksum and ELF headers or PE sections and DLL imports without running the app. A checksum detects corruption. Authenticate the source and verify published hashes separately.

## Scope

This is an experimental desktop host for offline pages up to 4,000,000 bytes. It does not collect dependencies, transpile JavaScript or provide a sandbox. Only package code and open files you trust. HTTP is compiled out, external links are declined, and the synthetic page origin is local to the view. There is no persistent profile. Windows reads resources from the executable. Linux uses an anonymous memory file for the font. File operations require an explicit path.

Windows preserves proportions when resized. The page uses a 1280-pixel layout width and a height of 480 to 900 pixels. Extra space outside the page is padded. Windows x64 renders directly at client resolution up to 1920 × 1080. Larger windows scale the largest proportional frame that fits those limits. Tiny windows (under 480 × 240 content) and the legacy x86 host scale the original layout. Set `H2N_FIXED_FRAME=1` before launch to compare the original sizing. Linux scales a fixed 1280 × 900 view. Use the wheel to scroll, Tab and Enter to activate controls, Ctrl and + or − to zoom, Ctrl and 0 to reset zoom, and the window close button to exit. For file controls, focus Choose File and press Enter. Use the native Unicode file dialog on Windows. On Linux, type an ASCII path relative to the working directory or an absolute path. Enter confirms, Escape cancels and Ctrl+U clears the entry. Files are limited to 4,000,000 bytes. Saves require an unused name. Complex sites and full browser compatibility are outside this project.

## Build from source

On x86-64 Linux install GCC, binutils, Git, curl, CMake, Ninja, Python, GNU tar, gzip, xz and patch. Run from the repository root.

```sh
tools/prepare
JOBS=4 tools/build
tests/smoke
tools/package
```

Preparation fetches a pinned Tilefinch checkout and checks Alpine sysroot packages and license archives against SHA-256 locks. CMake fetches the engine's pinned dependencies. Use a fresh build directory when changing the engine pin. The [Linux workflow](.github/workflows/linux.yml) also runs the Ural-1 workload and Xvfb desktop checks. Manual dispatch from main publishes the kit.

### Windows builds

Run `tools/win-build` from an MSYS2 UCRT64 shell with the packages listed in the [Windows workflow](.github/workflows/windows.yml). Run `python tools/win-package.py` after verification to produce the kit and checksum. The Windows build uses software bounds checks in the WAMR interpreter, native Windows randomness and no custom persistent storage callbacks.

To cross-compile from Linux, first build the Linux runtime as above to regenerate the QuickJS bootstrap. Install MinGW-w64 x64 (POSIX GCC, G++, binutils), Perl and make. Use `tools/win-deps` followed by `tools/win-build`. Configure a fresh build directory when changing platforms or engine pins. For the integration test use the pinned HTML and deck from the workflow and run `python tests/windows.py` on Windows or `WINE=wine xvfb-run -a python3 tests/windows.py` with 64-bit Wine. Use a fresh build directory for test outputs.

## Licensing

Independent code is [MIT](LICENSE). The engine and changes to it in the [desktop](patches/desktop.patch), [Windows](patches/windows.patch) [SVG](patches/win-svg.patch) and [viewport](patches/win-viewport.patch) patches are under [Tilefinch Community License 1.0, Part A](TILEFINCH-LICENSE). The root CMake integration hunk retains upstream Part B. The engine includes commercial-use conditions. Review sections 3–6 before use or redistribution. Each output includes the full terms, modification statement and dependency notices via `--licenses`. Application rights remain separate.

## Verification and limits

The release workload uses [DAC's Ural-1 HTML v1.0.0](https://github.com/ddanila/dac/releases/tag/ural-1-v1.0.0). With the fixtures from CI in `build/`, run `python3 tests/verify.py` for the division, catalog, console, film and tape checks. The script adds automation to test copies only. Expected results come from the exhibit's stored native C recordings. Run `python3 tests/endurance.py` to repeat the catalog three times in one process. The Xvfb check drives the unchanged page, saves zone 0011, compares bytes and reopens the tape. It also checks the upload boundary with a separate document and traces startup. The trace covers the exercised path only.

On a local Xvfb run the first frame took 583 ms, paused RSS was about 87.5 MiB and the process used 36 CPU ticks in five seconds at 100 Hz (7.2% of one core). The page repaints about once per second while paused. This exceeds the 1% idle target. Timing varies by machine. The fixed viewport scales to the window and can stretch on different aspect ratios. The WASM bridge supports up to 512 memory pages. It skips exposing Emscripten's indirect function table to JavaScript, so applications that access that export need more engine work.

### Experimental Windows x86 (XP target)

Use the legacy kit on a modern computer with Python 3.10+.

```sh
python html2native build examples/hello.html --target windows-x86-legacy -o counter.exe
python html2native verify counter.exe --html examples/hello.html
```

Only the generated app targets Windows XP SP3 x86, a Pentium III and 512 MB RAM. Genuine XP and physical Pentium III hardware remain unverified. Keep vintage systems offline. The kit is unsigned. Verify the SHA-256 before use. The normal Windows target remains x64.

For a Linux cross-build follow the Linux build instructions first, then install i686 MinGW-w64 POSIX GCC/G++, binutils, Perl and make. Use a fresh build tree after changing patches or compiler versions.

```sh
tools/win-deps legacy
tools/win-build legacy
python3 tests/format.py
python3 tests/isa.py
python3 tools/win-package.py --legacy
```

Extract the ZIP into a new directory. From it, use the fixtures and test commands in the [staged kit workflow](https://github.com/ddanila/html2native/blob/main/.github/workflows/check-kit.yml) with `H2N_TARGET=windows-x86-legacy`. For Wine, create a dedicated 32-bit prefix, run `winecfg -v winxp` there and set `WINE=wine`. Use a separate fresh extraction on each test host. The [offline QEMU harness](https://github.com/ddanila/html2native/blob/main/docs/legacy-vm.md) supports optional user-supplied media.

The converter checks PE32 headers, subsystem 5.01 and imported symbols against a reviewed subset of the [XP export lists](https://xpdll.nirsoft.net/). Review new imports individually before extending `xp-imports.txt`. The disassembly check screens for newer instructions. Neither check proves OS or hardware compatibility. The legacy engine and WAMR patches adapt threading, assembly, randomness and offline address handling. The WAMR changes retain its Apache 2.0 license with LLVM exception.
