"""Uji multiboxing otomatis: spawn 2 instance, pantau 20 detik, cek dialog.

pemakaian:
    python tests\test_multibox.py

env opsional:
    GT_EXE  path Growtopia.exe (default: D:\gtpia\Growtopia\Growtopia.exe)

catatan: script ini MEMBERSIHKAN semua proses Growtopia/GABB di awal.
"""
import ctypes, ctypes.wintypes as wt, os, time, subprocess, sys

GT_EXE = os.environ.get('GT_EXE', r'D:\gtpia\Growtopia\Growtopia.exe')
u = ctypes.WinDLL('user32')
ENUM = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
BM_CLICK = 0x00F5
LOG = os.path.join(os.environ['TEMP'], 'mbhook.log')


def wtext(h):
    ln = u.GetWindowTextLengthW(h)
    b = ctypes.create_unicode_buffer(ln + 1)
    u.GetWindowTextW(h, b, ln + 1)
    return b.value


def wclass(h):
    b = ctypes.create_unicode_buffer(128)
    u.GetClassNameW(h, b, 128)
    return b.value


def procs():
    o = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq Growtopia.exe', '/NH'],
                       capture_output=True, text=True).stdout
    return [l.split()[1] for l in o.splitlines() if l.startswith('Growtopia')]


def dialogs():
    out = []
    def fd(h, _):
        if u.IsWindowVisible(h) and wclass(h) == '#32770':
            t = []
            def fc(ch, _): t.append(wtext(ch)); return True
            u.EnumChildWindows(h, ENUM(fc), 0)
            out.append((h, wtext(h), tuple(t)))
        return True
    u.EnumWindows(ENUM(fd), 0)
    return out


def wins():
    out = []
    def fw(h, _):
        if wclass(h) == 'AppClass':
            out.append((h, wtext(h), u.IsWindowVisible(h)))
        return True
    u.EnumWindows(ENUM(fw), 0)
    return out


def ok_all():
    n = 0
    for h, t, txt in dialogs():
        def fok(ch, _):
            nonlocal n
            if wtext(ch).strip().upper() == 'OK':
                u.SendMessageW(ch, BM_CLICK, 0, 0); n += 1
                return False
            return True
        u.EnumChildWindows(h, ENUM(fok), 0)
    return n


def snapshot(tag):
    print(f'  [{tag}] proses={procs()} window={[(t,v) for _,t,v in wins()]}')
    d = dialogs()
    if d: print(f'  [{tag}] DIALOG: {[x[2] for x in d]}')


if not os.path.exists(GT_EXE):
    print(f'GT_EXE nggak ketemu: {GT_EXE}'); sys.exit(1)

# ---- BERSIHKAN ----
for i in range(8):
    ok_all()
    for h, t, v in wins(): u.PostMessageW(h, 0x0010, 0, 0)
    subprocess.run(['taskkill', '/F', '/IM', 'Growtopia.exe'], capture_output=True)
    subprocess.run(['taskkill', '/F', '/IM', 'GABB.exe'], capture_output=True)
    time.sleep(1.2)
    if not procs(): break
if procs(): print('GAGAL bersih:', procs()); sys.exit(1)
print('BERSIH')

# ---- SPAWN 1 ----
print('\n>>> spawn instance 1')
subprocess.Popen([GT_EXE])
time.sleep(12)
snapshot('setelah 12s')
ok_all(); time.sleep(1)

# ---- SPAWN 2 ----
print('\n>>> spawn instance 2')
subprocess.Popen([GT_EXE])
time.sleep(12)
snapshot('setelah 12s')
n = ok_all()
print(f'  dialog di-OK: {n}'); time.sleep(2)

print('\n>>> pantau 20s (auto-OK)')
for i in range(20):
    time.sleep(1)
    pp = procs(); ww = wins(); dd = dialogs()
    line = f'[{i+1:2d}s] proses={len(pp)}{pp} window={[(t,v) for _,t,v in ww]}'
    if dd: line += f' DIALOG={[x[2] for x in dd]}'
    print(line, flush=True)
    if i < 5 and dd: ok_all()

print('\n=== HASIL ===')
snapshot('final')
ok = len(procs()) >= 2
print('DUA INSTANCE HIDUP:', ok)

# ---- LOG HOOK ----
print(f'\n=== {LOG} ===')
if os.path.exists(LOG):
    with open(LOG, 'r', errors='replace') as f:
        print(f.read())
else:
    print('LOG TIDAK ADA — proxy tidak ter-load!')

sys.exit(0 if ok else 1)
