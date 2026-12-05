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

## Inventory (all features reviewed)

| Area | Status |
|---|---|
| Open / load (`openFile`, `Parser*`, `set_TableData`, `checkFiles`) | Profiled, fixed (1.38.2) |
| Find / Next / Previous (`findTable`, `goResultsTable`) | Profiled, fixed (1.38.3), behaviour verified identical |
| Icons (`updateIconStatus`, `IconSet::icon`) | Fixed (1.38.2, 1.38.3) |
| Process helpers (`diskutil`, `macserial`, WMIC) | Leaks + unbounded waits fixed (1.38.1) |
| Save / serialize | Measured ~60-100 ms; fine, no change |
| Database dialog / Sync OC dialog | Measured ~4 / ~10 ms constructors; fine |
| Undo / redo | Measured <1 ms per command; fine |
| Update check / download (`SelfUpdate`, `Method::getCode`) | Reviewed: network via `QNetworkAccessManager` + nested event loop (UI stays responsive); verify/stage runs in a `QThread`; network-bound, not measured |
| Start page (`HomePage`) | Probes run on a worker thread |
| Auto column width | Reviewed; not a hotspot |

## Issue list

1. Opening a config re-decoded the Save icon per cell, header re-measured per row - fixed 1.38.2.
2. Find wrote/read one `.ini` per hit and rescanned all sections per Next - fixed 1.38.3.
3. `QProcess`/`QTextEdit` leaked per call in diskutil/macserial/WMIC helpers; waits unbounded;
   `getDriverName` off-by-one - fixed 1.38.1.
4. Open (not fixed, deliberate): `ui->listFind->setCurrentRow(0)` after a search still
   costs ~460 ms for a many-hit search (it triggers `goResultsTable` once, which must
   locate the table the first time). Acceptable; one-off per search.
5. Deferred: `macserial` still runs synchronously on a serial/model edit (~5.6 ms, bounded
   to 10 s); making it async would change the edit flow for no visible gain.
6. Deferred: `diskutil` helpers are 70-165 ms per call because they spawn `diskutil`;
   Mount ESP calls them per disk/partition (a few dozen calls). Caching their results
   would risk stale data after a mount, so left as is.
