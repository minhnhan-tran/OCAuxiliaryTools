# Changelog

The version follows Semantic Versioning (`MAJOR.MINOR.PATCH`). The single source
of truth is `CurVersion` in `src/aboutdialog.cpp`; the top entry below must match
it (`python3 scripts/check_version.py`).

## [1.39.3] — 2026-12-05

### Changed
- Release workflows (`.github/workflows/macos.yml`, `macos1012.yml`, `windows.yml`, `windows-mingw.yml`, `ubuntu.yml`): set `orgName` to `HackinMac-Tool` so release assets are named `HackinMac-Tool_Mac.dmg`, `HackinMac-Tool_Mac10.12.and.below.dmg`, `HackinMac-Tool-Win64.zip`, and `HackinMac-Tool-Linux-x86_64.AppImage`.
- In-app updater (`MainWindow::getUrl`): match both `HackinMac-Tool_Mac.dmg` and the legacy `OCAT_Mac.dmg` asset name so updates keep working across the rename.

## [1.39.2] — 2026-12-05

### Fixed
- Post-Install Check: closing the window while the checks were still running left the busy (wait) cursor stuck for the whole app. `runAll()` sets it and only `pollBatch()`/`finishRun()` restored it, and the dialog's timer is gone once the dialog is destroyed. The destructor now restores it when a run is in progress. (Introduced by the 1.39.0 parallel run; the old synchronous run could not be closed mid-way.)

## [1.39.1] — 2026-12-05

### Changed
- Docs only: replaced the component timings for USB Discover with the measured click-to-stall numbers and corrected the Post-Install Check row count (55, not 45; the earlier 45 came from a miscounting probe, a re-measurement with a different probe shows 55 rows on both builds, all identical).

## [1.39.0] — 2026-12-05

### Changed (performance; release build, this Mac, 2-3 runs each, before = 1.38.7)
- **Post-Install Check**: all 55 read-only checks now run in parallel on a thread pool instead of one after another on the GUI thread. **Click to finished: 40.4 s → 4.6 s; window frozen for up to 6.4 s → 0.3 s.** The dialog lists 55 rows on both builds and every row's title and status is identical before and after (compared one by one).
- **macOS Installer dialog**: the `diskutil` scan no longer runs in the constructor. **Open time ~510 ms → ~10-15 ms**; the drive list appears ~0.5 s later with "Looking for external drives..." shown meanwhile. The drive list is still re-read synchronously right before erasing, as before.
- **USB Mapping > Discover**: `ioreg` (3.5 MB dump) now runs off the GUI thread. **Measured by clicking the button and sampling a 10 ms timer, 3 runs: click blocked 975-1036 ms → 0 ms; longest GUI stall 1026-1078 ms → 245-286 ms** (the remainder is parsing the dump).
- Added `src/bgjob.h`, a small Qt 5.9-compatible helper (no Qt Concurrent, no `invokeMethod(functor)`).

### Measured, no change needed
- Open-config time per tab (1.38.0 → now, ms): ACPI 132 → 1.4, Booter 23 → 0.4, DeviceProperties 3.7 → 0.4, Kernel Add 154 → 1.4, Kernel Patch 156 → 1.5, Misc 172 → 99, NVRAM 44 → 2.3, PlatformInfo 149 → 22, UEFI 298 → 4.6; widgets total 1175 → 159.
- 15 dialogs constructed and shown: every constructor is under 16 ms except the macOS installer (fixed above); show time 8-63 ms.

## [1.38.7] — 2026-12-05

### Changed
- **Rename remaining `OCAuxiliaryTools` references to `HackinMac Tool`**: updated `strAppName` (with automatic migration from `~/.config/OCAuxiliaryTools/` to `~/.config/HackinMac Tool/`), the Preferences `KextUrl.txt` path label, the legacy macOS auto-update bundle paths in `AutoUpdateDialog`, the Help doc action name, `.gitignore`, `READMe.md`, and `Database/` instructions, while keeping GitHub repo URLs (`ic005k/OCAuxiliaryTools`, `minhnhan-tran/OCAuxiliaryTools`) and `CFBundleIdentifier` (`z.OC-Auxiliary-Tools`) intact for link and self-update compatibility.

## [1.38.6] — 2026-12-05

### Fixed
- Password hash: the bounds-check early returns added in 1.38.4 skipped the code that re-enables **Get PassHash** and resets the progress bar, so a failed or empty `ocpasswordgen` run left the button disabled and the bar spinning. Both are now restored on every path.

## [1.38.5] — 2026-12-05

### Changed
- `docs/PERFORMANCE.md`: added a per-file coverage table so every non-vendored `src/**/*.cpp` is named in the audit (verified by a script comparing the source tree against the doc).

## [1.38.4] — 2026-12-05

### Fixed
- **More `QProcess` / `QTextEdit` leaks** (release build, 300 calls each, resident-memory growth before → after):
  - `oc_Validate` (runs on every open and save): allocated a `QProcess` per call, never freed, with an unbounded wait. **+2.5-3 MB → ~0 KB**; now a stack object with a 15 s timeout.
  - Serial/model generation (`on_btnSystemProductName_clicked` / `readResult`): leaked the `QProcess` and a `QTextEdit` per call. **+3.7-4.2 MB → +1.1-3.7 MB** (remaining growth is allocator/arena noise; no per-call leak left).
  - Password hash (`readResultPassHash`, 100 calls): leaked the process, and indexed `at(1)`/`at(2)` without a bounds check (crash if `ocpasswordgen` fails). **+1.8 MB → +1.1-1.2 MB**; bounds checked.
  - `NewWindow` leaked a `QProcess` per launch; now `QProcess::startDetached`.
  - Results are routed through `sender()`, so a superseded run can no longer touch a newer one.
- No speed change (time is dominated by the external `ocvalidate` / `macserial` / `ocpasswordgen` processes: ~48 ms per `ocvalidate`).

## [1.38.3] — 2026-12-05

### Fixed
- **Find is ~7-9x faster at navigating** (`SampleCustom.plist`, release build, 3 runs: Find "true" + 20 × Next **3130 ms → ~350-480 ms**; a many-hit search "a" **905 ms → ~580-640 ms**). Search hits were written to one `QSettings` `.ini` file per hit (deleted and recreated on every search) and each Next/Previous re-read one and re-scanned every main/sub section to find the table. Hits now live in memory (`findHits_`) and the table's location is cached (`tableLocCache_`). Hit counts and the selected cell after each Next/Previous are identical to 1.38.2 (checked with a probe on both builds, including hits that also select a left-hand DP/NVRAM table).
- `IconSet::icon()` now caches classic (`QIcon(path)`) icons by resource path; the Find result list and row-change handlers asked for the same icons repeatedly and re-decoded the PNG each time.
- Measured effect of the 1.38.1 leak fixes (200 rounds of `getDriverName` + `getVolForPartition` + `getPartitionList` + `macserial`): resident memory growth **~31 MB → ~0 KB**; wall time ~71 s → ~70 s (dominated by `diskutil`, ~0.1 s per call, which is outside the app).

## [1.38.2] — 2026-12-05

### Fixed
- **Opening a config is ~10x faster** (`SampleCustom.plist`, release build, 3-run average of wall time inside `openFile`: **2070 ms → ~180 ms**; widget population 1170 ms → ~145 ms, `checkFiles` 800 ms → ~15 ms).
  - `updateIconStatus()` runs on every `itemChanged`, i.e. once per table cell while a file loads, and rebuilt the Save `QIcon` (a PNG decode from disk) each time. It now only swaps the icon when its name changes.
  - `checkFiles()` suspends the `ResizeToContents` vertical header while it re-colours/re-labels rows (it re-measured the row on every `setItem`, ~10 ms/row) and restores it once.
- Not changed (recorded): `macserial` still runs synchronously on a serial/model edit (~one short process, now bounded to 10 s); startup (`LastFile` open) benefits from the same fixes.

## [1.38.1] — 2026-12-05

### Fixed
- **Leaks and hangs**: the `diskutil` helpers (`getVolForPartition`, `getPartitionList`, `getDriverName`, `getDiskList`) and the `macserial` / WMIC calls allocated a `QProcess` (and a hidden `QTextEdit`) per call and never freed them. Each Mount ESP / serial edit leaked a process object and a rich-text document. They now use stack objects, parse output with `split('\n')` instead of a `QTextEdit`, and wait with a 10-15 s timeout so a stuck child cannot freeze the UI.
- `getDriverName` read `strList.at(1)` after checking `count() > 0`; it now checks `count() > 1`.

## [1.38.0] — 2026-12-04

### Added
- **Home toolbar button**: added a checkable **Home** button immediately to the left of **Open Recent...** (`btn0`) to toggle the computer info (`HomePage`) view from anywhere in the editor, with classic light/dark (`icon/home.png`, `icon/home0.png`) and Material (`icon-material/home.svg`) icons and an accurate subtitle when a `config.plist` is already open.

## [1.37.4] — 2026-12-04

### Fixed
- **Mount ESP**: `Method::mount_esp_mac` no longer discards `osascript` / `diskutil` exit codes, error output, or script write errors; it now returns success/failure, stderr details, and whether the admin prompt was cancelled.
- **Mount ESP**: `dlgMountESP::mountESP` now checks whether mounting succeeded and whether the partition actually has a mount point (`mountPointOf`) instead of silently dismissing the dialog on failure. On failure it refreshes partition states, keeps the dialog open, and displays the `diskutil`/`osascript` error.
- **Mount ESP**: uses the actual mount point from `diskutil info` (handling duplicate `/Volumes/EFI 1` names and unnamed partitions), skips the redundant admin prompt when already mounted, warns instead of silently closing if `EFI/OC/config.plist` is missing when opening config, and guards against null selection and `disk10+` identifiers.

## [1.37.3] — 2026-12-04

### Fixed
- Update dialog: replaced the non-scrolling `QMessageBox::warning` with a bounded, resizable `QDialog` containing a scrollable `QTextBrowser` so long release notes never push the Download and Cancel buttons off the bottom of the screen. Formats release-note Markdown (headings, bullet lists, inline code, bold text, links, horizontal rules) as HTML and displays the app icon, version transition, and local publish timestamp.

## [1.37.2] — 2026-12-02

### Fixed
- Linux workflow: the AppImage rename added in 1.37.1 was indented one space too little, which ended the `run: |` block and made `ubuntu.yml` invalid, so no Linux job ran at all. Re-indented; the file now parses with the rename inside the step.

## [1.37.1] — 2026-12-02

### Fixed
- Linux workflow: after the rename to HackinMac Tool, linuxdeployqt named the AppImage after the desktop entry (`HackinMac_Tool-Linux-x86_64.AppImage`) while the artifact and release steps looked for `HackinMacTool-Linux-x86_64.AppImage`, so the Linux package was not uploaded ("No files were found"). The workflow now renames the file it produced to the expected name before those steps.

## [1.37.0] — 2026-12-02

### Changed
- Renamed the application to **HackinMac Tool** (`HackinMac Tool.app` / `HackinMac Tool.exe`, Linux `HackinMacTool` with desktop name `HackinMac Tool`, About dialog, start page, menu/help entries, and macOS `Info.plist` display/bundle name). Keeps the existing `~/.config/OCAuxiliaryTools/` settings path, `z.OC-Auxiliary-Tools` macOS bundle identifier, and release asset names (`OCAT_Mac.dmg`) so existing configs and in-app self-updates from 1.36.x continue to work.
- **File > New Window**: now launches `QCoreApplication::applicationFilePath()` instead of hardcoding `/OCAuxiliaryTools`.

## [1.36.8] — 2026-11-15

### Fixed
- Wrapped cells (1.36.7): a long value with no spaces, such as hex Data or a file path, was still cut off at the column edge, because Qt only breaks lines at spaces. Such text now also wraps, so the whole value is visible. Only the display changes: the cell text, the edit box, copy and save are untouched.

## [1.36.7] — 2026-11-15

### Changed
- Tables with auto column width: a long value (for example `boot-args`) now wraps onto extra lines inside its cell, and the row grows to fit, so the whole text is visible in the grid instead of being cut with "...". The 480 px column cap from 1.36.5 stays, so the Key and Data Type columns still never scroll out of view. Short rows keep their normal height. Turning "Auto Column Width" off goes back to single-line rows. The hover tooltip is now only used when wrapping is off.

## [1.36.6] — 2026-11-15

### Fixed
- Turning "Auto Column Width" off kept the 480 px column cap added in 1.36.5: the call that lifts the limit used a value one above Qt's maximum, which Qt ignores. It now passes -1, so columns can be resized freely again.

## [1.36.5] — 2026-11-15

### Fixed
- Tables with auto column width: one very long value (for example a long `boot-args` under NVRAM > Add) made its column wider than the window, so the table scrolled sideways and the Key and Data Type columns disappeared. Auto-sized columns are now capped at 480 px and longer text is cut with "...". Hovering a cut cell shows the whole text as a wrapped tooltip, and double-click still opens the full value for editing. Turning "Auto Column Width" off restores free resizing.

## [1.36.4] — 2026-11-15

### Changed
- README screenshots of the start page, SIP calculator, macOS installer and Mount ESP are now real captures of the app instead of renders with sample data. The host name, serial number and MAC addresses on the start page, and the temporary download path in the installer, are blacked out. The update prompt is still a render, because it needs a newer release than the installed build to appear.

## [1.36.3] — 2026-11-15

### Changed
- README, "What is new in this fork": added the start page, SIP / csr-active-config calculator, Create macOS installation, Mount ESP and in-app update, each with a screenshot (`docs/screenshots/`). The screenshots are the real dialogs rendered with sample data, so they show no serial number or disk of the machine they were made on. The update link at the bottom now points at this fork.

## [1.36.2] — 2026-11-15

### Fixed
- Windows and Linux workflows could not attach their packages to a release: the repository's default token is read-only and, unlike the macOS workflows, they did not ask for `contents: write`. They do now.

## [1.36.1] — 2026-11-15

### Fixed
- Self-update: the progress dialog closed itself when the download reached 100%, so the verification that follows ran with no dialog and no modality, and a second click on *Download* could start a second updater in the same temp folder. The dialog now stays until the update is staged or fails, and only one update can run at a time.
- Self-update: the *Online download updates* menu item could start an update at any time, including with no update check done, or for the version already installed (or an older one). It now says "check for updates first" or "you are using the latest version" instead.

## [1.36.0] — 2026-11-15

### Added
- **Self-update from GitHub releases (macOS).** The update check now reads `minhnhan-tran/OCAuxiliaryTools` instead of the upstream repo. When a newer release is found, *Download* no longer opens the old downloader on macOS: `src/selfupdate.cpp` downloads the `.dmg`, checks it against the SHA-256 that GitHub publishes for the asset, mounts it and checks the app inside (same bundle id, the announced version, a valid code signature, same signing team as the running app), copies it next to the running app, and asks to restart. A small script swaps the two after the app has quit, puts the old app back if anything fails, and reopens the app. Any failed check leaves the installed app untouched and offers the release page instead. Refused up front: a release with no published checksum, a read-only or translocated install location, too little free disk space. A stalled download times out after 60 s. Leftovers of an earlier update are cleaned at startup.
- `scripts/package-macos.sh`: bundles Qt and the Database, stamps the version, ad-hoc signs, and builds the `.dmg`. Both macOS workflows use it.

### Changed
- macOS workflows: a release tag must equal the app's version (`v<CurVersion>`), otherwise the build fails; the workflows get `contents: write` so they can publish the release.
- Windows and Linux keep the existing downloader.

## [1.35.2] — 2026-11-15

### Fixed
- macOS 10.12 build (Qt 5.9.9): `qEnvironmentVariable()` only exists since Qt 5.10; `postcheck.cpp` and `efibuilder.cpp` now use `QString::fromLocal8Bit(qgetenv(...))`.

## [1.35.1] — 2026-11-15

### Fixed
- Windows builds (MSVC and MinGW) failed to compile since 1.32.0: `<wingdi.h>` declares a function `StartPage()`, which hid the start page class of the same name (`mainwindow.cpp: error C2061: identifier 'StartPage'`). The class is now `HomePage`.
- macOS 10.12 build (Qt 5.9.9) failed in `dlgefibuilder.cpp`: `QUuid::WithoutBraces` only exists since Qt 5.11. The braces are now stripped by hand.

## [1.35.0] — 2026-11-15

### Added
- Mount ESP partition dialog: each partition now shows whether it is mounted. Mounted rows get a green dot and bold text, with the mount point in the tooltip; unmounted rows get a grey dot and dimmed text ("Not mounted" tooltip). The row text is unchanged, because Mount parses it.
- **Open EFI folder** is enabled only for a mounted partition, so it can no longer be clicked with nothing to open; its tooltip says to use Mount first.

## [1.34.3] — 2026-11-15

### Fixed
- Kernel > Add: a comment that merely starts with the letter "V" (for example "Vanilla patch") was taken for a version stamp and replaced by the kext version, losing the text. Only "V" followed by a digit is treated as the version now; the rest of the comment is kept. This mattered more since 1.34.2, which re-checks the tables every time the app becomes active.

## [1.34.2] — 2026-11-15

### Fixed
- Kernel > Add: the "V<version>" in the Comment column did not follow a kext that was replaced with a newer build. It was refreshed only when a config was opened, rows were added or removed, or a kext appeared or disappeared; replacing the files in place did none of those. The ACPI, Kernel, Tools and Drivers tables (file marks and kext versions) are now re-checked whenever the app becomes active again.

## [1.34.1] — 2026-11-15

### Fixed
- Mount ESP > Open EFI folder: it guessed the path from the volume name (`/Volumes/<name>/EFI/`). With two EFI partitions, which are usually both called "EFI", the second one mounts as `/Volumes/EFI 1`, so the button could open the wrong disk's folder or say "not mounted". It now asks `diskutil` where the selected partition is mounted, and opens that.

## [1.34.0] — 2026-11-15

### Added
- Toolbar button **Create macOS installation**, right after USB Mapping. It opens the same dialog as Tools > Create macOS installation. Icon: Material Symbols "install_desktop" (Apache-2.0, in `icon-material/`), rendered for the light and dark themes.
- Mount ESP partition dialog: new **Open EFI folder** button. It opens `/Volumes/<name>/EFI/` of the selected partition when it is already mounted, so no administrator password is needed; if it is not mounted it says so.

## [1.33.1] — 2026-11-01

### Fixed
- Start page: the status bar's version label ("V1.x.x") showed through the page's transparent margin at the bottom-left. The page now paints an opaque background and is raised above the status bar.

## [1.33.0] — 2026-11-01

### Added
- Start page shows more (macOS): uptime; each memory module (size, type, speed, maker); connected displays with resolution and refresh rate; storage (NVMe and SATA drives, the boot volume with file system and bus, EFI partitions); network adapters with MAC address; the default audio output; FileVault and Gatekeeper status; and the loaded non-Apple kexts (Lilu, WhateverGreen, ...).

### Changed
- All `system_profiler` data types are now read in a single call, so the page still fills in about two seconds.

## [1.32.1] — 2026-10-31

### Fixed
- System information page: `csr-active-config` was decoded wrongly when the value held printable bytes (`nvram` prints those as characters, not `%XX`), e.g. 0x67 showed as garbage. Both forms are decoded now.
- System information page: the graphics card's PCI vendor ID was always missing because the wrong `system_profiler` key was read; it is now derived from the vendor name (AMD 0x1002, Intel 0x8086, NVIDIA 0x10de).

## [1.32.0] — 2026-10-31

### Added
- **Start page with system information** (like Hackintool's System tab). When the app starts with no config.plist open, the window shows this computer's model, OS, serial and board ID, CPU, memory, graphics cards (with PCI IDs) and boot facts (OpenCore version, SIP, csr-active-config, boot-args) instead of an empty editor. Opening a config hides it; **Tools > System Information** brings it back. The probes run in a background thread (`sysinfo.*`, `startpage.*`). macOS gets the full list; Windows and Linux show a shorter one.

## [1.31.0] — 2026-10-31

### Added
- **Tools > SIP / csr-active-config Calculator...** (idea from Hackintool). Tick the SIP flags (names and bits from OpenCorePkg's AppleCsrConfig.h), or type a number / the 4-byte NVRAM Data, and the other forms update. Presets: enabled, OpenCore's default SIP-off value 0x27F, OCLP's root-patching value 0x803, all known flags. "Copy Data" copies the NVRAM value; "Apply to open config" sets csr-active-config under 7C436110-AB2A-4BBB-A880-FE41995C9F82 in NVRAM > Add (after a confirmation). Bits the dialog does not know are kept when you toggle others.

## [1.30.0] — 2026-10-29

### Changed
- Layout pass over the ACPI, Booter, Kernel and Misc tabs that had loose rows: ACPI Quirks, Booter Quirks, Kernel Emulate/Quirks/Scheme and Misc Boot/Debug/Security. Label and field rows are now aligned grids (labels share one column, fields fill the width), and the checkbox columns are packed at the top with even spacing instead of being stretched over the full height. Fixed widths on the moved dropdowns and fields were removed so they grow with the window. The table-only tabs (including DP and NVRAM) and the Preselection dropdowns are unchanged. No widget was renamed or removed.

## [1.29.1] — 2026-10-29

### Fixed
- UEFI > ProtocolOverrides: three checkbox layouts got a second, duplicate `spacing` property in 1.29.0 (the original one already won, so nothing changed on screen). Removed the duplicates. Also, ProtocolOverrides is only packed to the top; it was not converted to a grid.

## [1.29.0] — 2026-10-29

### Changed
- UEFI section tabs APFS, AppleInput, Audio, Input, Output, ProtocolOverrides and Quirks: the loose rows are now one aligned grid per tab (labels and fields share columns, fields fill the width), and the checkbox columns are packed at the top with even spacing instead of being stretched over the full height. The Drivers, ReservedMemory and Unload tables are unchanged. No widget was renamed or removed.

## [1.28.0] — 2026-10-29

### Changed
- PlatformInfo tabs DataHub, Memory, PlatformNVRAM and SMBIOS (and the SMBIOS wide layout): label/field rows are now one aligned grid per tab with even spacing, so labels, fields and buttons line up and fields grow with the window. SMBIOS uses three label/field pairs per row (fields were 75 px wide, now about 160 px). Two fixed-width limits removed (ARTFrequency, BID). No widget was renamed or removed.

## [1.27.3] — 2026-10-29

### Fixed
- PlatformInfo > Generic layout: the two spacers added in 1.27.2 were written as `Qt::Orientation::Vertical`, which Qt 5's uic reads as horizontal, so the fields and the SpoofVendor column were not packed at the top. They now use `Qt::Vertical`.

## [1.27.2] — 2026-10-29

### Changed
- PlatformInfo > Generic tab layout: the fields now sit in one aligned grid (labels, fields and Generate/Check buttons share columns) with even spacing, and grow with the window, instead of the four loose rows spread over the full height. SpoofVendor / MaxBIOSVersion / AdviseFeatures are packed at the top of the left column.

## [1.27.1] — 2026-10-29

### Fixed
- Post-Install Check (Updates): the kext check now recognises NVMeFix (`org.acidanthera.NVMeFix`) and CPUFriend (`org.acidanthera.driver.CPUFriend`); their bundle ids did not match, so they were never compared with the latest release.
- "macOS does not install updates by itself" gives no verdict when the setting was never changed (macOS then uses its default, which can be on) instead of passing.
- Fix notes now name the real menu entries (Tools > Backup EFI to Desktop, Tools > Upgrade OpenCore and Kexts).

## [1.27.0] — 2026-10-29

### Added
- Post-Install Check: new **Updates** group with five checks from Dortania's "Updating OpenCore and macOS" guide, to run before updating macOS:
  - a Time Machine backup from the last 30 days exists (the guide's "some form of recovery"; other recovery methods can ignore it);
  - OpenCore is the latest release (running version from `opencore-version`, compared with GitHub; needs internet);
  - the loaded Acidanthera kexts (Lilu, WhateverGreen, AppleALC, VirtualSMC, RestrictEvents, NVMeFix, CPUFriend) are the latest releases (needs internet);
  - macOS is not set to install updates by itself;
  - at least 30 GB of free space.
  Each skips or gives no verdict when it cannot tell (no OpenCore version, no network, no backup destination readable).

## [1.26.1] — 2026-10-27

### Fixed
- Post-Install Check "OpenCore boots from the internal disk": read the disk's Internal flag with grep instead of `plutil -extract ... raw`, which older macOS versions lack. There an internal disk would have been reported as missing (a false failure).

## [1.26.0] — 2026-10-27

### Added
- Post-Install Check (Boot and NVRAM): **OpenCore boots from the internal disk (no USB stick needed)**. It reads OpenCore's `boot-path` NVRAM variable, finds the partition OpenCore was started from, and asks macOS whether that disk is internal. External (still running from the stick) and missing disks fail; the check is skipped when the Mac was not started by OpenCore. If `boot-path` is not exposed (Misc > Security > ExposeSensitiveData bit 0x1) it gives no verdict and says how to enable it. It cannot see the internal EFI partition's contents or `LauncherOption`, and says so.

## [1.25.1] — 2026-10-27

### Fixed
- Create macOS Installation: a complete leftover `.part` download was accepted without the Apple signature check (the check ran on an empty path, showed a false error, and then enabled Install on the unverified file). The file is now verified before Install can be used.

## [1.25.0] — 2026-10-27

### Added
- Create macOS Installation: download the macOS installer inside the app, like OpenCore Legacy Patcher. It reads Apple's software-update catalog and lists every full installer (Tahoe back to Big Sur) with version, build and size, newest first; seed/beta builds are hidden unless ticked.
  - The `InstallAssistant.pkg` is downloaded with a progress bar, Cancel, and resume (a stalled connection is aborted after 60 s and the partial file kept). Only https `apple.com` addresses are accepted, and free disk space is checked first.
  - The finished file must carry an Apple package signature (`pkgutil --check-signature`) before it can be installed. "Install to /Applications..." then runs `sudo installer -pkg ...` in Terminal, which creates the `Install macOS *.app` the USB step uses.
### Changed
- The "From Apple" list no longer uses `softwareupdate --list-full-installers` (it only offered what Apple allows for the running Mac); the catalog also covers older macOS versions.

## [1.24.0] — 2026-10-27

### Added
- Tools > **Create macOS Installation...** (macOS only), modelled on Dortania's OpenCore Legacy Patcher: make a bootable macOS installer USB with Apple's `createinstallmedia`.
  - Lists the `Install macOS *.app` bundles in /Applications (or Browse to one), and the full installers Apple offers (`softwareupdate --list-full-installers`); a chosen one is downloaded in Terminal.
  - Only external physical drives of 16 GB or more are offered. Internal and virtual disks and the disk macOS runs from are never listed, and the drive is checked again right before the erase.
  - Optionally copies an OpenCore EFI folder (needs `BOOT/BOOTx64.efi` and `OC/config.plist`) onto the USB's EFI partition.
  - Nothing is erased from the app: the exact command is shown, opened in Terminal after an explicit "Erase and create" confirmation, and you type your password there.

## [1.23.1] — 2026-10-26

### Fixed
- EFI Builder: use `QString::SkipEmptyParts` instead of `Qt::SkipEmptyParts` (Qt 5.14+ only), so the app still builds with Qt 5.9.9 (the macOS 10.12 workflow).

## [1.23.0] — 2026-10-26

### Added
- EFI Builder: with a Turing-or-newer NVIDIA GPU in the hardware report (PCI device id 0x1E00 and up) and a macOS 15 / 26 target, the EFI is prepared for the [NullMoth NVIDIA driver](https://github.com/nullmoth/nvidia-macos-driver): boot-args `nvfb=1 nvaccel=1 nvfbheads=4 -nvkmsnosmooth amfi_get_out_of_my_way=0x1 amfi=0x80 ipc_control_port_options=0`, `nv_disable=1` / `-wegnoegpu` removed, `csr-active-config` OR-ed with 0x0A43, Lilu and AMFIPass added, and `SecureBootModel=Disabled`. Such a card is now listed as supported on macOS 15 / 26 (it was unsupported before). A note and a "Install the NVIDIA driver" next step explain that the driver itself is not bundled (separate project, non-commercial licence) and is untested here on real hardware. Older NVIDIA cards are unchanged.

## [1.22.1] — 2026-10-26

### Fixed
- Post-Install Check: the NullMoth NVIDIA driver checks now run only for Turing-or-newer cards (PCI device id 0x1E00 and up, the driver's own cut-off). Before, an older NVIDIA card (GTX 10 series, Kepler, Maxwell) showed two failures that no fix could clear; it is now skipped.

## [1.22.0] — 2026-10-26

### Added
- Post-Install Check (GPU): two checks for the [NullMoth NVIDIA macOS driver](https://github.com/nullmoth/nvidia-macos-driver), shown only when an NVIDIA display GPU is found and macOS is 15 or 26 (otherwise they are skipped).
  - **Driver loaded:** the NVRM and NVAccel kexts are loaded. The fix links open the project's releases page and list the loaded NullMoth kexts.
  - **OpenCore settings:** the running boot-args (nvfb=1, nvaccel=1, nvfbheads=4, -nvkmsnosmooth, amfi_get_out_of_my_way=0x1, amfi=0x80, ipc_control_port_options=0), no nv_disable=1 or -wegnoegpu, csr-active-config including 0x0A43, and Lilu plus AMFIPass loaded. SecureBootModel cannot be read from a running system, so the check says to confirm it in config.plist.
- Nothing from the driver is bundled or installed: its licence (PolyForm Noncommercial) is for the user to read, so the checks only detect and link to it. Supports Turing and newer only, as the driver does.

## [1.21.4] — 2026-10-26

### Changed
- README: screenshots of the main window (Material theme), EFI Builder, USB Mapping and Post-Install Check, in `docs/screenshots/`.

## [1.21.3] — 2026-10-26

### Fixed
- README: the build needs C++11 (as set in the .pro file), and the Post-Install Check button description now matches the code.

## [1.21.2] — 2026-10-26

### Changed
- README rewritten: lists this fork's additions (EFI Builder, USB Mapping, Post-Install Check, themes and icon sets), with credit to OpCore Simplify, USBMap, Material Symbols and the original OCAuxiliaryTools.

## [1.21.1] — 2026-10-26

### Fixed
- Material icon set: the "file modified" Save icon is now blue like the classic one, not orange.

## [1.21.0] — 2026-10-26

### Added
- Switchable icon sets (Preferences > Icon set, applied on restart): **Classic** (the existing PNGs, default) or **Material Symbols** (Apache-2.0 SVGs in `icon-material/`). Material icons are tinted at runtime from one file each, so the dark, light and selected variants follow the theme. Icons without a Material equivalent keep the classic PNG. The choice is stored as `IconStyle` in the INI file. Adds the Qt SVG module (`QT += svg`).

## [1.20.4] — 2026-10-26

### Changed
- Performance: the green/red file-status marking (run on open, add/delete row, undo/redo) no longer builds and leaks a text-editor widget per kext row to read its version; the version is read with a regex and cached by file time/size. The status icons are parsed once instead of per row, tables skip repaints while updating, and unchanged version cells are no longer rewritten (which also fired spurious "modified" signals).

## [1.20.3] — 2026-10-26

### Fixed
- EFI Builder kext planning, aligned with OpCore Simplify: **UTBDefault** is now always added (it pulls in **USBToolBox**); **NVMeFix** is chosen when a storage controller is named NVMe / NVM Express (before, the check matched the wrong field); Atheros Wi-Fi now adds corecaptureElCap, AirPortAtheros40-Tahoe (macOS 26) and **AMFIPass** (macOS 12+).

## [1.20.2] — 2026-10-26

### Fixed
- EFI Builder kext download: repos that publish only pre-releases have no GitHub "latest" release, so the request returned 404 and the kext was reported as unavailable (laobamac AirportItlwm). It now falls back to the newest release.

## [1.20.1] — 2026-10-26

### Fixed
- EFI Builder Wi-Fi choice: the "laobamac AirportItlwm" option could never be installed. The download holds `AirportItlwm.kext`, but the builder looked for `AirportItlwm-laobamac.kext` and then pointed the config at a binary of that name. It now looks for the real bundle and uses its real executable name.

## [1.20.0] — 2026-10-26

### Added
- EFI Builder: Intel Wi-Fi kext choice, ported from OpCore Simplify. When the report has an Intel Wi-Fi card, an "Intel Wi-Fi kext" box offers laobamac AirportItlwm (native Wi-Fi on Sequoia 15.2+/Tahoe without root patches, only when the target supports it), AirportItlwm and itlwm, with OpCore Simplify's recommended default. AirportItlwm on Sequoia/Tahoe also adds IOSkywalkFamily and AMFIPass (plus AirPortBrcmNIC-Tahoe, `-amfipassbeta` on Tahoe), sets SecureBootModel to Disabled and adds an OCLP note. Before, the planner always picked AirportItlwm, which needs OCLP root patches on those macOS versions.

## [1.19.1] — 2026-10-26

### Fixed
- EFI Builder Tahoe audio: the "AppleALC + OpenCore Legacy Patcher" choice now also adds AMFIPass and sets SecureBootModel to Disabled, as OpCore Simplify does. Root patches cannot be applied without them; before, only `-amfipassbeta` was added.

## [1.19.0] — 2026-10-26

### Added
- EFI Builder: audio choice for macOS 26 Tahoe, ported from OpCore Simplify. Tahoe removed AppleHDA, so for a target of macOS 26 and a supported codec the dialog now shows an "Audio (macOS Tahoe)" box: **AppleALC + SimpleHDA** (default, no root patches; the SimpleHDA kext is added to the build) or **AppleALC + OpenCore Legacy Patcher** (root-patch AppleHDA; adds `-amfipassbeta` and a note to run OCLP). The box is hidden for older macOS versions or when there is no supported codec.

## [1.18.1] — 2026-10-26

### Fixed
- EFI Builder GPU selection: a GPU that macOS does not support natively is now only offered on its own, not combined with other GPUs, as OpCore Simplify does. Before, such combinations could be picked and then fail.

## [1.18.0] — 2026-10-26

### Added
- EFI Builder: GPU selection, ported from OpCore Simplify. When the report has several GPUs, a "GPU" box lists the valid combinations (APU, Navi 22 and the rest are kept apart to avoid kext conflicts) with the macOS range each supports. The plan, SMBIOS, kexts and macOS list follow the chosen combination, and GPUs that are not picked get `disable-gpu` in DeviceProperties. The default keeps as many GPUs as are valid together, so a report with a discrete GPU plus an Intel iGPU behaves as before unless you change it.

## [1.17.3] — 2026-10-25

### Fixed
- EFI Builder: the header comment for `applyPlan` had been replaced by the text for the new `pruneUnused`; each function now has its own comment again (no behaviour change).

## [1.17.2] — 2026-10-25

### Fixed
- EFI Builder: the generated config.plist and EFI folder no longer carry unused entries. Disabled rows left over from the base template (sample DSDT/SSDT rows, IntelMausi, Legacy_USB3, Voodoo, Broadcom and other kexts, unused SSDTs) are removed, so ACPI > Add and Kernel > Add list only what the build uses and only those SSDT files are copied.

## [1.17.1] — 2026-10-25

### Fixed
- Post-Install Check: the RestrictEvents check applied to every Mac Pro SMBIOS, but the Dortania memory page is only about MacPro7,1. Other Mac Pro models (e.g. MacPro6,1) were wrongly reported as failing; they are now skipped.

## [1.17.0] — 2026-10-25

### Added
- Post-Install Check: 4 new checks taken from the Dortania OpenCore Post-Install guide.
  - Clover leftovers: Clover's NVRAM scripts (rc.clover.lib and the rc.boot.d / rc.shutdown.d files) are still installed (NVRAM page).
  - ROM matches en0: the NVRAM ROM equals the en0 MAC address, which iMessage/FaceTime prefer (iServices page). Skipped when there is no en0 or no ROM.
  - Battery recognised: the firmware has an ACPI battery but macOS has no AppleSmartBattery; points to ECEnabler and SMCBatteryManager (battery page). Skipped on Macs without a battery.
  - RestrictEvents on a Mac Pro SMBIOS: the memory notification fix (memory page). Skipped on other models.

## [1.16.1] — 2026-10-25

### Fixed
- The USB Mapping toolbar icon was a wide, thin shape that looked small next to the other icons. It is now an upright, bolder USB symbol that fills the icon and stays readable at toolbar size.

## [1.16.0] — 2026-10-25

### Added
- Toolbar button "USB Mapping", right after "Post-Install Check". It opens the same window as Tools > USB Mapping, and has its own icon in light and dark themes.

## [1.15.2] — 2026-10-25

### Fixed
- USB Mapping: at the default window size a horizontal scrollbar appeared because the columns were slightly wider than the table. The columns are a little narrower and the window a little wider, so everything fits.

## [1.15.1] — 2026-10-25

### Changed
- USB Mapping: the "Devices seen" column now shows each device as a coloured chip by kind (hub, Bluetooth, input, storage, media, other), and rows that have a device are tinted with a bold port name so the real ports stand out. The column is sized to fit the longest row.

### Fixed
- USB Mapping: text in this window lost the space after a comma or full stop ("1.Click", "controller(s),15 port(s)") because of kerning at the app's 12 px font. Kerning is now off for this window.

## [1.15.0] — 2026-10-25

### Added
- **Tools > USB Mapping**: a native C++/Qt port of [corpnewt/USBMap](https://github.com/corpnewt/USBMap) (MIT, licence in `src/usbmap/LICENSE-USBMap.txt`), so no Python or Terminal is needed.
  - **Discover ports** reads `ioreg` and lists every USB controller and port, with its class, detected connector type and the devices plugged into it. Run it again after plugging a device into another port: ports with a device are remembered across runs.
  - Tick the ports to keep (a warning appears above 15 per controller, macOS's limit), pick a connector type (USB 2/3 Type-A, Type-C variants, Internal) and give each port a nickname.
  - **Build USBMap.kext** writes the kext (`AppleUSBHostMergeProperties`, or the legacy `AppleUSBMergeNub` for macOS 10.11 - 10.14). The choices are saved to `~/.ocat/USBMap/map.json` and reloaded next time. **Load ioreg dump** works from a saved dump on any OS.
- The generated `Info.plist` was checked against USBMap's own output on the same `ioreg` data and is identical, including with a port nickname, a connector override and a disabled port.

### Not included yet
- Adding the kext to `EFI/OC/Kexts` and `config.plist` for you (the dialog tells you the steps), and hub mapping on old EHCI machines (written but untested without hardware).

## [1.14.1] — 2026-10-25

### Fixed
- Post-Install Check: the LAN router and internet checks asked macOS for "the" default route, which with some VPNs is a tunnel that has no gateway address, so a working network was reported as "not connected" (or the internet check was skipped). They now use the first IPv4 default route that has a real gateway.
- The Ethernet-driver explanation said Aquantia controllers are supported natively; the kext guide lists AppleEthernetAquantiaAqtion.kext for them, so it now says that.

## [1.14.0] — 2026-10-25

### Added
- Post-Install Check: a new **LAN** group with five checks.
  - **The Ethernet controller has a working driver** (Dortania kext guide): fails when the PCI bus has an Ethernet controller but no network interface was created for it. The fix lists the controller's vendor:device ID, its vendor name and any Ethernet kexts that are loaded.
  - **en0 exists and is marked built-in** (Dortania "Fixing en0"): Apple services need it. The fix shows en0 and the network ports, and the note explains the network-settings reset and the `built-in` property.
  - **The wired link runs at gigabit speed or faster, full duplex**, **the router answers** (ping and ARP), and **DNS works and the internet is reachable**. These three are general advice, not from the guide, and say so. The internet check loads Apple's own connectivity page (captive.apple.com) and nothing else.
- Each check has a **Run here** script that shows what the check saw. They only read information.
- The checks are Skipped when they do not apply: no wired controller, no cable, or no network connection at all.

## [1.13.1] — 2026-10-25

### Fixed
- Post-Install Check: the USB and NVMe scripts dumped the whole IORegistry subtree (up to 12,000 characters), but the window shows only the first 1,500, so the lines that mattered (the loaded USB map kexts, "NVMeFix loaded") were cut off. They now print just the controllers, port counts and the kext list, and every script's output fits.

## [1.13.0] — 2026-10-25

### Added
- Post-Install Check: almost every problem now has a **Run here** script next to the link to the guide page, so the window no longer ends at "open the guide".
  - **Serial number:** generates a valid serial / MLB for this Mac's SMBIOS model with the bundled macserial, plus a SmUUID.
  - **Diagnostics:** the GPU, audio, USB (ports and map kexts), NVMe, CPU / XCPM, SIP, Wi-Fi, Bluetooth and keyboard / trackpad problems each get a script that lists the IDs and loaded kexts you need to choose the right fix. Wi-Fi, Bluetooth and the hardware lists say plainly when nothing is found.
- These scripts only read information. Fixes that change your EFI or `config.plist` still have to be made there; the app does not edit them from this window. The sleep and power fixes that change settings keep asking for confirmation and your password.

## [1.12.1] — 2026-10-25

### Fixed
- Post-Install Check: the laptop test behind the keyboard/trackpad checks relied on a MacBook model name or a working battery driver, so a laptop that uses an iMac/Mac mini SMBIOS (common on Hackintosh) without a battery kext was wrongly Skipped as "not a laptop". It now also counts the firmware's ACPI lid or battery device (PNP0C0D / PNP0C0A).

## [1.12.0] — 2026-10-25

### Added
- Post-Install Check: a new **Skipped** result (grey) for checks that do not apply to this Mac, instead of "Unknown". The summary counts them separately ("N skipped").

### Changed
- Trackpad and Keyboard: "A laptop keyboard / trackpad driver is loaded" and "A trackpad is detected" are now Skipped on a desktop (no battery or laptop model), and "VoodooInput loads before VoodooPS2 / VoodooI2C" is Skipped when neither of those is loaded. Each one shows why it was skipped.

## [1.11.2] — 2026-10-25

### Changed
- New app icon (a blue-to-teal ring) on every platform: `Icon.icns` (macOS, all sizes from 16 to 1024), `my.ico` (Windows, 16 to 256) and `icon.png` (Linux, and the About / splash image). The background is transparent.

## [1.11.1] — 2026-10-25

### Fixed
- Post-Install Check: closing the window while a fix was still running (for example with the password prompt open) let the finished process call into the half-destroyed dialog. The window now stops the running fix and disconnects it when it closes.

## [1.11.0] — 2026-10-25

### Added
- Post-Install Check: a **Run** button on fixes that are safe to run from the window. It first shows the exact command (and, for power settings, the value they have now), asks you to confirm, and then runs it. Power-management fixes (`pmset -a <setting> <number>`) use macOS's own administrator password prompt, and the check is re-run afterwards so you can see whether it now passes. Read-only diagnostic fixes run without a password and show their output.
- Nothing else can be run this way: the app only accepts `pmset -a <setting> <number>` as an admin command, whatever the data says (the unit tests cover shell tricks such as `;`, `&&`, `$()` and newlines). `trimforce`, which asks for confirmation and restarts, stays in Terminal.

## [1.10.2] — 2026-10-25

### Fixed
- Post-Install Check: the Windows time-sync command shipped in 1.10.1 had a broken shell quote and failed to run (it showed no verdict). Fixed; it is now tested against 9 registry fixtures, including stale copies of the record, and against the real Windows volume.

## [1.10.1] — 2026-10-25

### Fixed
- Post-Install Check: the Windows time-sync check used only the first `RealTimeIsUniversal` record it found in the offline registry, and a registry file can keep stale copies of a record from earlier edits. It now reads every copy and gives no verdict when they disagree.

## [1.10.0] — 2026-10-25

### Added
- Post-Install Check: **Windows dual-boot time sync**. If a Windows volume is mounted, the check reads its offline registry for `RealTimeIsUniversal`: macOS keeps the hardware clock in UTC and Windows in local time, so the clock is wrong after every OS switch (the Dortania guide recommends changing Windows, not macOS). The fix shows the `reg add` command to run in Windows.
- It gives no verdict when no Windows volume is mounted (not installed, encrypted with BitLocker, or just not mounted) or the registry cannot be read reliably, for example when Windows left unsaved changes in the registry logs (turn Fast Startup off).

## [1.9.1] — 2026-10-25

### Fixed
- Post-Install Check: the laptop input-driver check counted VoodooInput (or only VoodooI2CServices) alone as a working driver; it now needs VoodooPS2, the VoodooI2C core, VoodooRMI / SMBus or an Apple SPI / top-case driver.
- The trackpad check treated any digitizer (touchscreen, pen tablet) as a trackpad; only a Touch Pad digitizer or a device named trackpad / touchpad counts now.
- Removed a claim about trackpad lag that I could not confirm in the guide.

## [1.9.0] — 2026-10-25

### Added
- Post-Install Check, three new groups from the Dortania guides:
  - **CPU Power Management**: X86PlatformPlugin (XCPM) is loaded (Haswell and newer Intel; Sandy / Ivy Bridge and AMD give no verdict), and CPUFriend is not loaded without it.
  - **Hardware Decoding / Encoding (VDA)**: H.264 hardware decoding, HEVC hardware decoding and H.264 hardware encoding, read through the VideoToolbox API (the guide's VDADecoderChecker tool tests the same thing). HEVC and encoding are informational since many GPUs lack them.
  - **Trackpad and Keyboard**: a laptop input driver is loaded (VoodooPS2 / VoodooI2C / SPI), VoodooInput loads before VoodooPS2 / VoodooI2C (the guide's fix for "keyboard works but trackpad does not"), and a trackpad or pointing device is visible on a laptop.
- Laptop detection uses the SMBIOS model or a battery, so the keyboard checks give no verdict on a desktop. A mouse plugged into a laptop hides a missing trackpad (no verdict). The keyboard / trackpad checks are not yet tested on real laptop hardware.

## [1.8.3] — 2026-10-25

### Fixed
- CI: macOS workflows use the `macos-15-intel` runner, because `macos-13` has been retired and its jobs stayed queued.
- CI: MinGW workflow uses the valid `cache` input and an unpinned MinGW tool version for aqt.

## [1.8.2] — 2026-10-25

### Fixed
- CI: the MinGW workflow now uses `actions/upload-artifact@v4` and `actions/checkout@v4`; v2 is rejected by GitHub, so the job failed at setup.

## [1.8.1] — 2026-10-25

### Fixed
- CI: the macOS workflows now run on the Intel `macos-13` runner, since the Qt 5 `clang_64` builds are x86_64-only and failed to build on the arm64 `macos-latest`.
- CI: the MinGW workflow uses `windows-2022` instead of the retired `windows-2019` image, which left the job queued forever.
- CI: replaced the invalid `cached` input of install-qt-action with `cache`, and updated `actions/checkout` to v4.

## [1.8.0] — 2026-10-24

### Added
- Post-Install Check: a GPU checklist covering iGPU and dGPU, from the Dortania DRM / hardware-acceleration page. **Graphics card detected**, **Lilu and WhateverGreen loaded**, **no legacy graphics kexts** (IntelGraphicsFixup, NvidiaGraphicsFixup, Shiki), **iGPU accelerated (Metal)**, **discrete GPU accelerated (Metal)** and **an AMD discrete GPU for hardware DRM** (a limitation, not a fault). The iGPU is told apart from the dGPU by vendor first, so it does not depend on the bus line.
- The iGPU / dGPU checks give no verdict when that kind of GPU is not present, and the explanations repeat the guide's checklist (matching SMBIOS, platform-id, no needless ACPI renames).
- Replaces the single "GPU acceleration" check.

## [1.7.1] — 2026-10-24

### Fixed
- Post-Install Check: the USB map and 15-port checks treated any port with a connector type as "mapped", but macOS fills that in from the board's ACPI even without a map. They now look for an injected ports table or a loaded map kext, so an unmapped system is flagged.

## [1.7.0] — 2026-10-24

### Added
- Post-Install Check: more USB checks, based on the Dortania USB guide. **Port map** now looks at the ports themselves (a codeless map kext does not appear in the kext list), **15-port limit** (a controller with 15+ ports where some are unmapped), **USBInjectAll left in** after mapping, and **Bluetooth on an internal port** (connector 255, so Handoff and Continuity keep working).
- Every USB check reports "Unknown" when no USB data could be read, instead of passing.
- A port counts as mapped only if a port map is applied to the controller (a ports table) or a map kext is loaded. Connector types alone are not enough, since macOS also reads them from the board's ACPI.

## [1.6.1] — 2026-10-24

### Fixed
- Post-Install Check: the CPU core-count check no longer reports a problem on hybrid Intel CPUs. A report count between macOS's physical and logical counts (for example 16 cores against 8 physical / 24 logical on an i7-13700F) now gives no verdict. AMD and clearly wrong counts are still flagged.

## [1.6.0] — 2026-10-24

### Added
- Post-Install Check: CPU checks. Pick a Hardware Sniffer `Report.json` at the top of the window and two checks compare it with what macOS reports: **CPU name** (ignores the "13th Gen", "@ 3.6GHz", "n-Core" and "(R)/(TM)" decorations; variants such as i7-8700 vs i7-8700K are different CPUs) and **core count** (matches either physical cores or threads, since hybrid Intel CPUs differ). Without a report they say so instead of guessing.
- A third check needs no report: the CPU name must not be empty, and where the name states a core count (for example AMD "16-Core") it must match the cores macOS sees, which catches wrong AMD core-count patches.
- This cannot detect a CPU spoofed at the CPUID level; the explanation says so.

## [1.5.1] — 2026-10-24

### Added
- A **Post-Install Check** button on the toolbar, right after **Build EFI**, with light and dark icons that follow the theme. It opens the same dialog as Tools ▸ Post-Install Check... (macOS only; on other systems the dialog explains that it must run on the Hackintosh).

## [1.5.0] — 2026-10-24

### Added
- Post-Install Check: two more sleep/wake checks from the Dortania sleep guide. **NVMeFix** (an NVMe drive is present but NVMeFix.kext is not loaded) and **TSC sync** (a hint for server-class Xeon E5/E7/W/Scalable and X/XE Core CPUs without CpuTscSync, VoodooTSCSync or TSCAdjustReset; desktop Xeon E3 and Asus laptops are not covered).
- The failed-sleep advice now mentions the guide's RTC section ("BIOS Restarted in Safemode" on Z3xx boards). That error only appears at shutdown, so it cannot be checked from a running system and is not a separate check.

## [1.4.1] — 2026-10-24

### Fixed
- Post-Install Check: explanations now follow the Dortania sleep guide, which I read from its GitHub source. Before, several were written from memory (powernap, proximitywake, tcpkeepalive, standby), and the failed-sleep advice now lists the guide's main offenders (USB, GPUs, Thunderbolt, NICs, NVMe, CPU power management). `hibernatemode`, SIP and TRIM are not in the guide, so their text says so; for hibernation the guide uses `HibernateMode = None` in config.plist.
- The "Dual-boot other systems" step in Next steps linked to a page that returns 404; it now opens the Dortania OpenCore Multiboot guide.

## [1.4.0] — 2026-10-24

### Added
- Tools ▸ "Post-Install Check..." (macOS only): inspects the running Hackintosh against the Dortania post-install guide and lists what needs attention. Sleep/wake comes first (hibernatemode, standby, autopoweroff, powernap, proximitywake, tcpkeepalive, failed sleep/wake in the last 7 days, assertions blocking sleep), then SIP, GPU/Metal, audio, Bluetooth, Wi-Fi, USB map kext, TRIM and the SMBIOS serial.
- A failing check shows why it matters and the exact fix commands, each with **Copy** and **Run in Terminal**. Run in Terminal opens Terminal.app with the command shown and waits for Return, so you review it and enter any sudo password yourself; the app never runs a fix on its own.
- Checks are data (`src/postcheck/checks.json`), all read-only and sudo-free. A check whose output is missing or unexpected reports "Unknown" instead of guessing. "Copy report" puts the results on the clipboard for forum help.
- On Windows/Linux the dialog explains that the check must run on the Hackintosh itself.

## [1.3.0] — 2026-10-24

### Added
- Help ▸ "OpenCore Post-Install Guide" opens the Dortania guide.
- After generating an EFI, a "Next steps" window lists the post-install tasks that apply to the build (USB map, iServices, audio, power management, sleep, security, ...), each with a link to the matching guide page. The list is data-driven (`src/efibuilder/postinstall.json`; conditions: laptop, desktop, intel, amd, audio, kext:<Name>).
- EFI Builder "Finalize" options, all off by default: quiet boot (drops `-v` / debug boot-args, debug logging off), hide the boot picker (Esc/Space still shows it), and the graphical picker (OpenCanopy, skipped with a note if the driver or Resources are not in the Database).

## [1.2.0] — 2026-10-24

### Added
- EFI Builder: audio codec layout selection, as in OpCore Simplify. The codec's layouts are listed in Customize ▸ Audio (recommended authors in bold, default marked). The chosen id is written as `layout-id` on the audio controller's PCI path, or as `alcid=` when the controller is not in the report. Nothing is added if the base config already has an active `layout-id`.

## [1.1.0] — 2026-10-24

### Added
- EFI Builder reads the `ACPI` folder that Hardware Sniffer dumps next to `Report.json` (auto-detected, or pick it with "Browse ACPI..."). The tables are validated (header length, DSDT present) and used to choose SSDTs from the Database: PLUG, EC/USBX variant (laptop / non-LPCB), AWAC-DISABLE, RTC0, PMC, UNC, SBUS-MCHC, ALS0/PNLF, IMEI. An SSDT is skipped when your DSDT already defines the device, and the build summary warns when a scope such as LPCB or the processor scope is missing.
- Patches that OpCore Simplify generates with `iasl` (battery, XOSI, HPET, CMOS, GPI0, USB reset, Sandy/Ivy Bridge PM) are not generated; the summary lists the ones your hardware needs.

## [1.0.1] — 2026-10-24

### Added
- "Build EFI" toolbar button, placed just before "Browse Catalog", that opens the EFI Builder. It has its own light/dark icon (`efi.png` / `efi0.png`).

## [1.0.0] — 2026-10-24

### Added
- Material design theme (`src/theme/material.qss`) with light and dark variants, applied app-wide.
- Dark theme option; "Material design" and "Dark theme" checkboxes in Preferences (saved as `MaterialTheme` / `DarkTheme`), applied live.
- `src/theme.h`: central theme module (`Theme::apply`, `Theme::isDark`, `Theme::icon`, `Theme::listStyle`).
- EFI Builder (Edit > "EFI Builder (OpCore Simplify)..."): loads a Hardware Sniffer `Report.json`, validates it, checks per-device macOS compatibility, picks a base config / SMBIOS / kexts / boot-args, and hands off to the existing Generate EFI. Rules and datasets are ported from lzhoang2801/OpCore-Simplify (BSD-3-Clause); see `src/efibuilder/LICENSE-OpCore-Simplify.txt` and `scripts/gen_efi_data.py`.
  - Not yet ported: ACPI SSDT generation, USB mapping, Wi-Fi profile extraction, AMD vanilla kernel patches, iGPU framebuffer patching, auto-download of newer OpenCorePkg.
  - Kexts chosen for the build are downloaded automatically (Dortania build repo, direct URL, GitHub releases) into the Database `EFI/OC/Kexts` folder, using the proxy/token from Preferences.
  - Customize dialog: pick the SMBIOS model and the kext list (Edit → EFI Builder).

### Changed
- Versioning switched from the date-style `20250002` to semantic versions. The update check now compares `MAJOR.MINOR.PATCH` numerically (a leading `v` on release tags is ignored) and never treats a legacy date-style tag as newer. Release tags must use the new format, e.g. `1.0.1`.
- Main/sub list styles moved from inline C++ strings to `src/theme/list-{dark,light}.qss`.
- Toolbar icon dark/light selection deduplicated through `Theme::icon`.
- Tooltip follows the active theme and refreshes on every popup.

### Fixed
- Material theme on by default no longer overrides a dark OS appearance.
