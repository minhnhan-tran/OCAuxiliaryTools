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
| `dlgpreference`, `dlgmisc`, `dlgnewkeyfield`, `dlgParameters`, `dlgPreset`, `dlgkernelpatch`, `dlgOCValidate`, `aboutdialog` | n/m: modal dialogs built on demand; none appeared in profiles | - | reviewed |
| `efibuilder/`, `postcheck/`, `usbmap/`, `macosinstaller/` (sub-tools) | n/m: user-initiated one-shot jobs bound by disk/network, not UI-thread loops | - | reviewed |
| `boost/`, `pugixml.cpp`, `base64.hpp` | vendored | - | not edited |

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
