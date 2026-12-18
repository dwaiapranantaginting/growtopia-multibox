# growtopia-multibox

Run **multiple Growtopia instances on one PC** — no binary patching, no injector, no launcher required.
Just a drop-in `version.dll` next to `Growtopia.exe`.

## The problem

Growtopia refuses to run twice, dying in two separate ways:

1. **Singleton mutex** named `Growtopia` → second instance shows
   *"An instance of Growtopia is already running! Go play that one."* and exits.
2. **Exclusive file lock** on `%LOCALAPPDATA%\Growtopia\log.txt` → second instance fails with
   *"Error initializing the game. Did you unzip everything right?"*

## How it works

The game binary is **never modified**. Instead, a proxy `version.dll` is placed in the game
folder — Windows loads it before `Growtopia.exe` starts (application-directory search order;
`version.dll` is not a KnownDLL). From `DllMain` it installs inline hooks with
[MinHook](https://github.com/TsudaKageyu/minHook) (the game resolves most APIs dynamically at
runtime, so import-table redirection alone is not enough):

| Hook | Effect |
|---|---|
| `OpenMutexA/W`, `NtOpenMutant` | singleton **detection** calls are forced to fail → the game never sees "another instance" |
| `CreateMutexA/W`, `NtCreateMutant` | first instance creates the real mutex; later instances get a per-PID name (`Growtopia_mb<PID>`); the post-create **verify open** is redirected to the instance's own mutex |
| `CreateFile2W`, `NtCreateFile` | share mode on `log.txt` / `save.dat` forced `0x3 → 0x7` (adds `FILE_SHARE_DELETE`) → no sharing violations between instances |
| `MessageBoxA/W` | logged with caller backtrace for diagnostics |

## Build

Requirements:

- MinGW-w64 (x64 `g++` on `PATH`, or at `D:\mingw64\bin\`)
- Windows PowerShell
- optional: Python + `pefile` for output verification

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Output: `version.dll` (x64) in the repo root.

## Install

Copy `version.dll` into the Growtopia folder, right next to `Growtopia.exe`:

```powershell
copy version.dll "C:\path\to\Growtopia\"
```

## Usage

- **Double-click `Growtopia.exe` as many times as you want.** Each launch is an independent
  instance — the proxy does the rest.
- Optionally launch through a helper tool's OPEN button (e.g. GABB multiboxing) — the proxy
  works either way; it is fully standalone.

## Diagnostics

- Per-instance log: `%TEMP%\mbhook_<PID>.log`
- Debug flags — create an empty file in `%TEMP%` before launching:
  - `mbhook_norename` — disable mutex renaming (observe original behavior)
  - `mbhook_noshare` — disable share-mode forcing

## Repository layout

```
src/
  version_proxy.cpp   proxy DLL source (hooks + logging)
  version.def         exported version.dll functions (17 forwards)
vendor/minhook/       MinHook 1.3.4 (MIT) — vendored
tests/
  test_multibox.py    automated 2-instance check (cleans up first!)
build.ps1             MinGW build script
```

Run the test:

```powershell
python tests\test_multibox.py
```

It kills any running Growtopia/GABB processes, spawns two instances, monitors them for 20 s
(no dialogs must appear) and dumps the proxy log. Set `GT_EXE` env var if your game path
differs from the default.

## Notes

- x64 only (matches the current game binary).
- The DLL is unsigned — add a Defender/AV exclusion for the game folder if it gets flagged.
- All hooks are installed once at process start; there is **no network activity** of any kind.
- Not affiliated with Ubisoft or Growtopia. Use at your own risk.

## License

[MIT](LICENSE) — including vendored MinHook (MIT, see `vendor/minhook/LICENSE.txt`).
