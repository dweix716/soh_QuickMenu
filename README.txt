QuickMenu v0.2 — SoH 9.2.3 source integration preview (not an executable)

Baseline: uploaded Shipwright-CN-cn.zip, archive commit 9749ffb8a31b5cd61f754f3aea564192e52565c6. CMake project version 9.2.3.

Implemented in source: R3 rising-edge toggle, physical SDL controller polling, ocarina/dialogue/cutscene exclusion, left-stick/D-pad selection with repeat, owned and age-compatible equipment/inventory filtering, native icon rendering, native ammo digits at bottom-left, no text or frames, five-item viewport with equal center spacing. Game update skipped while the menu is active. Closing after changing selection commits it; closing without moving leaves equipment unchanged. Gear is directly equipped; usable inventory items swap onto C-right. No changes to config or save schema. No writes to original executable.

Limitations: provisional selection policy (R3 closes and commits only after movement; C-right destination); first SDL controller only, not port-aware; age-incompatible gear hidden; bottles, trade items, masks and elemental arrows omitted from first integration to avoid unsafe assignment; no smooth animation yet. Freeze strategy and held-item state need in-game testing. Not compiled or linked against full SoH; official English source has not been tested. This is a developer preview, not a release. Back up game directory and saves before running any compiled binary. Do not run two executables concurrently.

Files: apply.py checks exact source anchors, backs up and edits three source files only. --check performs no writes. quickmenu.inc, draw.inc, r3.inc contain implementation. build-cn.ps1 attempts a clean build with pinned commit and recursive submodules, then copies output under a new filename. No installation into game folder is performed.

Windows requirements from upstream docs: Visual Studio 2022 Desktop development with C++, MSVC v143, Windows SDK, Git, Python 3, CMake >=3.26. Make these programs available on PATH.
Run from PowerShell in the extracted package:
  powershell -ExecutionPolicy Bypass -File .\build-cn.ps1
If building a separately cloned source tree:
  python .\apply.py C:\path\Shipwright --check
  python .\apply.py C:\path\Shipwright
Then follow that repository's docs/BUILDING.md. Copy built executable as soh_QuickMenu.exe to a COPY of the matching game installation. If resource versions differ or dependencies are missing, do not overwrite the existing resources; investigate first.

Official release: use the matching official 9.2.3 checkout with recursive submodules and run --check. A successful anchor check is not proof of compilation or compatibility. Build separately; never use the Chinese executable as a universal binary without testing.

Validation performed here: inspected archive and verified exact anchors in the three Chinese source files, applied patch to disposable extracted copy. No Windows executable produced. No runtime tests.
