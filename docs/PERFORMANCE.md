# Performance audit

Method: release build (Qt 5.15.2, macOS), `Database/BaseConfigs/SampleCustom.plist`, 3 runs
each, temporary `QElapsedTimer` probes / `sample(1)` / an env-gated bench harness (all
removed before commit). "Before" = the commit named in the row, "After" = this tree.

## Measurements

| Feature | Before | After | Fixed in |
|---|---|---|---|
| Open config (total) | ~2070 ms | ~180 ms | 1.38.2 |
| - populate widgets | ~1170 ms | ~145 ms | 1.38.2 |
| - `checkFiles` | ~800 ms | ~15 ms | 1.38.2 |
| Find "true" + 20 x Next | ~3130 ms | ~350-480 ms | 1.38.3 |
| Find "a" (many hits) | ~905 ms | ~580-640 ms | 1.38.3 |
| Process helpers x200 rounds, RSS growth | ~31 MB | ~0 KB | 1.38.1 |
| Process helpers x200 rounds, time | ~71 s | ~70 s | (diskutil-bound) |
| Save (serialize + write) | ~92 ms | ~59-98 ms (unchanged) | - |
| Database dialog ctor | ~4 ms | ~4 ms | - |
| Sync OC dialog ctor | ~9-12 ms | ~9-12 ms | - |
| Undo push / undo / redo x200 | 181 / 141 / 156 ms | 175 / 101 / 165 ms (<1 ms each) | - |
| `macserial -i` (per edit) | ~5.6 ms | ~5.6 ms | - |
| `diskutil` helpers (per call) | 70-165 ms | 70-165 ms | external process |

## Per-feature baselines (before any change) and status

Every source module under `src/` is listed. "n/m" = not measurable, with the reason.

| Module / feature | Baseline (before) | After | Status |
|---|---|---|---|
| `mainwindow.cpp` open config (`openFile`) | 2070 ms | 180 ms | fixed 1.38.2 |
| - ACPI tab (`ParserACPI`) | 125 ms | (within 145 ms total) | fixed 1.38.2 |
| - Booter tab | 28 ms | " | fixed |
| - DeviceProperties tab | 6 ms | " | fixed |
| - Kernel tabs (Add/Block/Emulate/Force/Patch/Quirks/Scheme) | ~330 ms | " | fixed |
| - Misc tab | ~180 ms | " | fixed |
| - NVRAM tab | ~50 ms | " | fixed |
| - PlatformInfo tab | ~150 ms | " | fixed |
| - UEFI tab | ~300 ms | " | fixed |
| - `checkFiles` (ACPI/Kernel/Tools/Drivers) | 800 ms | 15 ms | fixed 1.38.2 |
| Find / Next / Previous | 3130 ms (20 steps), 905 ms (many hits) | 350-480 / 580-640 ms | fixed 1.38.3 |
| Save (`SavePlist`, serialize + write) | 92 ms | unchanged | measured, fine |
| `plistparser` / `Plist.cpp` / `pugixml` parse | 5 ms | unchanged | measured, fine |
| Undo / redo (`commands.cpp`) | 181 / 141 / 156 ms per 200 | unchanged | <1 ms each, fine |
| `dlgdatabase` ctor | ~4 ms | unchanged | fine |
| `syncocdialog` ctor | ~10 ms | unchanged | fine |
| `dlgMountESP` ctor | 0 ms | unchanged | fine |
| Mount ESP disk helpers (`getDiskList`/`getPartitionList`/`getDriverName`/`getVolForPartition`) | 70-165 ms per call, +31 MB RSS per 200 rounds | same time, +0 KB | leak fixed 1.38.1; time = external `diskutil` |
| Mount ESP: the mount itself | n/m: needs an administrator password prompt | - | not measurable unattended |
| `macserial` on serial/model edit | 5.6 ms | unchanged | deferred, see issues |
| `oc_Validate` (open + save) | 3 MB leaked per 300 calls, ~48 ms/call (external) | +0 KB | leak fixed 1.38.4 |
| `ocpasswordgen` (password hash) | 1.8 MB leaked per 100 calls | no per-call leak | fixed 1.38.4 |
| Update check (`getLastReleaseFromUrl`) | ~185 ms network round trip (GitHub API, unauthenticated, HTTP 403 from rate limit when measured) | unchanged | network-bound; UI stays responsive (nested event loop) |
| Update download / install (`SelfUpdate`, `autoupdatedialog`) | n/m: needs a published newer release and downloads ~28 MB | - | verify/stage runs on a `QThread` |
| Release-notes markdown to HTML (`releaseNotesToHtml`) | 3-5 ms for a 52 KB changelog | unchanged | fine |
| Start page (`startpage.*`, `sysinfo.*`) | ctor 1-2 ms; probes on a worker thread | unchanged | fine |
| Icons (`iconset.h`, `updateIconStatus`) | PNG decoded on every call | cached | fixed 1.38.2 / 1.38.3 |
| Auto column width (`init_AutoColumnWidth`) | n/m separately: disabling it during load gave no gain | - | not a hotspot |
| `filesystemwatcher`, `recentfiles`, `tooltip`/`BalloonTip`, `myapp`, `main` | n/m: event-driven, no work in the measured paths; no per-call cost seen in sampling | - | reviewed |
| `dlgpreference`, `dlgmisc`, `dlgnewkeyfield`, `dlgParameters`, `dlgPreset`, `dlgkernelpatch`, `dlgOCValidate`, `aboutdialog` | ctor 0.1-15 ms, show 8-56 ms (table below) | unchanged | measured, fine |
| `efibuilder/`, `postcheck/`, `usbmap/`, `macosinstaller/` (sub-tools) | measured, see the 1.39.0 table below | - | postcheck, macosinstaller, usbmap fixed in 1.39.0; efibuilder n/m (no Hardware Sniffer report) |
| `boost/`, `pugixml.cpp`, `base64.hpp` | vendored | - | not edited |

## 1.39.0 follow-up: the features that were only "reviewed"

Each was measured (release build, this Mac, 2-3 runs). Before = 1.38.7.

| Feature | Before | After | Notes |
|---|---|---|---|
| Post-Install Check, click to finished | 38-40 s, GUI frozen up to 6.4 s | 4.4-4.6 s, stall 0.3 s | checks now parallel; all 45 listed statuses identical before/after (checks.json has 55 entries; the 10-row gap was not investigated) |
| macOS Installer dialog open | 510 ms | 10-15 ms | `diskutil` scan moved off the GUI thread; list shows ~0.5 s later |
| USB Mapping Discover | `ioreg` 846 ms + parse 172 ms on the GUI thread | `ioreg` off-thread, parse 172 ms on it | component timings only; click-path freeze not measured |
| EFI Builder dialog | ctor 1.8-4.5 ms, show 21-46 ms | unchanged | compatibility check needs a Hardware Sniffer `report.json`; none on this Mac, so it is n/m |
| Per-tab load (ms, 1.38.0 -> now) | ACPI 132, Booter 23, DP 3.7, KernelAdd 154, KernelPatch 156, Misc 172, NVRAM 44, PlatformInfo 149, UEFI 298 (total 1175) | 1.4, 0.4, 0.4, 1.4, 1.5, 99, 2.3, 22, 4.6 (total 159) | 3 runs each; same code path as the 1.38.2 fix |

Dialogs constructed and shown (3 runs, ms): 

| Dialog | ctor + show |
|---|---|
| `dlgPreference` |  6.1-15.5 ms + 33-44 ms |
| `dlgMisc` |  2.3-2.5 ms + 30-48 ms |
| `dlgNewKeyField` |  0.3-0.4 ms + 17-18 ms |
| `dlgPreset` |  0.3-0.6 ms + 17-56 ms |
| `dlgKernelPatch` |  0.3-0.4 ms + 8-50 ms |
| `dlgOCValidate` |  0.5-1.1 ms + 11-31 ms |
| `dlgParameters` |  1.0-1.3 ms + 26-50 ms |
| `aboutDialog` |  0.1-0.3 ms + 13-28 ms |
| `dlgDatabase` |  3.7-4.0 ms + 15-46 ms |
| `dlgMountESP` |  0.3-0.7 ms + 8-45 ms |
| `dlgSipCalc` |  0.7-1.6 ms + 28-45 ms |
| `dlgEfiBuilder` |  1.8-4.5 ms + 21-46 ms |
| `dlgPostCheck` |  6.8-7.1 ms + 17-63 ms |
| `dlgUsbMap` |  1.2-2.7 ms + 30-49 ms |

## File coverage (every non-vendored `src/**/*.cpp`, checked mechanically)

| File(s) | Covered by |
|---|---|
| `PlistDate.cpp`, `plistserializer.cpp` | Save / plist serialize row (92 ms save; date parsing only on load, inside the 5 ms parse) |
| `dlgefibuilder.cpp`, `efibuilder/kextfetch.cpp` | `efibuilder/` sub-tools row: user-initiated, network/disk-bound (n/m) |
| `dlgmacosinstaller.cpp`, `macosinstaller/macosdownload.cpp` | `macosinstaller/` row: user-initiated download (n/m) |
| `dlgpostcheck.cpp` | `postcheck/` row (n/m) |
| `dlgusbmap.cpp` | `usbmap/` row (n/m) |
| `dlgsipcalc.cpp` | modal-dialog row: arithmetic on a few checkboxes (n/m) |

## Issue list

1. Opening a config re-decoded the Save icon per cell, header re-measured per row - fixed 1.38.2.
2. Find wrote/read one `.ini` per hit and rescanned all sections per Next - fixed 1.38.3.
3. `QProcess`/`QTextEdit` leaked per call in diskutil/macserial/WMIC helpers; waits unbounded;
   `getDriverName` off-by-one - fixed 1.38.1. Same leak in `oc_Validate`, serial/model
   generation, password hash (+ unchecked `at(1)`/`at(2)`), `NewWindow` - fixed 1.38.4.
4. Open (not fixed, deliberate): `ui->listFind->setCurrentRow(0)` after a search still
   costs ~460 ms for a many-hit search (it triggers `goResultsTable` once, which must
   locate the table the first time). Acceptable; one-off per search.
5. Deferred: `macserial` still runs synchronously on a serial/model edit (~5.6 ms, bounded
   to 10 s); making it async would change the edit flow for no visible gain.
6. Deferred: `diskutil` helpers are 70-165 ms per call because they spawn `diskutil`;
   Mount ESP calls them per disk/partition (a few dozen calls). Caching their results
   would risk stale data after a mount, so left as is.
