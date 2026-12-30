# html2native

Build a single static x86-64 Linux executable from a trusted, self-contained UTF-8 HTML document. The executable carries the original bytes, a modified [Tilefinch](https://github.com/stjanovitz/tilefinch/tree/d8ec5f146ce80e2a49d516ddabd8103afe862de4) engine with QuickJS and WebAssembly, musl, XCB, a DejaVu font and license notices. It needs Linux procfs and a local 24-bit X11 or XWayland display. No browser, web server, installer or Internet connection is required.

## Try it

Extract the [Linux kit](https://github.com/ddanila/html2native/releases) and run these commands inside its directory. Packaging needs Python 3.10 or later. Running the output does not need Python.

```sh
./html2native build examples/hello.html --title Counter -o counter
./html2native inspect counter
./html2native verify counter --html examples/hello.html
./counter --licenses
./counter
```

Use a new output path and pass `--notices credits.txt` to include your application's license and credits. The packer appends the title, optional notices, unchanged HTML, an H2NAPP01 footer with four little-endian lengths, and a SHA-256 digest. Verification checks the checksum and ELF headers without running the app. A checksum detects corruption. Authenticate the source and verify published hashes separately.

## Scope

This is an experimental desktop host for offline pages up to 4,000,000 bytes. It does not collect dependencies, transpile JavaScript or provide a sandbox. Only package code and open files you trust. HTTP is compiled out, external links are declined, and the synthetic page origin is local to the view. There is no persistent profile. The font uses an anonymous memory file. File operations require an explicit path.

Resize to scale the 1280 × 900 view. Use the wheel to scroll, Tab and Enter to activate controls, Ctrl and + or − to zoom, Ctrl and 0 to reset zoom, and the window close button to exit. For file controls, focus Choose File and press Enter. Type an ASCII path relative to the working directory or an absolute path. Enter confirms, Escape cancels and Ctrl+U clears the entry. Files are limited to 4,000,000 bytes. Saves require an unused name. Complex keyboard layouts, file browsing, arbitrary sites and full browser compatibility are outside this first version.

## Build from source

On x86-64 Linux install GCC, binutils, Git, curl, CMake, Ninja, Python, GNU tar, gzip, xz and patch. Run from the repository root.

```sh
tools/prepare
JOBS=4 tools/build
tests/smoke
tools/package
```

Preparation fetches a pinned Tilefinch checkout and checks Alpine sysroot packages and license archives against SHA-256 locks. CMake fetches the engine's pinned dependencies. Use a fresh build directory when changing the engine pin. The [Linux workflow](.github/workflows/linux.yml) also runs the Ural-1 workload and Xvfb desktop checks. Manual dispatch from main publishes the kit.

## Licensing

Independent code is [MIT](LICENSE). The engine and changes to it in [the patch](patches/desktop.patch) are under [Tilefinch Community License 1.0, Part A](TILEFINCH-LICENSE). The root CMake integration hunk retains upstream Part B. The engine includes commercial-use conditions. Review sections 3–6 before use or redistribution. Each output includes the full terms, modification statement and dependency notices via `--licenses`. Application rights remain separate.

## Verification and limits

The release workload uses [DAC's Ural-1 HTML v1.0.0](https://github.com/ddanila/dac/releases/tag/ural-1-v1.0.0). With the fixtures from CI in `build/`, run `python3 tests/verify.py` for the division, catalog, console, film and tape checks. The script adds automation to test copies only. Expected results come from the exhibit's stored native C recordings. Run `python3 tests/endurance.py` to repeat the catalog three times in one process. The Xvfb check drives the unchanged page, saves zone 0011, compares bytes and reopens the tape. It also checks the upload boundary with a separate document and traces startup. The trace covers the exercised path only.

On a local Xvfb run the first frame took 583 ms, paused RSS was about 87.5 MiB and the process used 36 CPU ticks in five seconds at 100 Hz (7.2% of one core). The page repaints about once per second while paused. This exceeds the 1% idle target. Timing varies by machine. The fixed viewport scales to the window and can stretch on different aspect ratios. The WASM bridge supports up to 512 memory pages. It skips exposing Emscripten's indirect function table to JavaScript, so applications that access that export need more engine work.

## Windows port

After configuring the Linux build, run `python3 tools/windows-probe.py` with MinGW-w64's POSIX x86-64 compiler on PATH. This tests individual engine sources before attempting a headless link. GCC 13 compiled budget.c but rejected the image-target layout assertion in resources.h (Windows has 32-bit long and 64-bit pointers) and the Linux cookie stream in host_storage.c. The next steps are to audit the layout on LLP64 and implement native storage streams. Then build QuickJS and WAMR for Windows and rerun the headless checks before replacing procfs, memfd and XCB with executable resources and a Win32 framebuffer. No Windows binary is included.
