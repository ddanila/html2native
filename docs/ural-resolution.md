# Ural-1 Windows x64 at native resolution

At Full HD on Windows Server 2025, the sharper console cost about 16 ms per Step tact click and 10.8 MiB of peak memory. Median latency rose from 95.3 to 111.25 ms and the 95th percentile from 99.6 to 131.1 ms. During continuous execution the status display updated 11 times per second, down from 13.49. This measures visible updates, not emulator speed. The repeated-click release limits were 150 ms median and 200 ms p95. The slowest first click after idle took 114.5 ms at Full HD, within the 250 ms limit.

In both tables, **base** is Windows v1.0.1 and **native** is the v1.0.2 renderer. Differences between hosted runners can be substantial. Compare each build with its paired baseline.

The three full-size crops below show v1.0.1, the native-resolution build, and Chromium, in that order. Each uses the 1959 console in the [same offline HTML](https://github.com/ddanila/dac/releases/tag/ural-1-v1.0.0) at 1920 × 1080 with a 1280 × 720 CSS layout. Open the image at 100% to compare lettering.

![Nameplate and keyboard in v1.0.1, native resolution and Chromium](ural-keyboard.png)

The launcher keeps the 1280 CSS pixel layout, paints directly to the physical client size through Full HD and uses a proportional frame capped at 1920 × 1080 above that. At 2560 × 1440 it scales that frame once. The Windows host uses the changed rectangle for updates at 1:1 scale. The upper panel’s raster tracks frame width up to its authored 1480 units. GDI converts only the necessary scanlines, aligned to preserve the sampling grid. There are still font, style and spacing differences from Chromium.

## Measurement method

The [native Windows workflow](https://github.com/ddanila/html2native/actions/runs/52833265713) compares the staged kit to the published Windows v1.0.1 on the same runner per width. Wine used the same local host with separate virtual displays. Some Wine sessions ran concurrently, so small timing differences may reflect host load. Each row covers three fresh launches. The test waits 5.5 seconds, times one Step tact click and then times 30 more. It polls the visible counter after posting each click, so timing includes the Windows message pump, paint, capture and polling delay. The 90 repeated samples exclude the three first clicks.

Client widths correspond to 960 × 540, 1280 × 720, 1366 × 768, 1600 × 900, 1920 × 1080 and 2560 × 1440. Measurements use the actual client area. A CI desktop may clip a large window. The probe positions the status area on screen and verifies the requested extent. The 2560 row measures the fallback.

- All times are milliseconds. Cold and startup are maxima. Startup measures the launcher’s first frame at its default size before resizing. Resize measures the native launcher's median WM_SIZE to first replacement paint, including six alternating resizes per run.
- CPU is the median percentage of one logical core from process times. Wine underreports CPU here, so use native Windows for CPU comparisons. Updates/s counts visible status changes during four seconds of continuous execution, not emulated tacts.
- Peak is the largest reported peak working set in MiB, including the resize cycle. The base build has no resize timer.

## Windows Server 2025

Each width uses a different hosted runner. Compare the old and new builds within a pair. The runner desktop was 1024 × 768. For larger windows only part of the window was visible, including the status counter. The separate Wine runs displayed the full window.


| Width | Build | Clicks | Median | p95 | Cold | Startup | Idle % | Active % | Updates/s | Peak MiB | Resize |
| ---: | :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 960 | base | 90 | 79.05 | 106.8 | 85.5 | 266.0 | 5.11 | 61.13 | 13.96 | 98.57 | — |
| 960 | native | 90 | 77.35 | 80.3 | 74.1 | 266.0 | 4.54 | 49.49 | 15.46 | 97.62 | 31 |
| 1280 | base | 90 | 111.3 | 174.2 | 111.4 | 406.0 | 7.65 | 69.92 | 11.44 | 99.02 | — |
| 1280 | native | 90 | 111.75 | 127.3 | 123.0 | 406.0 | 7.67 | 64.57 | 11.21 | 101.52 | 62 |
| 1366 | base | 90 | 79.0 | 95.3 | 76.7 | 266.0 | 6.25 | 63.87 | 13.49 | 99.62 | — |
| 1366 | native | 90 | 79.0 | 109.5 | 83.3 | 281.0 | 4.54 | 55.76 | 13.94 | 102.19 | 47 |
| 1600 | base | 90 | 78.55 | 85.8 | 77.7 | 266.0 | 5.11 | 63.8 | 14.69 | 100.19 | — |
| 1600 | native | 90 | 79.0 | 95.8 | 86.9 | 266.0 | 5.11 | 58.19 | 14.97 | 106.66 | 47 |
| 1920 | base | 90 | 95.3 | 99.6 | 144.5 | 328.0 | 6.53 | 69.49 | 13.49 | 100.64 | — |
| 1920 | native | 90 | 111.25 | 131.1 | 114.5 | 375.0 | 7.95 | 67.15 | 11.0 | 111.4 | 62 |
| 2560 | base | 90 | 94.8 | 100.3 | 89.2 | 328.0 | 6.53 | 67.53 | 13.25 | 101.78 | — |
| 2560 | native | 90 | 111.5 | 114.9 | 118.7 | 328.0 | 8.51 | 66.73 | 11.0 | 111.47 | 62 |

## Wine on a 2800 × 1650 X11 virtual display

| Width | Build | Clicks | Median | p95 | Cold | Startup | Idle % | Active % | Updates/s | Peak MiB | Resize |
| ---: | :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 960 | base | 90 | 107.9 | 150.4 | 108.4 | 361.0 | 0.0 | 1.75 | 12.22 | 127.25 | — |
| 960 | native | 90 | 92.05 | 123.8 | 97.2 | 339.0 | 0.0 | 2.0 | 12.73 | 127.56 | 57 |
| 1280 | base | 90 | 102.6 | 113.5 | 102.5 | 333.0 | 0.0 | 2.0 | 12.48 | 128.77 | — |
| 1280 | native | 90 | 102.6 | 109.3 | 107.9 | 347.0 | 0.0 | 1.75 | 12.25 | 131.13 | 71 |
| 1366 | base | 90 | 113.35 | 124.8 | 118.7 | 372.0 | 0.0 | 2.0 | 12.23 | 130.33 | — |
| 1366 | native | 90 | 107.9 | 134.6 | 108.0 | 350.0 | 0.0 | 2.0 | 11.99 | 133.59 | 71 |
| 1600 | base | 90 | 119.25 | 129.3 | 126.3 | 330.0 | 0.0 | 2.0 | 12.24 | 135.32 | — |
| 1600 | native | 90 | 113.3 | 139.8 | 113.5 | 354.0 | 0.0 | 2.0 | 11.49 | 139.57 | 88 |
| 1920 | base | 90 | 129.9 | 150.9 | 137.5 | 334.0 | 0.0 | 2.0 | 11.22 | 140.02 | — |
| 1920 | native | 90 | 134.2 | 142.5 | 140.9 | 344.0 | 0.0 | 2.0 | 10.22 | 147.43 | 110 |
| 2560 | base | 90 | 151.1 | 221.4 | 151.2 | 338.0 | 0.0 | 2.25 | 9.99 | 157.16 | — |
| 2560 | native | 90 | 145.1 | 160.9 | 145.7 | 345.0 | 0.0 | 2.0 | 9.99 | 165.52 | 180 |

## Why the first prototype was revised

The [initial run](https://github.com/ddanila/html2native/actions/runs/52829773498) completed its measurements but hit a reporting error due to buffered output. After correcting that script, the [repeat measurement](https://github.com/ddanila/html2native/actions/runs/52831197692) showed Full HD p95 of 221.6 ms and a 251 ms cold click at 2560 × 1440. Those exceeded the 200 ms Full HD p95 and 250 ms cold-click limits. The revised renderer limits scanline conversion and avoids rasterizing the upper SVG beyond its authored width. These changes left the lower panel crop pixel-identical to the first prototype.

## Visual and functional checks

The 1959 nameplate and key legends gain definition in the native Full HD capture. The lamp labels also sharpen. The heading and instructions for Division · 13/16 fit the wide and tall views. The small physical window still limits the number of pixels available per character.

At a fixed 1920 × 1080 client size, the 730 × 286 pixel keyboard and nameplate crop was byte-identical across 96, 120 and 144 DPI in isolated Wine desktops. These checks cover separate DPI settings. They do not simulate moving a live window between two physical monitors. Chromium references use the same CSS layout and an adjusted device scale factor. The captures use the same HTML, with the emulator paused at different tacts in Chromium and the launchers.

The Wine stress run alternated a 1001 × 620 odd-width window and 1920 × 1080 fifty times. The working set was 147,264 KiB at resize 10 and 147,204 KiB at resize 50. Keyboard zoom survived a resize. Resetting zoom restored the original layout and a Step tact click reached the correct control.

## Repeating the comparison

Use the Windows x64 kit's test probe in a clean working directory. Copy `tests/resolution.exe` to `build/resolution.exe` and the old and new Ural-1 launchers to `build/compare/base.exe` and `build/compare/native.exe`. Run `python tests/resolution.py 960 1280 1366 1600 1920 2560` on an interactive desktop. Pass no widths to summarize the existing logs. Use the same physical display settings for both builds. A Wine host needs a virtual screen large enough for the entire window and the `WINE` environment variable set to a Wine executable or wrapper.
