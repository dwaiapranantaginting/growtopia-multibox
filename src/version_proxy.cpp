// version.dll proxy v2 — Growtopia multibox fix + diagnostik
// fitur: share-forcing (log.txt/data), rename mutex unik per-PID (bisa dimatikan via flag),
//        log per-PID, backtrace pemanggil MessageBox, hook log-only OpenMutex/CreateEvent/Nt*
#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>
#include "MinHook.h"

// ================= real version.dll forwarding =================
static HMODULE g_real = NULL;

typedef BOOL  (WINAPI *fn_GVIF_A)(LPCSTR, DWORD, DWORD, LPVOID);
typedef BOOL  (WINAPI *fn_GVIF_W)(LPCWSTR, DWORD, DWORD, LPVOID);
typedef DWORD (WINAPI *fn_GVIFS_A)(LPCSTR, LPDWORD);
typedef DWORD (WINAPI *fn_GVIFS_W)(LPCWSTR, LPDWORD);
typedef BOOL  (WINAPI *fn_GVIFEX_A)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
typedef BOOL  (WINAPI *fn_GVIFEX_W)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
typedef DWORD (WINAPI *fn_GVIFSEX_A)(DWORD, LPCSTR, LPDWORD);
typedef DWORD (WINAPI *fn_GVIFSEX_W)(DWORD, LPCWSTR, LPDWORD);
typedef DWORD (WINAPI *fn_GVIFBH)(DWORD, HANDLE, DWORD, LPVOID);
typedef DWORD (WINAPI *fn_VFDF_A)(DWORD, LPSTR, LPSTR, LPSTR, LPSTR, PUINT, LPSTR, PUINT);
typedef DWORD (WINAPI *fn_VFDF_W)(DWORD, LPWSTR, LPWSTR, LPWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
typedef DWORD (WINAPI *fn_VIF_A)(DWORD, LPSTR, LPSTR, LPSTR, LPSTR, LPSTR, LPSTR, PUINT);
typedef DWORD (WINAPI *fn_VIF_W)(DWORD, LPWSTR, LPWSTR, LPWSTR, LPWSTR, LPWSTR, LPWSTR, PUINT);
typedef DWORD (WINAPI *fn_VLN_A)(DWORD, LPSTR, DWORD);
typedef DWORD (WINAPI *fn_VLN_W)(DWORD, LPWSTR, DWORD);
typedef BOOL  (WINAPI *fn_VQV_A)(LPCVOID, LPCSTR, LPVOID *, PUINT);
typedef BOOL  (WINAPI *fn_VQV_W)(LPCVOID, LPCWSTR, LPVOID *, PUINT);

static fn_GVIF_A p_GVIF_A;   static fn_GVIF_W p_GVIF_W;
static fn_GVIFS_A p_GVIFS_A; static fn_GVIFS_W p_GVIFS_W;
static fn_GVIFEX_A p_GVIFEX_A; static fn_GVIFEX_W p_GVIFEX_W;
static fn_GVIFSEX_A p_GVIFSEX_A; static fn_GVIFSEX_W p_GVIFSEX_W;
static fn_GVIFBH p_GVIFBH;
static fn_VFDF_A p_VFDF_A;   static fn_VFDF_W p_VFDF_W;
static fn_VIF_A p_VIF_A;     static fn_VIF_W p_VIF_W;
static fn_VLN_A p_VLN_A;     static fn_VLN_W p_VLN_W;
static fn_VQV_A p_VQV_A;     static fn_VQV_W p_VQV_W;

#define FWD(fn) p_##fn = (decltype(p_##fn))GetProcAddress(g_real, #fn)

extern "C" {
BOOL  WINAPI GetFileVersionInfoA(LPCSTR a, DWORD b, DWORD c, LPVOID d)             { return p_GVIF_A ? p_GVIF_A(a,b,c,d) : FALSE; }
BOOL  WINAPI GetFileVersionInfoW(LPCWSTR a, DWORD b, DWORD c, LPVOID d)            { return p_GVIF_W ? p_GVIF_W(a,b,c,d) : FALSE; }
DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR a, LPDWORD b)                          { return p_GVIFS_A ? p_GVIFS_A(a,b) : 0; }
DWORD WINAPI GetFileVersionInfoSizeW(LPCWSTR a, LPDWORD b)                         { return p_GVIFS_W ? p_GVIFS_W(a,b) : 0; }
BOOL  WINAPI GetFileVersionInfoExA(DWORD f, LPCSTR a, DWORD b, DWORD c, LPVOID d)  { return p_GVIFEX_A ? p_GVIFEX_A(f,a,b,c,d) : FALSE; }
BOOL  WINAPI GetFileVersionInfoExW(DWORD f, LPCWSTR a, DWORD b, DWORD c, LPVOID d) { return p_GVIFEX_W ? p_GVIFEX_W(f,a,b,c,d) : FALSE; }
DWORD WINAPI GetFileVersionInfoSizeExA(DWORD f, LPCSTR a, LPDWORD b)               { return p_GVIFSEX_A ? p_GVIFSEX_A(f,a,b) : 0; }
DWORD WINAPI GetFileVersionInfoSizeExW(DWORD f, LPCWSTR a, LPDWORD b)              { return p_GVIFSEX_W ? p_GVIFSEX_W(f,a,b) : 0; }
DWORD WINAPI GetFileVersionInfoByHandle(DWORD f, HANDLE h, DWORD l, LPVOID d)      { return p_GVIFBH ? p_GVIFBH(f,h,l,d) : 0; }
DWORD WINAPI VerFindFileA(DWORD t, LPSTR n, LPSTR w, LPSTR ap, LPSTR c, PUINT cl, LPSTR dst, PUINT dl) { return p_VFDF_A ? p_VFDF_A(t,n,w,ap,c,cl,dst,dl) : 0; }
DWORD WINAPI VerFindFileW(DWORD t, LPWSTR n, LPWSTR w, LPWSTR ap, LPWSTR c, PUINT cl, LPWSTR dst, PUINT dl) { return p_VFDF_W ? p_VFDF_W(t,n,w,ap,c,cl,dst,dl) : 0; }
DWORD WINAPI VerInstallFileA(DWORD t, LPSTR s, LPSTR d, LPSTR sd, LPSTR dd, LPSTR cd, LPSTR td, PUINT tl) { return p_VIF_A ? p_VIF_A(t,s,d,sd,dd,cd,td,tl) : 0; }
DWORD WINAPI VerInstallFileW(DWORD t, LPWSTR s, LPWSTR d, LPWSTR sd, LPWSTR dd, LPWSTR cd, LPWSTR td, PUINT tl) { return p_VIF_W ? p_VIF_W(t,s,d,sd,dd,cd,td,tl) : 0; }
DWORD WINAPI VerLanguageNameA(DWORD l, LPSTR b, DWORD c)                           { return p_VLN_A ? p_VLN_A(l,b,c) : 0; }
DWORD WINAPI VerLanguageNameW(DWORD l, LPWSTR b, DWORD c)                          { return p_VLN_W ? p_VLN_W(l,b,c) : 0; }
BOOL  WINAPI VerQueryValueA(LPCVOID p, LPCSTR s, LPVOID *b, PUINT l)               { return p_VQV_A ? p_VQV_A(p,s,b,l) : FALSE; }
BOOL  WINAPI VerQueryValueW(LPCVOID p, LPCWSTR s, LPVOID *b, PUINT l)              { return p_VQV_W ? p_VQV_W(p,s,b,l) : FALSE; }
}

// ================= per-PID log =================
static HANDLE g_log = INVALID_HANDLE_VALUE;
static LONG   g_logLines = 0;
static CRITICAL_SECTION g_cs;
static DWORD  g_pid = 0;
static bool   g_rename = true;   // false kalau ada flag %TEMP%\mbhook_norename

static void logf(const char* fmt, ...) {
    if (g_log == INVALID_HANDLE_VALUE) return;
    if (InterlockedIncrement(&g_logLines) > 600) return;
    char buf[700];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n > (int)sizeof(buf) - 2) n = (int)sizeof(buf) - 2;
    buf[n] = '\n';
    DWORD w; EnterCriticalSection(&g_cs);
    WriteFile(g_log, buf, (DWORD)(n + 1), &w, NULL);
    LeaveCriticalSection(&g_cs);
}

// ================= predicates =================
static bool ci_contains_a(const char* hay, const char* needle) {
    if (!hay || !needle) return false;
    size_t nl = strlen(needle);
    for (const char* p = hay; *p; ++p) {
        size_t i = 0;
        while (i < nl && p[i]) {
            char a = p[i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a += 32;
            if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) break;
            ++i;
        }
        if (i == nl) return true;
    }
    return false;
}
static bool ci_contains_w(const wchar_t* hay, size_t hlen, const wchar_t* needle) {
    if (!hay || !needle) return false;
    size_t nl = 0; while (needle[nl]) ++nl;
    if (hlen == (size_t)-1) hlen = wcslen(hay);
    for (size_t i = 0; i + nl <= hlen; ++i) {
        size_t j = 0;
        while (j < nl) {
            wchar_t a = hay[i + j], b = needle[j];
            if (a >= L'A' && a <= L'Z') a += 32;
            if (b >= L'A' && b <= L'Z') b += 32;
            if (a != b) break;
            ++j;
        }
        if (j == nl) return true;
    }
    return false;
}
// untuk LOGGING: longgar (apa pun yang menyebut growtopia / log.txt / .lock)
static bool log_watched_w(const wchar_t* p, size_t len) {
    return ci_contains_w(p, len, L"growtopia") || ci_contains_w(p, len, L"log.txt")
        || ci_contains_w(p, len, L".lock");
}
static bool log_watched_a(const char* p) {
    return ci_contains_a(p, "growtopia") || ci_contains_a(p, "log.txt") || ci_contains_a(p, ".lock");
}
// untuk MUTASI share: konservatif
static bool should_share_w(const wchar_t* p, size_t len) {
    return ci_contains_w(p, len, L"log.txt") || ci_contains_w(p, len, L"\\growtopia\\");
}
static bool should_share_a(const char* p) {
    return ci_contains_a(p, "log.txt") || ci_contains_a(p, "\\growtopia\\");
}

// ================= mutex suffix =================
static thread_local char    tbufA[768];
static thread_local wchar_t tbufW[768];

static const char* uniq_a(const char* n) {
    if (!g_rename || !n || !*n) return n;
    char sfx[32]; wsprintfA(sfx, "_mb%u", g_pid);
    if (strstr(n, sfx)) return n;
    size_t len = strlen(n), sl = strlen(sfx);
    if (len + sl + 1 > sizeof(tbufA)) return n;
    memcpy(tbufA, n, len); memcpy(tbufA + len, sfx, sl + 1);
    return tbufA;
}
static const wchar_t* uniq_w(const wchar_t* n) {
    if (!g_rename || !n || !*n) return n;
    wchar_t sfx[32]; wsprintfW(sfx, L"_mb%u", g_pid);
    if (wcsstr(n, sfx)) return n;
    size_t len = wcslen(n), sl = wcslen(sfx);
    if (len + sl + 1 > sizeof(tbufW) / sizeof(wchar_t)) return n;
    memcpy(tbufW, n, len * sizeof(wchar_t));
    memcpy(tbufW + len, sfx, (sl + 1) * sizeof(wchar_t));
    return tbufW;
}

// ================= backtrace =================
static void log_backtrace(const char* tag) {
    void* stack[24];
    USHORT n = CaptureStackBackTrace(3, 24, stack, NULL);
    char line[1500]; int pos = 0;
    pos += snprintf(line + pos, sizeof(line) - pos, "[bt %s] frames=%u:", tag, n);
    for (USHORT i = 0; i < n && pos < 1300; ++i) {
        HMODULE hm = NULL;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)stack[i], &hm);
        if (hm) {
            wchar_t mp[MAX_PATH]; mp[0] = 0;
            GetModuleFileNameW(hm, mp, MAX_PATH);
            const wchar_t* base = mp;
            for (const wchar_t* q = mp; *q; ++q) if (*q == L'\\' || *q == L'/') base = q + 1;
            char bname[80]; int k = 0;
            for (; base[k] && k < 79 && base[k] < 128; ++k) bname[k] = (char)base[k];
            bname[k] = 0;
            pos += snprintf(line + pos, sizeof(line) - pos, " %s+%p", bname,
                            (void*)((ULONG_PTR)stack[i] - (ULONG_PTR)hm));
        } else {
            pos += snprintf(line + pos, sizeof(line) - pos, " %p", stack[i]);
        }
    }
    logf("%s", line);
}

// ================= Win32 file detours =================
typedef HANDLE (WINAPI *t_CFW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *t_CFA)(LPCSTR,  DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *t_CF2W)(LPCWSTR, DWORD, DWORD, DWORD, PVOID);
typedef HANDLE (WINAPI *t_CMW)(LPSECURITY_ATTRIBUTES, BOOL, LPCWSTR);
typedef HANDLE (WINAPI *t_OMW)(DWORD, BOOL, LPCWSTR);
typedef HANDLE (WINAPI *t_OMA)(DWORD, BOOL, LPCSTR);
typedef HANDLE (WINAPI *t_CMA)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
typedef HANDLE (WINAPI *t_CMXW)(LPSECURITY_ATTRIBUTES, DWORD, LPCWSTR, DWORD);
typedef HANDLE (WINAPI *t_CMXA)(LPSECURITY_ATTRIBUTES, DWORD, LPCSTR, DWORD);

static t_CFW o_CFW;  static t_CFA o_CFA;  static t_CF2W o_CF2W;
static t_CMW o_CMW;  static t_CMA o_CMA;
static t_CMXW o_CMXW; static t_CMXA o_CMXA;
static t_OMW o_OMW; static t_OMA o_OMA;
static LONG  nFileLog = 0;
static bool  g_share = true;   // false kalau ada flag %TEMP%\mbhook_noshare

// ---- mutex singleton "Growtopia" (check already-running) ----
// logika game: OpenMutex("Growtopia") [deteksi] -> CreateMutex("Growtopia") -> OpenMutex("Growtopia") [verifikasi]
// instance 1: deteksi gagal (bagus), create harus nama ASLI, verifikasi harus SUKSES
// instance 2: deteksi harus dipaksa gagal, create harus rename (hindari ERROR_ALREADY_EXISTS), verifikasi buka nama milik sendiri
static bool g_gt_created = false;
static char    g_gtA[96] = "";
static wchar_t g_gtW[96] = L"";

static bool gt_is(const char* n)      { return n && _stricmp(n, "Growtopia") == 0; }
static bool gt_is(const wchar_t* n)   { return n && _wcsicmp(n, L"Growtopia") == 0; }

// probe apakah mutex "Growtopia" asli sudah ada (dibuat proses lain)?
// PENTING: harus lewat trampoline NT asli — jangan lewat OpenMutex (bisa kena detour sendiri yang dipaksa gagal)
static bool nt_gt_exists(const wchar_t* buf, size_t nch);
static bool gt_exists_A(void) { return nt_gt_exists(L"Growtopia", 9); }
static bool gt_exists_W(void) { return nt_gt_exists(L"Growtopia", 9); }
static void gt_set_own(const char* n) {
    int i = 0; for (; n[i] && i < 95; ++i) g_gtA[i] = n[i];
    g_gtA[i] = 0;
    for (i = 0; g_gtA[i] && i < 95; ++i) g_gtW[i] = (wchar_t)(unsigned char)g_gtA[i];
    g_gtW[i] = 0;
}

#define FORCE_SHARE(s) do { \
    if (((s) & (FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE)) != (FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE)) \
        (s) |= FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE; } while (0)

static void watch_file(const wchar_t* n, DWORD acc, DWORD share) {
    if (n && log_watched_w(n, (size_t)-1) && InterlockedIncrement(&nFileLog) <= 120)
        logf("[fileW] acc=0x%X share=0x%X -> %ls", acc, share, n);
}
static void watch_file_a(const char* n, DWORD acc, DWORD share) {
    if (n && log_watched_a(n) && InterlockedIncrement(&nFileLog) <= 120)
        logf("[fileA] acc=0x%X share=0x%X -> %s", acc, share, n);
}

static HANDLE WINAPI h_CreateFileW(LPCWSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t) {
    watch_file(n, a, s);
    if (g_share && n && should_share_w(n, (size_t)-1)) FORCE_SHARE(s);
    return o_CFW(n, a, s, sa, d, f, t);
}
static HANDLE WINAPI h_CreateFileA(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t) {
    watch_file_a(n, a, s);
    if (g_share && n && should_share_a(n)) FORCE_SHARE(s);
    return o_CFA(n, a, s, sa, d, f, t);
}
static HANDLE WINAPI h_CreateFile2W(LPCWSTR n, DWORD a, DWORD s, DWORD d, PVOID p) {
    watch_file(n, a, s);
    if (g_share && n && should_share_w(n, (size_t)-1)) FORCE_SHARE(s);
    return o_CF2W(n, a, s, d, p);
}
static HANDLE WINAPI h_CreateMutexW(LPSECURITY_ATTRIBUTES sa, BOOL own, LPCWSTR n) {
    if (n && *n) logf("[mutexW] %ls", n);
    if (gt_is(n)) {
        if (!gt_exists_W()) {
            // instance PERTAMA: buat dengan nama asli supaya verifikasi game berhasil
            g_gt_created = true; gt_set_own("Growtopia");
            logf("[mutexW] instance PERTAMA -> nama asli");
            return o_CMW(sa, own, n);
        }
        // instance berikutnya: rename supaya tidak kena ERROR_ALREADY_EXISTS
        wchar_t nm[96]; int i = 0;
        for (; n[i] && i < 60; ++i) nm[i] = n[i];
        nm[i] = 0;
        wchar_t sfx[32]; wsprintfW(sfx, L"_mb%u", g_pid);
        wcscat(nm, sfx);
        g_gt_created = true; gt_set_own("Growtopia"); // g_gtW perlu versi rename:
        int j = 0; for (; nm[j] && j < 95; ++j) g_gtW[j] = nm[j];
        g_gtW[j] = 0;
        for (j = 0; nm[j] && j < 95; ++j) g_gtA[j] = (char)nm[j];
        g_gtA[j] = 0;
        logf("[mutexW] instance BERIKUTNYA -> '%ls'", nm);
        return o_CMW(sa, own, nm);
    }
    return o_CMW(sa, own, uniq_w(n));
}
static HANDLE WINAPI h_CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL own, LPCSTR n) {
    if (n && *n) logf("[mutexA] %s", n);
    if (gt_is(n)) {
        if (!gt_exists_A()) {
            g_gt_created = true; gt_set_own("Growtopia");
            logf("[mutexA] instance PERTAMA -> nama asli");
            return o_CMA(sa, own, n);
        }
        char nm[96]; int i = 0;
        for (; n[i] && i < 60; ++i) nm[i] = n[i];
        nm[i] = 0;
        char sfx[32]; wsprintfA(sfx, "_mb%u", g_pid);
        strcat(nm, sfx);
        g_gt_created = true;
        int j = 0; for (; nm[j] && j < 95; ++j) g_gtA[j] = nm[j];
        g_gtA[j] = 0;
        for (j = 0; nm[j] && j < 95; ++j) g_gtW[j] = (wchar_t)(unsigned char)nm[j];
        g_gtW[j] = 0;
        logf("[mutexA] instance BERIKUTNYA -> '%s'", nm);
        return o_CMA(sa, own, nm);
    }
    return o_CMA(sa, own, uniq_a(n));
}
static HANDLE WINAPI h_CreateMutexExW(LPSECURITY_ATTRIBUTES sa, DWORD fl, LPCWSTR n, DWORD acc) {
    if (n && *n) logf("[mutexExW] %ls", n);
    return o_CMXW(sa, fl, uniq_w(n), acc);
}
static HANDLE WINAPI h_CreateMutexExA(LPSECURITY_ATTRIBUTES sa, DWORD fl, LPCSTR n, DWORD acc) {
    if (n && *n) logf("[mutexExA] %s", n);
    return o_CMXA(sa, fl, uniq_a(n), acc);
}

// ================= log-only detours (observasi) =================
typedef HANDLE (WINAPI *t_CEVW)(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCWSTR);
typedef HANDLE (WINAPI *t_CEVA)(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCSTR);
typedef HANDLE (WINAPI *t_OEVW)(DWORD, BOOL, LPCWSTR);
typedef HANDLE (WINAPI *t_OEVA)(DWORD, BOOL, LPCSTR);
static t_CEVW o_CEVW; static t_CEVA o_CEVA;
static t_OEVW o_OEVW; static t_OEVA o_OEVA;

static HANDLE WINAPI h_OpenMutexW(DWORD a, BOOL inh, LPCWSTR n) {
    if (n && *n) logf("[openMutexW] %ls", n);
    if (gt_is(n)) {
        if (!g_gt_created) {
            // deteksi sebelum create: sembunyikan instance lain (return "tidak ada")
            logf("[openWatchW] dipaksa GAGAL (sembunyikan instance lain)");
            SetLastError(ERROR_FILE_NOT_FOUND);
            return NULL;
        }
        // verifikasi sesudah create: buka nama milik kita sendiri
        logf("[openWatchW] -> buka milik sendiri '%ls'", g_gtW);
        return o_OMW(a, inh, g_gtW);
    }
    return o_OMW(a, inh, n);
}
static HANDLE WINAPI h_OpenMutexA(DWORD a, BOOL inh, LPCSTR n) {
    if (n && *n) logf("[openMutexA] %s", n);
    if (gt_is(n)) {
        if (!g_gt_created) {
            logf("[openWatchA] dipaksa GAGAL (sembunyikan instance lain)");
            SetLastError(ERROR_FILE_NOT_FOUND);
            return NULL;
        }
        logf("[openWatchA] -> buka milik sendiri '%s'", g_gtA);
        return o_OMA(a, inh, g_gtA);
    }
    return o_OMA(a, inh, n);
}
static HANDLE WINAPI h_CreateEventW(LPSECURITY_ATTRIBUTES sa, BOOL man, BOOL init, LPCWSTR n) {
    if (n && *n) logf("[eventW] %ls", n);
    return o_CEVW(sa, man, init, n);
}
static HANDLE WINAPI h_CreateEventA(LPSECURITY_ATTRIBUTES sa, BOOL man, BOOL init, LPCSTR n) {
    if (n && *n) logf("[eventA] %s", n);
    return o_CEVA(sa, man, init, n);
}
static HANDLE WINAPI h_OpenEventW(DWORD a, BOOL inh, LPCWSTR n) {
    if (n && *n) logf("[openEventW] %ls", n);
    return o_OEVW(a, inh, n);
}
static HANDLE WINAPI h_OpenEventA(DWORD a, BOOL inh, LPCSTR n) {
    if (n && *n) logf("[openEventA] %s", n);
    return o_OEVA(a, inh, n);
}

// ================= NT detours =================
typedef LONG (NTAPI *t_NtCreateFile)(PHANDLE, ACCESS_MASK, PVOID, PVOID, PLARGE_INTEGER,
                                     ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *t_NtCreateMutant)(PHANDLE, ACCESS_MASK, PVOID, ULONG);
typedef LONG (NTAPI *t_NtOpenMutant)(PHANDLE, ACCESS_MASK, PVOID);
typedef LONG (NTAPI *t_NtCreateEvent)(PHANDLE, ACCESS_MASK, PVOID, ULONG, ULONG);
typedef LONG (NTAPI *t_NtOpenEvent)(PHANDLE, ACCESS_MASK, PVOID);
static t_NtCreateFile o_NtCreateFile;
static t_NtCreateMutant o_NtCreateMutant;
static t_NtOpenMutant o_NtOpenMutant;
static t_NtCreateEvent o_NtCreateEvent;
static t_NtOpenEvent o_NtOpenEvent;

struct OA_X { ULONG Length; PVOID RootDirectory; PVOID ObjectName; ULONG Attributes; PVOID SD; PVOID Store; };
struct US_X { USHORT Length; USHORT MaximumLength; PWSTR Buffer; };

static void oa_to_str(PVOID oa, char* out, int cap) {
    out[0] = 0;
    if (!oa) return;
    OA_X* a = (OA_X*)oa;
    US_X* u = (US_X*)a->ObjectName;
    if (!u || !u->Buffer || !u->Length) return;
    int i = 0;
    for (; i < cap - 1 && i * 2 < u->Length && u->Buffer[i]; ++i)
        out[i] = (u->Buffer[i] < 128) ? (char)u->Buffer[i] : '?';
    out[i] = 0;
}

static LONG NTAPI h_NtCreateFile(PHANDLE fh, ACCESS_MASK acc, PVOID oa, PVOID iosb, PLARGE_INTEGER asz,
                                 ULONG fa, ULONG share, ULONG disp, ULONG opts, PVOID ea, ULONG ealen) {
    if (oa) {
        OA_X* a = (OA_X*)oa; US_X* u = (US_X*)a->ObjectName;
        if (u && u->Buffer && u->Length && log_watched_w(u->Buffer, u->Length / sizeof(wchar_t))
            && InterlockedIncrement(&nFileLog) <= 120) {
            char tmp[300]; oa_to_str(oa, tmp, sizeof(tmp));
            logf("[ntfile] acc=0x%X share=0x%X disp=%u -> %s", acc, share, disp, tmp);
        }
        if (u && u->Buffer && u->Length && should_share_w(u->Buffer, u->Length / sizeof(wchar_t)))
            FORCE_SHARE(share);
    }
    return o_NtCreateFile(fh, acc, oa, iosb, asz, fa, share, disp, opts, ea, ealen);
}

static thread_local wchar_t tnt[768];

// probe apakah mutant "Growtopia" asli sudah ada — pakai trampoline NtOpenMutant asli
static bool nt_gt_exists(const wchar_t* buf, size_t nch) {
    if (!o_NtOpenMutant || nch == 0 || nch > 200) return false;
    wchar_t tmp[201];
    memcpy(tmp, buf, nch * sizeof(wchar_t));
    tmp[nch] = 0;
    US_X u; u.Length = (USHORT)(nch * 2); u.MaximumLength = (USHORT)((nch + 1) * 2); u.Buffer = tmp;
    OA_X oa; memset(&oa, 0, sizeof(oa));
    oa.Length = sizeof(OA_X); oa.ObjectName = &u; oa.Attributes = 0x40; // OBJ_CASE_INSENSITIVE
    HANDLE h = NULL;
    LONG st = o_NtOpenMutant(&h, 0x00100000 /*SYNCHRONIZE*/, &oa);
    if (st == 0 && h) { CloseHandle(h); return true; }
    return false;
}

static LONG NTAPI h_NtCreateMutant(PHANDLE mh, ACCESS_MASK acc, PVOID oa, ULONG owner) {
    char nm[300]; oa_to_str(oa, nm, sizeof(nm));
    if (nm[0]) logf("[ntmutant] %s", nm);
    if (g_rename && oa) {
        OA_X* a = (OA_X*)oa;
        US_X* u = (US_X*)a->ObjectName;
        if (u && u->Buffer && u->Length) {
            size_t nch = u->Length / sizeof(wchar_t);
            // mutex singleton "Growtopia": jangan rename kalau belum ada (instance 1 harus bikin nama asli)
            bool is_gt = (nch == 9);
            if (is_gt) {
                for (size_t i = 0; i < 9; ++i) {
                    wchar_t c = u->Buffer[i];
                    if (c >= L'A' && c <= L'Z') c += 32;
                    if (c != L"growtopia"[i]) { is_gt = false; break; }
                }
            }
            if (is_gt) {
                if (!nt_gt_exists(u->Buffer, nch)) {
                    logf("[ntmutant] Growtopia belum ada -> bikin nama asli");
                    return o_NtCreateMutant(mh, acc, oa, owner);
                }
                logf("[ntmutant] Growtopia sudah ada (instance lain) -> rename");
            }
            wchar_t sfx[32]; wsprintfW(sfx, L"_mb%u", g_pid);
            bool has = false;
            for (size_t i = 0; i + 3 <= nch; ++i)
                if (u->Buffer[i]==L'_' && u->Buffer[i+1]==L'm' && u->Buffer[i+2]==L'b') { has = true; break; }
            if (!has && nch + wcslen(sfx) + 1 < sizeof(tnt)/sizeof(wchar_t)) {
                memcpy(tnt, u->Buffer, nch * sizeof(wchar_t));
                wcscpy(tnt + nch, sfx);
                US_X nu = { (USHORT)((nch + wcslen(sfx)) * sizeof(wchar_t)), (USHORT)sizeof(tnt), tnt };
                OA_X na = *a; na.ObjectName = &nu;
                return o_NtCreateMutant(mh, acc, &na, owner);
            }
        }
    }
    return o_NtCreateMutant(mh, acc, oa, owner);
}

static LONG NTAPI h_NtOpenMutant(PHANDLE mh, ACCESS_MASK acc, PVOID oa) {
    char nm[300]; oa_to_str(oa, nm, sizeof(nm));
    if (nm[0]) logf("[ntOpenMutant] %s", nm);
    if (g_rename && oa) {
        OA_X* a = (OA_X*)oa;
        US_X* u = (US_X*)a->ObjectName;
        if (u && u->Buffer && u->Length) {
            size_t nch = u->Length / sizeof(wchar_t);
            bool is_gt = (nch == 9);
            if (is_gt) {
                for (size_t i = 0; i < 9; ++i) {
                    wchar_t c = u->Buffer[i];
                    if (c >= L'A' && c <= L'Z') c += 32;
                    if (c != L"growtopia"[i]) { is_gt = false; break; }
                }
            }
            if (is_gt) {
                if (!g_gt_created) {
                    // deteksi sebelum create: sembunyikan instance lain
                    logf("[ntOpenMutant] Growtopia dipaksa TIDAK ADA");
                    return (LONG)0xC0000034; // STATUS_OBJECT_NAME_NOT_FOUND
                }
                // sesudah create: arahkan ke nama milik kita sendiri
                if (g_gtW[0]) {
                    wchar_t buf[96];
                    int i = 0; for (; g_gtW[i] && i < 95; ++i) buf[i] = g_gtW[i];
                    buf[i] = 0;
                    US_X nu; nu.Length = (USHORT)(i * 2); nu.MaximumLength = (USHORT)((i + 1) * 2); nu.Buffer = buf;
                    OA_X na = *a; na.ObjectName = &nu;
                    logf("[ntOpenMutant] redirect -> '%ls'", g_gtW);
                    return o_NtOpenMutant(mh, acc, &na);
                }
            }
        }
    }
    return o_NtOpenMutant(mh, acc, oa);
}
static LONG NTAPI h_NtCreateEvent(PHANDLE eh, ACCESS_MASK acc, PVOID oa, ULONG type, ULONG state) {
    char nm[300]; oa_to_str(oa, nm, sizeof(nm));
    if (nm[0]) logf("[ntCreateEvent] %s", nm);
    return o_NtCreateEvent(eh, acc, oa, type, state);
}
static LONG NTAPI h_NtOpenEvent(PHANDLE eh, ACCESS_MASK acc, PVOID oa) {
    char nm[300]; oa_to_str(oa, nm, sizeof(nm));
    if (nm[0]) logf("[ntOpenEvent] %s", nm);
    return o_NtOpenEvent(eh, acc, oa);
}

// ================= MessageBox detours (siapa yang memunculkan dialog) =================
typedef int (WINAPI *t_MB)(HWND, LPCWSTR, LPCWSTR, UINT);
typedef int (WINAPI *t_MBA)(HWND, LPCSTR, LPCSTR, UINT);
static t_MB o_MB; static t_MBA o_MBA;

static int WINAPI h_MessageBoxW(HWND h, LPCWSTR txt, LPCWSTR cap, UINT ty) {
    char t[200], c[120];
    int i = 0; if (txt) for (; txt[i] && i < 199 && txt[i] < 128; ++i) t[i] = (char)txt[i]; t[i] = 0;
    i = 0; if (cap) for (; cap[i] && i < 119 && cap[i] < 128; ++i) c[i] = (char)cap[i]; c[i] = 0;
    logf("[MBW] cap='%s' txt='%s'", c, t);
    log_backtrace("MBW");
    return o_MB(h, txt, cap, ty);
}
static int WINAPI h_MessageBoxA(HWND h, LPCSTR txt, LPCSTR cap, UINT ty) {
    logf("[MBA] cap='%s' txt='%s'", cap ? cap : "(null)", txt ? txt : "(null)");
    log_backtrace("MBA");
    return o_MBA(h, txt, cap, ty);
}

// ================= install =================
static void* resolve(const wchar_t* mod, const char* name) {
    HMODULE h = GetModuleHandleW(mod);
    if (!h) return NULL;
    return (void*)GetProcAddress(h, name);
}

static int g_installed = 0;

static void install2(const wchar_t* modA, const wchar_t* modB, const char* name, void* detour, void** orig) {
    void* p1 = resolve(modA, name);
    void* p2 = modB ? resolve(modB, name) : NULL;
    bool done = false;
    if (p1 && MH_CreateHook(p1, detour, orig) == MH_OK) { ++g_installed; done = true; }
    else logf("[install] skip %s @%s (%p)", name, modA, p1);
    if (p2 && p2 != p1) {
        if (MH_CreateHook(p2, detour, done ? NULL : orig) == MH_OK) { ++g_installed; done = true; }
    }
}

static void init_hooks() {
    InitializeCriticalSection(&g_cs);
    g_pid = GetCurrentProcessId();

    // log per-PID — BARIS PERTAMA, sebelum apa pun
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    wchar_t fn[64]; wsprintfW(fn, L"mbhook_%u.log", g_pid);
    wcscat(tmp, fn);
    g_log = CreateFileW(tmp, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    logf("=== DllMain ENTER pid=%u ===", g_pid);

    // flag norename
    wchar_t nfl[MAX_PATH]; GetTempPathW(MAX_PATH, nfl); wcscat(nfl, L"mbhook_norename");
    DWORD attr = GetFileAttributesW(nfl);
    g_rename = (attr == INVALID_FILE_ATTRIBUTES);
    logf("rename=%s", g_rename ? "ON" : "OFF(flag)");

    g_real = LoadLibraryW(L"C:\\Windows\\System32\\version.dll");
    if (!g_real) g_real = LoadLibraryW(L"version_real.dll");
    if (!g_real) { logf("FATAL: real version.dll gagal"); return; }
    FWD(GVIF_A); FWD(GVIF_W); FWD(GVIFS_A); FWD(GVIFS_W);
    FWD(GVIFEX_A); FWD(GVIFEX_W); FWD(GVIFSEX_A); FWD(GVIFSEX_W);
    FWD(GVIFBH); FWD(VFDF_A); FWD(VFDF_W); FWD(VIF_A); FWD(VIF_W);
    FWD(VLN_A); FWD(VLN_W); FWD(VQV_A); FWD(VQV_W);
    logf("real version.dll OK @ %p", g_real);

    if (MH_Initialize() != MH_OK) { logf("FATAL: MH_Initialize gagal"); return; }

    const wchar_t* KB = L"KernelBase.dll";
    const wchar_t* K32 = L"kernel32.dll";
    const wchar_t* NT = L"ntdll.dll";
    const wchar_t* U32 = L"user32.dll";

    install2(KB, K32, "CreateFileW",    (void*)h_CreateFileW,    (void**)&o_CFW);
    install2(KB, K32, "CreateFileA",    (void*)h_CreateFileA,    (void**)&o_CFA);
    install2(KB, K32, "CreateFile2W",   (void*)h_CreateFile2W,   (void**)&o_CF2W);
    install2(KB, K32, "CreateMutexW",   (void*)h_CreateMutexW,   (void**)&o_CMW);
    install2(KB, K32, "CreateMutexA",   (void*)h_CreateMutexA,   (void**)&o_CMA);
    install2(KB, K32, "CreateMutexExW", (void*)h_CreateMutexExW, (void**)&o_CMXW);
    install2(KB, K32, "CreateMutexExA", (void*)h_CreateMutexExA, (void**)&o_CMXA);
    install2(KB, K32, "OpenMutexW",     (void*)h_OpenMutexW,     (void**)&o_OMW);
    install2(KB, K32, "OpenMutexA",     (void*)h_OpenMutexA,     (void**)&o_OMA);
    install2(KB, K32, "CreateEventW",   (void*)h_CreateEventW,   (void**)&o_CEVW);
    install2(KB, K32, "CreateEventA",   (void*)h_CreateEventA,   (void**)&o_CEVA);
    install2(KB, K32, "OpenEventW",     (void*)h_OpenEventW,     (void**)&o_OEVW);
    install2(KB, K32, "OpenEventA",     (void*)h_OpenEventA,     (void**)&o_OEVA);
    install2(NT, NULL, "NtCreateFile",   (void*)h_NtCreateFile,   (void**)&o_NtCreateFile);
    install2(NT, NULL, "NtCreateMutant", (void*)h_NtCreateMutant, (void**)&o_NtCreateMutant);
    install2(NT, NULL, "NtOpenMutant",   (void*)h_NtOpenMutant,   (void**)&o_NtOpenMutant);
    install2(NT, NULL, "NtCreateEvent",  (void*)h_NtCreateEvent,  (void**)&o_NtCreateEvent);
    install2(NT, NULL, "NtOpenEvent",    (void*)h_NtOpenEvent,    (void**)&o_NtOpenEvent);
    install2(U32, NULL, "MessageBoxW",   (void*)h_MessageBoxW,    (void**)&o_MB);
    install2(U32, NULL, "MessageBoxA",   (void*)h_MessageBoxA,    (void**)&o_MBA);

    MH_STATUS st = MH_EnableHook(MH_ALL_HOOKS);
    logf("hooks terpasang: %d, enable=%d", g_installed, (int)st);
    logf("=== DllMain LEAVE ===");
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        init_hooks();
    }
    return TRUE;
}
