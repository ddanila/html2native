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
