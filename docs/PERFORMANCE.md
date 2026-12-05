# Performance audit

Method: release build (Qt 5.15.2, macOS), temporary `QElapsedTimer` probes plus `sample(1)`,
`Database/BaseConfigs/SampleCustom.plist`, 3 runs each. Probes were removed before commit.

## Measurements

| Phase of `openFile` | Before | After |
|---|---|---|
| Parse plist | 5 ms | 5 ms |
| Populate widgets (`Parser*`) | ~1170 ms | ~145 ms |
| `checkFiles` (4 tables) | ~800 ms | ~15 ms |
| **Total** | **~2070 ms** | **~180 ms** |

Causes: `updateIconStatus()` (per `itemChanged`, i.e. per cell) rebuilt the Save `QIcon`
from a PNG each call (1.38.2); `checkFiles` `setItem` forced the `ResizeToContents`
vertical header to re-measure each row (1.38.2). Leaked `QProcess`/`QTextEdit` in the
`diskutil`/`macserial`/WMIC helpers, unbounded `waitForFinished` (1.38.1; not timed,
correctness/leak fix).

## Inventory

| Area | Status |
|---|---|
| Open / load config (`openFile`, `Parser*`, `set_TableData`, `checkFiles`) | Profiled, fixed |
| Process helpers (`diskutil`, `macserial`, WMIC) | Reviewed, fixed |
| `macserial` run on serial/model edit | Reviewed; still synchronous (~ms process, bounded 10 s). Deferred |
| Auto column width (`init_AutoColumnWidth`) | Reviewed; not a hotspot (no gain when disabled during load) |
| Start page (`HomePage`) | Runs probes in a worker thread; not a hotspot |
| Save / serialize, Database dialog, Sync OC, Find, Diff, Undo/redo, Update check | Not profiled |
