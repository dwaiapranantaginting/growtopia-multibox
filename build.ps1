# build version.dll (x64) - MinGW-w64 + MinHook (vendored)
# pemakaian: powershell -ExecutionPolicy Bypass -File build.ps1
$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot
if (-not $Root) { $Root = (Get-Location).Path }
$MH = Join-Path $Root 'vendor\minhook'

# pilih compiler: lokasi MinGW dulu, lalu PATH - tapi WAJIB bisa preprocess windows.h
# (PATH sering ketiban gcc lain, misal Free Pascal, yang nggak punya windows.h)
function Find-Compiler([string]$name) {
    $known = @('D:\mingw64\bin', (Join-Path $env:SystemDrive 'mingw64\bin'), "$env:LOCALAPPDATA\mingw64\bin")
    $cands = @()
    foreach ($k in $known) { $p = Join-Path $k $name; if (Test-Path $p) { $cands += $p } }
    $c = Get-Command $name -ErrorAction SilentlyContinue
    if ($c) { $cands += $c.Source }
    foreach ($p in $cands) {
        '#include <windows.h>' | & $p -E -x c - -o NUL 2>$null | Out-Null
        if ($LASTEXITCODE -eq 0) { return $p }
    }
    throw "$name (MinGW-w64 dengan windows.h) tidak ditemukan - install MinGW-w64 x64"
}
$GCC = Find-Compiler 'gcc.exe'
$GXX = Find-Compiler 'g++.exe'
Write-Host "gcc: $GCC"
Write-Host "g++: $GXX"
Set-Location $Root

Write-Host "== compile MinHook (C) =="
$mhSrc = Join-Path $MH 'src'
$mhInc = Join-Path $MH 'include'
& $GCC -O2 -c "$mhSrc\hook.c"       -I"$mhInc" -I"$mhSrc" -o hook.o
if ($LASTEXITCODE -ne 0) { throw "hook.c gagal" }
& $GCC -O2 -c "$mhSrc\buffer.c"     -I"$mhInc" -I"$mhSrc" -o buffer.o
if ($LASTEXITCODE -ne 0) { throw "buffer.c gagal" }
& $GCC -O2 -c "$mhSrc\trampoline.c" -I"$mhInc" -I"$mhSrc" -o trampoline.o
if ($LASTEXITCODE -ne 0) { throw "trampoline.c gagal" }
& $GCC -O2 -c "$mhSrc\hde\hde64.c"  -I"$mhSrc\hde" -o hde64.o
if ($LASTEXITCODE -ne 0) { throw "hde64.c gagal" }

Write-Host "== link proxy DLL (x64) =="
& $GXX -O2 -shared -o version.dll (Join-Path $Root 'src\version_proxy.cpp') `
    hook.o buffer.o trampoline.o hde64.o `
    -I"$mhInc" -static -static-libgcc -static-libstdc++ (Join-Path $Root 'src\version.def') -luser32
if ($LASTEXITCODE -ne 0) { throw "link gagal" }

Write-Host "== hasil =="
Get-Item version.dll | Select-Object Name, Length

# verifikasi optional (butuh python + pefile)
$py = Get-Command python.exe -ErrorAction SilentlyContinue
$ok = $false
if ($py) {
    & python -c "import pefile" 2>$null
    if ($LASTEXITCODE -eq 0) { $ok = $true }
}
if ($ok) {
    $tmp = Join-Path $env:TEMP ('mbverify_' + [guid]::NewGuid().ToString('N') + '.py')
    $code = @'
import sys, pefile
root = sys.argv[1]
pe = pefile.PE(root + r"\version.dll")
print("machine=0x%04x (x64=0x8664)" % pe.FILE_HEADER.Machine)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
print("imports:")
for e in pe.DIRECTORY_ENTRY_IMPORT:
    print("  ", e.dll.decode())
pe2 = pefile.PE(root + r"\version.dll")
pe2.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
syms = [s.name.decode() for s in pe2.DIRECTORY_ENTRY_EXPORT.symbols if s.name]
print("exports=%d:" % len(syms), syms[:6], "...")
'@
    Set-Content -Path $tmp -Value $code -Encoding ASCII
    & python $tmp $Root
    Remove-Item $tmp -Force
} else {
    Write-Host "(python/pefile nggak ada - verifikasi dilewati)"
}
