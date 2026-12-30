# Vintage PC checks

Use a Linux host with Python 3.10+, QEMU system x86, qemu-img and genisoimage. Run from the repository root. Supply your own licensed, trusted XP SP3 x86 installation ISO or an existing guest disk. Never commit Windows files, keys, disks or guest logs. Keep XP offline.

The guest uses a Pentium III CPU under TCG, 512 MB RAM, standard VGA, IDE and no network adapter. Each run creates a private directory under ignored `build/`. A separate read-only CD contains the app, desktop test and deck. The tests use no guest additions or shared folders.

## XP

Skip installation if you already have a compatible disk. Setup creates a new 6 GB qcow2 disk. Complete setup interactively, set the desktop to 1024 × 768 and shut down. For unattended tests use a guest that boots directly to an English desktop with a US keyboard.

```sh
python3 tools/legacy-vm.py --install /path/to/xp-sp3.iso --new-disk build/xp.qcow2
python3 tools/legacy-vm.py --disk build/xp.qcow2 --app /path/to/ural-1-windows-x86-legacy.exe --deck build/roundtrip.upt --headless
```

The test boots an overlay. Original disks stay unchanged. Supply `--desktop /path/to/kit/tests/desktop.exe` if you have no local cross-build. Adjust `--boot-delay` in seconds and `--drive d` for the guest CD letter. QEMU captures periodic PPM screenshots. The batch test drives a real window and checks saved tape bytes. Read `result.log` for the guest COM1 result. A timeout is inconclusive on slow emulators.

For final acceptance omit `--headless`, run `D:\\ural.exe`, press Initial start, and check Halt at 1,400 tacts and printer result 320000000000. Repeat after resetting. Run `D:\\test.cmd` to check tape transfers, or load roundtrip.upt manually, save zone 0011 to a new Cyrillic filename and reopen it write protected. Check resizing, scroll and memory. Record guest Windows version, executable SHA-256, results and any errors. Close the VM before discarding the run directory.

## Supplementary ReactOS check

Use the [official ReactOS 0.4.16 live ISO](https://reactos.org/download/). Replace `--disk build/xp.qcow2` with `--live /path/to/ReactOS-0.4.16-i386.iso`. Headless mode tries the English live desktop at its default 800 × 600, launches the application and clicks Initial start. Inspect the screenshots manually. No automatic XP pass is possible from this test.

## Prerelease

After checking the legacy ZIP with Wine32 in XP mode and running the format and ISA tests, stage the ZIP and its checksum as a draft prerelease with a version such as `v0.3.0-rc.1` targeting the build commit. Run **Verify staged Windows kit**, select `windows-x86-legacy`, enter the version without v and the Wine-tested ZIP digest, and enable `publish_legacy` to publish after the Windows and instruction checks. Leave it off for verification only.
