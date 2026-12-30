/* A Windows x64 program that checks the functions added to DAISY for MCC. Built with zig, converted by DAISY, run. */
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <wincred.h>
#include <wincrypt.h>
#define COBJMACROS
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
static int bad, all;
static void ok(const char *n, int c) { all++; if (!c) bad++; printf("%s %s\n", c ? "ok  " : "FAIL", n); fflush(stdout); }
#define FN(dll, ret, name, ...) typedef ret (WINAPI *name##_t)(__VA_ARGS__); static name##_t p_##name; 
static void *sym(const char *d, const char *n) { HMODULE m = LoadLibraryA(d); void *p = m ? (void *)GetProcAddress(m, n) : 0; if (!p) printf("     missing %s!%s\n", d, n); return p; }

/* asynchronous reads */
static char rb[64]; static DWORD rerr = 99, rgot; static OVERLAPPED *rov; static int rcalls; static HANDLE g_h; static OVERLAPPED ov2;
static void CALLBACK rd2(DWORD e, DWORD n, OVERLAPPED *o) { rcalls++; }
static void CALLBACK rd(DWORD e, DWORD n, OVERLAPPED *o) { rerr = e; rgot = n; rov = o; rcalls++; if (rcalls == 1) { ov2.Offset = 0; ReadFileEx(g_h, rb + 32, 4, &ov2, rd2); } }
static ULONG_PTR apcv; static void CALLBACK apc(ULONG_PTR v) { apcv = v; }
static HANDLE ready; static DWORD tret; static DWORD WINAPI waiter(void *p) { SetEvent(ready); tret = SleepEx(5000, TRUE); return 0; }
static void async(void) {
    char path[MAX_PATH], tmp[MAX_PATH]; GetTempPathA(MAX_PATH, tmp); snprintf(path, sizeof path, "%smccapc.bin", tmp);
    HANDLE h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_FLAG_OVERLAPPED, 0); ok("open test file", h != INVALID_HANDLE_VALUE); g_h = h;
    static OVERLAPPED w; ok("WriteFileEx", WriteFileEx(h, "0123456789abcdef", 16, &w, rd2)); ok("no routine before an alertable wait", rcalls == 0);
    ok("plain Sleep does not run it", (Sleep(5), rcalls == 0)); ok("SleepEx runs it: WAIT_IO_COMPLETION", SleepEx(1000, TRUE) == WAIT_IO_COMPLETION && rcalls == 1); rcalls = 0;
    static OVERLAPPED o; o.Offset = 10; o.hEvent = (HANDLE)0x1234; HANDLE ev = CreateEventA(0, 1, 0, 0);
    ok("ReadFileEx", ReadFileEx(h, rb, 6, &o, rd)); ok("WaitForSingleObject ignores it", WaitForSingleObject(ev, 5) == WAIT_TIMEOUT && rcalls == 0);
    ok("WaitForSingleObjectEx alertable", WaitForSingleObjectEx(ev, 1000, TRUE) == WAIT_IO_COMPLETION);
    ok("routine arguments and data", rerr == 0 && rgot == 6 && rov == &o && !memcmp(rb, "abcdef", 6) && o.InternalHigh == 6 && o.hEvent == (HANDLE)0x1234);
    ok("a read made by a routine runs in the same wait", rcalls == 2 && !memcmp(rb + 32, "0123", 4));
    ok("nothing left", SleepEx(1, TRUE) == 0); o.Offset = 16; ok("read at end: ERROR_HANDLE_EOF", !ReadFileEx(h, rb, 4, &o, rd) && GetLastError() == ERROR_HANDLE_EOF);
    ok("signalled object wins over nothing", (SetEvent(ev), WaitForMultipleObjectsEx(1, &ev, FALSE, 10, TRUE) == WAIT_OBJECT_0));
    CloseHandle(h); DeleteFileA(path);
    ready = CreateEventA(0, 0, 0, 0); DWORD id; HANDLE t = CreateThread(0, 0, waiter, 0, 0, &id); WaitForSingleObject(ready, 1000); Sleep(20);
    ok("QueueUserAPC to another thread", QueueUserAPC(apc, t, 77)); DWORD t0 = GetTickCount(); WaitForSingleObject(t, 5000); ok("it woke that thread at once", apcv == 77 && tret == WAIT_IO_COMPLETION && GetTickCount() - t0 < 1000); }

/* thread pool */
static LONG tick, works; static void CALLBACK tcb(PTP_CALLBACK_INSTANCE i, void *c, PTP_TIMER t) { InterlockedAdd(&tick, (LONG)(LONG_PTR)c); }
static void CALLBACK wcb(PTP_CALLBACK_INSTANCE i, void *c, PTP_WORK w) { Sleep(30); InterlockedIncrement(&works); }
static void due(FILETIME *f, int ms) { ULARGE_INTEGER u; u.QuadPart = (ULONGLONG)(-(LONGLONG)ms * 10000); f->dwLowDateTime = u.LowPart; f->dwHighDateTime = u.HighPart; }
static void pool(void) {
    FILETIME f; PTP_TIMER t = CreateThreadpoolTimer(tcb, (void *)1, 0); ok("CreateThreadpoolTimer", t != 0); Sleep(20); ok("quiet until set", tick == 0);
    due(&f, 20); SetThreadpoolTimer(t, &f, 0, 0); Sleep(150); ok("one shot fires once", tick == 1);
    due(&f, 10); SetThreadpoolTimer(t, &f, 10, 0); Sleep(200); LONG k = tick; ok("periodic", k > 5); SetThreadpoolTimer(t, 0, 0, 0); WaitForThreadpoolTimerCallbacks(t, TRUE); k = tick; Sleep(80); ok("stopped", tick == k);
    due(&f, 10); SetThreadpoolTimer(t, &f, 0, 0); Sleep(100); ok("set again after a stop", tick == k + 1); 
    due(&f, 60); SetThreadpoolTimer(t, &f, 0, 0); WaitForThreadpoolTimerCallbacks(t, TRUE); Sleep(150); ok("cancelled before due", tick == k + 1); CloseThreadpoolTimer(t);
    PTP_WORK w = CreateThreadpoolWork(wcb, 0, 0); for (int i = 0; i < 4; i++) SubmitThreadpoolWork(w); WaitForThreadpoolWorkCallbacks(w, FALSE); ok("work waited for", works == 4); CloseThreadpoolWork(w); }

/* C runtime, by name so that the converted code calls DAISY's and not a static copy */
static int scan(const wchar_t *s, const wchar_t *f, ...) { typedef int (__cdecl *F)(unsigned __int64, const wchar_t *, size_t, const wchar_t *, void *, va_list); static F p; if (!p) p = (F)sym("ucrtbase.dll", "__stdio_common_vswscanf"); va_list a; va_start(a, f); int r = p(0, s, (size_t)-1, f, 0, a); va_end(a); return r; }
static int scans(const wchar_t *s, const wchar_t *f, ...) { typedef int (__cdecl *F)(unsigned __int64, const wchar_t *, size_t, const wchar_t *, void *, va_list); F p = (F)sym("ucrtbase.dll", "__stdio_common_vswscanf"); va_list a; va_start(a, f); int r = p(1, s, (size_t)-1, f, 0, a); va_end(a); return r; }
static void crt(void) {
    char b[80]; wchar_t w[80]; typedef int (__cdecl *A)(__int64, char *, size_t, int); typedef int (__cdecl *W)(__int64, wchar_t *, size_t, int);
    A i64 = (A)sym("ucrtbase.dll", "_i64toa_s"), u64 = (A)sym("ucrtbase.dll", "_ui64toa_s"); W i64w = (W)sym("ucrtbase.dll", "_i64tow_s"), u64w = (W)sym("ucrtbase.dll", "_ui64tow_s");
    ok("_i64toa_s min", !i64(INT64_MIN, b, 80, 10) && !strcmp(b, "-9223372036854775808")); ok("_i64toa_s hex of -1", !i64(-1, b, 80, 16) && !strcmp(b, "ffffffffffffffff"));
    ok("_i64toa_s exact fit", !i64(-12, b, 4, 10) && !strcmp(b, "-12")); b[0] = 'x'; ok("_i64toa_s too small: ERANGE, emptied", i64(-12, b, 3, 10) == 34 && !b[0]); ok("_i64toa_s bad radix", i64(1, b, 80, 1) == 22);
    ok("_ui64toa_s max", !u64(-1, b, 80, 10) && !strcmp(b, "18446744073709551615")); ok("_i64tow_s", !i64w(-255, w, 80, 10) && !wcscmp(w, L"-255")); ok("_ui64tow_s base 36", !u64w(35, w, 80, 36) && !wcscmp(w, L"z"));
    int x = 0, y = 0; unsigned h = 0; long long q = 0; float f = 0; double d = 0; wchar_t s1[16], s2[16]; char n1[16]; short sh = 0; int nn = 0;
    ok("scan ints", scan(L"  12,-7 ff", L"%d,%d %x", &x, &y, &h) == 3 && x == 12 && y == -7 && h == 255); ok("scan 64-bit", scan(L"-9000000000", L"%I64d", &q) == 1 && q == -9000000000ll && scan(L"9000000000", L"%lld", &q) == 1 && q == 9000000000ll);
    long guard[2] = {0, 0x55}; ok("scan %ld writes 32 bits", scan(L"-1", L"%ld", &guard[0]) == 1 && guard[0] == -1 && guard[1] == 0x55); ok("scan floats", scan(L"1.5 -2.5e3", L"%f %lf", &f, &d) == 2 && f == 1.5f && d == -2500);
    ok("scan wide and narrow text", scan(L"abc def", L"%s %hs", s1, n1) == 2 && !wcscmp(s1, L"abc") && !strcmp(n1, "def")); ok("scan set, width, skip", scan(L"key=value;5", L"%3s%*c%[^;];%hd", s1, s2, &sh) == 3 && !wcscmp(s1, L"key") && !wcscmp(s2, L"value") && sh == 5);
    ok("scan %n and %i", scan(L"0x1F rest", L"%i%n", &x, &nn) == 1 && x == 31 && nn == 4); ok("scan mismatch and end", scan(L"zz", L"%d", &x) == 0 && scan(L"", L"%d", &x) == -1); ok("scan _s bound", scans(L"abcdef", L"%s", s1, 4u) == 0 && s1[0] == 0 && scans(L"abc", L"%s", s1, 4u) == 1 && !wcscmp(s1, L"abc"));
    wcscpy(w, L"MixEd9"); typedef int (__cdecl *US)(wchar_t *, size_t); ok("_wcsupr_s", !((US)sym("ucrtbase.dll", "_wcsupr_s"))(w, 80) && !wcscmp(w, L"MIXED9"));
    typedef struct { long q, r; } ld; typedef ld (__cdecl *LD)(long, long); ld z = ((LD)sym("ucrtbase.dll", "ldiv"))(-7, 2); ok("ldiv", z.q == -3 && z.r == -1); }

static void net(void) {
    WSADATA wd; WSAStartup(0x202, &wd); struct sockaddr_in a = {0}; struct sockaddr_in6 a6 = {0}; int n = sizeof a; wchar_t s[80]; DWORD l = 80; wchar_t in[] = L"192.168.1.20:8080", in6[] = L"[fe80::1]:443", bd[] = L"1.2.3.999";
    ok("WSAStringToAddressW v4", !WSAStringToAddressW(in, AF_INET, 0, (void *)&a, &n) && a.sin_family == AF_INET && ntohs(a.sin_port) == 8080 && ntohl(a.sin_addr.s_addr) == 0xc0a80114);
    ok("WSAAddressToStringW v4", !WSAAddressToStringW((void *)&a, sizeof a, 0, s, &l) && !wcscmp(s, in) && l == wcslen(in) + 1); n = sizeof a6; ok("WSAStringToAddressW v6", !WSAStringToAddressW(in6, AF_INET6, 0, (void *)&a6, &n) && a6.sin6_family == 23 && ntohs(a6.sin6_port) == 443 && a6.sin6_addr.s6_addr[0] == 0xfe);
    l = 80; ok("WSAAddressToStringW v6", !WSAAddressToStringW((void *)&a6, sizeof a6, 0, s, &l) && !wcscmp(s, in6)); l = 3; ok("too small: WSAEFAULT", WSAAddressToStringW((void *)&a, sizeof a, 0, s, &l) == -1 && WSAGetLastError() == WSAEFAULT); n = sizeof a; ok("bad address refused", WSAStringToAddressW(bd, AF_INET, 0, (void *)&a, &n) == -1);
    ADDRINFOW hi = {0}, *r = 0; hi.ai_family = AF_INET; hi.ai_socktype = SOCK_STREAM; ok("GetAddrInfoW localhost", !GetAddrInfoW(L"localhost", L"80", &hi, &r) && r && r->ai_family == AF_INET && ntohl(((struct sockaddr_in *)r->ai_addr)->sin_addr.s_addr) == 0x7f000001 && ntohs(((struct sockaddr_in *)r->ai_addr)->sin_port) == 80); if (r) FreeAddrInfoW(r); }

static int hex(const char *h, UCHAR *o) { int n = 0; for (; h[0]; h += 2) { unsigned v; sscanf(h, "%2x", &v); o[n++] = (UCHAR)v; } return n; }
static void crypto(void) {
    BCRYPT_ALG_HANDLE a = 0; BCRYPT_KEY_HANDLE k = 0, p = 0; UCHAR key[32], iv[16], iv0[16], pt[64], ct[80], ex[64], bk[80]; ULONG n = 0;
    /* NIST SP 800-38A F.2.1, CBC-AES128 */
    hex("2b7e151628aed2a6abf7158809cf4f3c", key); hex("000102030405060708090a0b0c0d0e0f", iv0); hex("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51", pt); hex("7649abac8119b246cee98e9b12e9197d5086cb9b507219ee95db113a917678b2", ex);
    ok("AES open", !BCryptOpenAlgorithmProvider(&a, L"AES", 0, 0)); ok("CBC mode", !BCryptSetProperty(a, L"ChainingMode", (PUCHAR)L"ChainingModeCBC", 32, 0)); ok("GCM refused", BCryptSetProperty(a, L"ChainingMode", (PUCHAR)L"ChainingModeGCM", 32, 0) != 0);
    ok("AES key", !BCryptGenerateSymmetricKey(a, &k, 0, 0, key, 16, 0)); memcpy(iv, iv0, 16); ok("AES-CBC NIST vector", !BCryptEncrypt(k, pt, 32, 0, iv, 16, ct, 80, &n, 0) && n == 32 && !memcmp(ct, ex, 32) && !memcmp(iv, ex + 16, 16));
    memcpy(iv, iv0, 16); ok("AES-CBC back", !BCryptDecrypt(k, ct, 32, 0, iv, 16, bk, 80, &n, 0) && n == 32 && !memcmp(bk, pt, 32));
    memcpy(iv, iv0, 16); ok("padding size query", !BCryptEncrypt(k, pt, 20, 0, 0, 0, 0, 0, &n, BCRYPT_BLOCK_PADDING) && n == 32); ok("padded there and back", !BCryptEncrypt(k, pt, 20, 0, iv, 16, ct, 80, &n, 1) && n == 32 && (memcpy(iv, iv0, 16), !BCryptDecrypt(k, ct, 32, 0, iv, 16, bk, 20, &n, 1)) && n == 20 && !memcmp(bk, pt, 20));
    ok("uneven length refused", BCryptEncrypt(k, pt, 20, 0, iv, 16, ct, 80, &n, 0) != 0); BCryptDestroyKey(k); BCryptCloseAlgorithmProvider(a, 0);
    /* RFC 6979 A.2.5, P-256 with SHA-256 of "sample" */
    { UCHAR b[72], d[32], sg[64]; DWORD hd[2] = {BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32}; memcpy(b, hd, 8); hex("60fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb67903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299", b + 8);
      hex("af2bdbe1aa9b6ec1e2ade1d694f41fc71a831d0268e9891562113d8a62add1bf", d); hex("efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8", sg);
      BCryptOpenAlgorithmProvider(&a, L"ECDSA_P256", 0, 0); ok("RFC 6979 key", !BCryptImportKeyPair(a, 0, BCRYPT_ECCPUBLIC_BLOB, &p, b, 72, 0)); ok("RFC 6979 signature", !BCryptVerifySignature(p, 0, d, 32, sg, 64, 0)); d[0] ^= 1; ok("RFC 6979 changed", BCryptVerifySignature(p, 0, d, 32, sg, 64, 0) == (NTSTATUS)0xC000A000); BCryptDestroyKey(p); BCryptCloseAlgorithmProvider(a, 0); }
    UCHAR dg[32], sig[256], pub[600], prv[1600]; ULONG sn, pn, vn; for (int i = 0; i < 32; i++) dg[i] = (UCHAR)(i * 7);
    for (int rsa = 0; rsa < 2; rsa++) { const char *nm = rsa ? "RSA-2048" : "ECDSA P-256"; char t[80]; BCRYPT_PKCS1_PADDING_INFO pi = {L"SHA256"}; BCRYPT_PSS_PADDING_INFO ps = {L"SHA256", 32}; void *pad = rsa ? &pi : 0; ULONG fl = rsa ? BCRYPT_PAD_PKCS1 : 0;
#define T(x, c) snprintf(t, 80, "%s %s", nm, x); ok(t, c)
        T("open", !BCryptOpenAlgorithmProvider(&a, rsa ? L"RSA" : L"ECDSA_P256", 0, 0)); T("make a key", !BCryptGenerateKeyPair(a, &k, rsa ? 2048 : 256, 0) && !BCryptFinalizeKeyPair(k, 0));
        T("sign", !BCryptSignHash(k, pad, dg, 32, sig, 256, &sn, fl) && sn == (rsa ? 256 : 64)); T("export public", !BCryptExportKey(k, 0, rsa ? BCRYPT_RSAPUBLIC_BLOB : BCRYPT_ECCPUBLIC_BLOB, pub, sizeof pub, &pn, 0)); T("export private", !BCryptExportKey(k, 0, rsa ? BCRYPT_RSAFULLPRIVATE_BLOB : BCRYPT_ECCPRIVATE_BLOB, prv, sizeof prv, &vn, 0));
        T("import public", !BCryptImportKeyPair(a, 0, rsa ? BCRYPT_RSAPUBLIC_BLOB : BCRYPT_ECCPUBLIC_BLOB, &p, pub, pn, 0)); T("good signature", BCryptVerifySignature(p, pad, dg, 32, sig, sn, fl) == 0);
        sig[9] ^= 1; T("changed signature is refused", BCryptVerifySignature(p, pad, dg, 32, sig, sn, fl) == (NTSTATUS)0xC000A000); sig[9] ^= 1; dg[3] ^= 1; T("changed data is refused", BCryptVerifySignature(p, pad, dg, 32, sig, sn, fl) == (NTSTATUS)0xC000A000); dg[3] ^= 1; T("short signature is refused", BCryptVerifySignature(p, pad, dg, 32, sig, sn - 1, fl) != 0);
        if (rsa) { T("PSS sign and verify", !BCryptSignHash(k, &ps, dg, 32, sig, 256, &sn, BCRYPT_PAD_PSS) && !BCryptVerifySignature(p, &ps, dg, 32, sig, sn, BCRYPT_PAD_PSS)); T("PSS is not PKCS1", BCryptVerifySignature(p, pad, dg, 32, sig, sn, fl) == (NTSTATUS)0xC000A000); }
        BCryptDestroyKey(k); T("import private", !BCryptImportKeyPair(a, 0, rsa ? BCRYPT_RSAFULLPRIVATE_BLOB : BCRYPT_ECCPRIVATE_BLOB, &k, prv, vn, 0)); T("its signature verifies", !BCryptSignHash(k, pad, dg, 32, sig, 256, &sn, fl) && !BCryptVerifySignature(p, pad, dg, 32, sig, sn, fl));
        BCryptDestroyKey(k); BCryptDestroyKey(p); BCryptCloseAlgorithmProvider(a, 0); } }

/* what Unreal does with the system's certificates: the parser moves the context's own pointer */
static void certs(void) {
    int n = 0, m = 0; PCCERT_CONTEXT c = 0; HCERTSTORE h = CertOpenSystemStoreW(0, L"ROOT"); ok("open ROOT", h != 0);
    while ((c = CertEnumCertificatesInStore(h, c))) { n++; ((CERT_CONTEXT *)c)->pbCertEncoded += c->cbCertEncoded; }
    ok("list, moving each pointer", n > 50); while ((c = CertEnumCertificatesInStore(h, c))) m++; ok("list again", m == n); ok("close the store", CertCloseStore(h, 0)); }
static void psapi(void) {
    typedef BOOL (WINAPI *EM)(HANDLE, HMODULE *, DWORD, DWORD *); typedef DWORD (WINAPI *BN)(HANDLE, HMODULE, wchar_t *, DWORD); typedef struct { void *b; DWORD s; void *e; } MI; typedef BOOL (WINAPI *GI)(HANDLE, HMODULE, MI *, DWORD);
    HMODULE v[64]; DWORD need = 0; wchar_t n[80]; MI mi = {0}; HMODULE me = GetModuleHandleW(0);
    ok("EnumProcessModules", ((EM)sym("psapi.dll", "EnumProcessModules"))(GetCurrentProcess(), v, sizeof v, &need) && need >= 8 && v[0] == me);
    ok("GetModuleBaseNameW", ((BN)sym("psapi.dll", "GetModuleBaseNameW"))(GetCurrentProcess(), v[0], n, 80) == 10 && !_wcsicmp(n, L"winapi.exe"));
    ok("GetModuleInformation", ((GI)sym("psapi.dll", "GetModuleInformation"))(GetCurrentProcess(), v[0], &mi, sizeof mi) && mi.b == me && mi.s > 0x10000 && (char *)mi.e > (char *)me && (char *)mi.e < (char *)me + mi.s); }
static void wic(void) {
    static const GUID cl = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}}, ii = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}}; void ***f = 0, ***d = 0;
    static const unsigned char bmp[58] = {'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 20, 30, 0};
    CoInitialize(0); ok("CoCreateInstance image factory", CoCreateInstance(&cl, 0, 1, &ii, (void **)&f) == 0 && f); if (!f) return;
    wchar_t p[MAX_PATH]; GetTempPathW(MAX_PATH, p); wcscat(p, L"mccwic.bmp"); FILE *o = _wfopen(p, L"wb"); fwrite(bmp, 1, 58, o); fclose(o);
    ok("CreateDecoderFromFilename", ((HRESULT (WINAPI *)(void *, const wchar_t *, void *, DWORD, int, void **))(*f)[3])(f, p, 0, 0x80000000, 0, (void **)&d) == 0 && d); DeleteFileW(p); }
/* Direct3D 11 deferred contexts, without shaders: clears, updates, maps, copies, state */
static ID3D11Device *dv; static ID3D11DeviceContext *im, *df;
static UINT rd4(ID3D11Resource *staging, UINT off) { D3D11_MAPPED_SUBRESOURCE m = {0}; UINT v = 0xdeadbeef; if (!ID3D11DeviceContext_Map(im, staging, 0, D3D11_MAP_READ, 0, &m)) { memcpy(&v, (char *)m.pData + off, 4); ID3D11DeviceContext_Unmap(im, staging, 0); } return v; }
static DWORD WINAPI recth(void *p) { ID3D11DeviceContext *c = 0; ID3D11CommandList *l = 0; void **a = p; ID3D11Device_CreateDeferredContext(dv, 0, &c); for (int i = 0; i < 2000; i++) { UINT v = i; D3D11_BOX b = {0, 0, 0, 4, 1, 1}; ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)a[0], 0, &b, &v, 0, 0); } ID3D11DeviceContext_FinishCommandList(c, FALSE, &l); ID3D11DeviceContext_Release(c); a[1] = l; return 0; }
static void deferred(void) {
    ok("D3D11 device", !D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &dv, 0, &im)); if (!dv) return;
    ok("CreateDeferredContext", !ID3D11Device_CreateDeferredContext(dv, 0, &df) && df); if (!df) return; ok("its type", ID3D11DeviceContext_GetType(df) == D3D11_DEVICE_CONTEXT_DEFERRED && ID3D11DeviceContext_GetType(im) == D3D11_DEVICE_CONTEXT_IMMEDIATE);
    D3D11_TEXTURE2D_DESC td = {8, 8, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0}, ts = td; ts.Usage = D3D11_USAGE_STAGING; ts.BindFlags = 0; ts.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *t = 0, *s = 0; ID3D11RenderTargetView *rv = 0, *g = 0; ID3D11Device_CreateTexture2D(dv, &td, 0, &t); ID3D11Device_CreateTexture2D(dv, &ts, 0, &s); ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)t, 0, &rv);
    float blue[4] = {0, 0, 1, 1}, red[4] = {1, 0, 0, 1}; ID3D11CommandList *l = 0, *l2 = 0; ID3D11DeviceContext_ClearRenderTargetView(im, rv, blue);
    ID3D11DeviceContext_ClearRenderTargetView(df, rv, red); red[0] = 0; UINT px[4] = {0x11111111, 0x22222222, 0x33333333, 0x44444444}; D3D11_BOX bx = {2, 3, 0, 4, 5, 1}; ID3D11DeviceContext_UpdateSubresource(df, (ID3D11Resource *)t, 0, &bx, px, 8, 0); memset(px, 0, 16);
    ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)s, (ID3D11Resource *)t); ok("recording does nothing yet", rd4((ID3D11Resource *)s, 0) == 0xffff0000);
    ok("FinishCommandList", !ID3D11DeviceContext_FinishCommandList(df, FALSE, &l) && l); ID3D11DeviceContext_OMSetRenderTargets(im, 1, &rv, 0); ID3D11DeviceContext_ExecuteCommandList(im, l, TRUE); ID3D11DeviceContext_OMGetRenderTargets(im, 1, &g, 0); ok("state kept when asked", g == rv); if (g) ID3D11RenderTargetView_Release(g);
    ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)s, (ID3D11Resource *)t); ok("the clear, with the colour as it was", rd4((ID3D11Resource *)s, 0) == 0xff0000ff); D3D11_MAPPED_SUBRESOURCE m; ID3D11DeviceContext_Map(im, (ID3D11Resource *)s, 0, D3D11_MAP_READ, 0, &m); UINT *p3 = (UINT *)((char *)m.pData + 3 * m.RowPitch), *p4 = (UINT *)((char *)m.pData + 4 * m.RowPitch); ok("the boxed update, with the data as it was", p3[2] == 0x11111111 && p3[3] == 0x22222222 && p4[2] == 0x33333333 && p4[3] == 0x44444444 && p3[4] == 0xff0000ff); ID3D11DeviceContext_Unmap(im, (ID3D11Resource *)s, 0);
    ID3D11DeviceContext_ExecuteCommandList(im, l, FALSE); ID3D11DeviceContext_OMGetRenderTargets(im, 1, &g, 0); ok("cleared when not", g == 0); ID3D11CommandList_Release(l);
    D3D11_BUFFER_DESC bd = {256, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0}, bs = {256, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0}, bf = {256, D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0}; ID3D11Buffer *b = 0, *c1 = 0, *c2 = 0, *dd = 0, *q = 0; ID3D11Device_CreateBuffer(dv, &bd, 0, &b); ID3D11Device_CreateBuffer(dv, &bs, 0, &c1); ID3D11Device_CreateBuffer(dv, &bs, 0, &c2); ID3D11Device_CreateBuffer(dv, &bf, 0, &dd);
    ok("a first map must discard", ID3D11DeviceContext_Map(df, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m) != 0); ok("map discard", !ID3D11DeviceContext_Map(df, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)); ((UINT *)m.pData)[0] = 1; ID3D11DeviceContext_Unmap(df, (ID3D11Resource *)b, 0); ID3D11DeviceContext_CopyResource(df, (ID3D11Resource *)c1, (ID3D11Resource *)b);
    void *was = m.pData; ok("map no-overwrite: same memory", !ID3D11DeviceContext_Map(df, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m) && m.pData == was); ((UINT *)m.pData)[1] = 7; ID3D11DeviceContext_Unmap(df, (ID3D11Resource *)b, 0);
    ID3D11DeviceContext_Map(df, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m); ((UINT *)m.pData)[0] = 2; ID3D11DeviceContext_Unmap(df, (ID3D11Resource *)b, 0); ID3D11DeviceContext_CopyResource(df, (ID3D11Resource *)c2, (ID3D11Resource *)b);
    UINT st = 16, of = 32; ID3D11DeviceContext_IASetVertexBuffers(df, 1, 1, &b, &st, &of); st = of = 0; ID3D11DeviceContext_IAGetVertexBuffers(df, 1, 1, &q, &st, &of); ok("getters answer the context's own state", q == b && st == 16 && of == 32); if (q) ID3D11Buffer_Release(q);
    ID3D11DeviceContext_FinishCommandList(df, TRUE, &l); q = 0; ID3D11DeviceContext_IAGetVertexBuffers(df, 1, 1, &q, &st, &of); ok("state kept after Finish(TRUE)", q == b); if (q) ID3D11Buffer_Release(q); ID3D11DeviceContext_FinishCommandList(df, FALSE, &l2); q = 0; ID3D11DeviceContext_IAGetVertexBuffers(df, 1, 1, &q, &st, &of); ok("cleared after Finish(FALSE)", q == 0);
    ID3D11Buffer_Release(b); ID3D11DeviceContext_ExecuteCommandList(im, l, FALSE); ok("each draw sees its own discard", rd4((ID3D11Resource *)c1, 0) == 1 && rd4((ID3D11Resource *)c1, 4) == 7 && rd4((ID3D11Resource *)c2, 0) == 2); ID3D11DeviceContext_ExecuteCommandList(im, l2, FALSE); ID3D11CommandList_Release(l); ID3D11CommandList_Release(l2);
    void *a[4][2]; HANDLE h[4]; DWORD id; for (int i = 0; i < 4; i++) { a[i][0] = dd; a[i][1] = 0; h[i] = CreateThread(0, 0, recth, a[i], 0, &id); } WaitForMultipleObjects(4, h, TRUE, INFINITE); int n = 0; for (int i = 0; i < 4; i++) if (a[i][1]) { ID3D11DeviceContext_ExecuteCommandList(im, a[i][1], FALSE); ID3D11CommandList_Release((ID3D11CommandList *)a[i][1]); n++; }
    ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)c1, (ID3D11Resource *)dd); ok("four threads recording at once", n == 4 && rd4((ID3D11Resource *)c1, 0) == 1999); ok("release", ID3D11DeviceContext_Release(df) == 0); }
/* libcef.dll left out: strings work, the browser says no */
typedef struct { WCHAR *s; size_t n; void (WINAPI *d)(WCHAR *); } cs16; typedef struct { char *s; size_t n; void (WINAPI *d)(char *); } cs8; static int freed; static void WINAPI myfree(WCHAR *p) { freed++; free(p); }
static void nocef(void) {
    HMODULE h = LoadLibraryA("libcef.dll"); ok("libcef opens", h != 0); if (!h) return;
#define P(n, r, ...) r (*n)(__VA_ARGS__) = (void *)GetProcAddress(h, "cef_" #n); ok("cef_" #n, n != 0); if (!n) return
    P(api_hash, const char *, int); P(initialize, int, void *, void *, void *, void *); P(string_utf8_to_utf16, int, const char *, size_t, cs16 *); P(string_utf16_to_utf8, int, const WCHAR *, size_t, cs8 *); P(string_utf16_set, int, const WCHAR *, size_t, cs16 *, int); P(string_utf16_cmp, int, cs16 *, cs16 *); P(string_utf16_clear, void, cs16 *); P(string_utf8_clear, void, cs8 *);
    P(string_map_alloc, void *, void); P(string_map_append, int, void *, cs16 *, cs16 *); P(string_map_size, size_t, void *); P(string_map_key, int, void *, size_t, cs16 *); P(string_map_value, int, void *, size_t, cs16 *); P(string_map_free, void, void *); P(string_multimap_alloc, void *, void); P(string_multimap_append, int, void *, cs16 *, cs16 *); P(string_multimap_size, size_t, void *); P(string_multimap_free, void, void *); P(string_list_alloc, void *, void); P(string_list_append, void, void *, cs16 *); P(string_list_value, int, void *, size_t, cs16 *); P(string_list_free, void, void *);
    const char *t = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80"; cs16 a = {0}, b = {0}, c = {0}; cs8 u = {0}; ok("a hash that matches nothing", strlen(api_hash(0)) > 0 && strlen(api_hash(0)) != 40); ok("no browser", !initialize(0, 0, 0, 0));
    ok("utf8 to utf16", string_utf8_to_utf16(t, strlen(t), &a) && a.n == 5 && !memcmp(a.s, L"a\xe9\x20ac\xd83d\xde00", 12)); ok("and back", string_utf16_to_utf8(a.s, a.n, &u) && u.n == strlen(t) && !strcmp(u.s, t)); ok("bad utf8", !string_utf8_to_utf16("x\xff\xe2\x82", 4, &b) && b.n == 3 && b.s[1] == 0xfffd && b.s[2] == 0xfffd);
    string_utf16_set(L"b", 1, &b, 1); ok("compare", string_utf16_cmp(&a, &b) < 0 && string_utf16_cmp(&b, &a) > 0 && !string_utf16_cmp(&a, &a)); c.s = malloc(8); c.n = 1; c.d = myfree; string_utf16_clear(&c); ok("clear calls the program's free", freed == 1 && !c.s && !c.n);
    void *m = string_map_alloc(), *mm = string_multimap_alloc(), *l = string_list_alloc(); string_map_append(m, &a, &a); string_map_append(m, &a, &b); string_multimap_append(mm, &a, &a); string_multimap_append(mm, &a, &b); string_list_append(l, &b); ok("map", string_map_size(m) == 1 && string_map_key(m, 0, &c) && !string_utf16_cmp(&c, &a) && string_map_value(m, 0, &c) && !string_utf16_cmp(&c, &b) && !string_map_value(m, 1, &c)); ok("multimap", string_multimap_size(mm) == 2); ok("list", string_list_value(l, 0, &c) && !string_utf16_cmp(&c, &b));
    string_map_free(m); string_multimap_free(mm); string_list_free(l); string_utf16_clear(&a); string_utf16_clear(&b); string_utf16_clear(&c); string_utf8_clear(&u); }
#undef P
/* Microsoft's own shader library, converted */
static void d3dc(void) {
    { HMODULE c = LoadLibraryA("msvcrt.dll"); int (*sc)(const char *, const char *, ...) = (void *)GetProcAddress(c, "sscanf_s"); int (*sp)(const WCHAR *, WCHAR *, size_t, WCHAR *, size_t, WCHAR *, size_t, WCHAR *, size_t) = (void *)GetProcAddress(c, "_wsplitpath_s"), (*mp)(WCHAR *, size_t, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *) = (void *)GetProcAddress(c, "_wmakepath_s"); char w[4]; int a = 0; float g = 0; WCHAR dr[8], di[32], fn[32], ex[8], o[64];
      ok("sscanf_s", sc && sc("ab 12 1.5", "%s %d %f", w, 4u, &a, &g) == 3 && !strcmp(w, "ab") && a == 12 && g == 1.5f && sc("toolong", "%s", w, 4u) == 0 && !w[0]);
      ok("_wsplitpath_s", sp && !sp(L"C:\\a\\b.c.d", dr, 8, di, 32, fn, 32, ex, 8) && !lstrcmpW(dr, L"C:") && !lstrcmpW(di, L"\\a\\") && !lstrcmpW(fn, L"b.c") && !lstrcmpW(ex, L".d") && sp(L"C:\\a\\b.c", dr, 8, di, 2, fn, 32, ex, 8) == 34); sp(L"C:\\a\\b.c.d", dr, 8, di, 32, fn, 32, ex, 8);
      ok("_wmakepath_s", mp && !mp(o, 64, dr, di, fn, ex) && !lstrcmpW(o, L"C:\\a\\b.c.d") && mp(o, 5, dr, di, fn, ex) == 34); }
    HMODULE h = LoadLibraryA("d3dcompiler_47.dll"); pD3DCompile comp = h ? (pD3DCompile)GetProcAddress(h, "D3DCompile") : 0; HRESULT (WINAPI *refl)(const void *, SIZE_T, REFIID, void **) = h ? (void *)GetProcAddress(h, "D3DReflect") : 0; ok("d3dcompiler_47", comp && refl); if (!comp || !refl) return;
    const char *src = "cbuffer Globals : register(b2) { float4x4 mvp; float3 tint; float k; }; Texture2D tex : register(t3); SamplerState smp : register(s1);\n"
        "void vs(float4 p : POSITION, float2 uv : TEXCOORD1, out float4 o : SV_Position, out float2 t : TEXCOORD0) { o = mul(p, mvp); t = uv * k; }\nfloat4 ps(float4 p : SV_Position, float2 t : TEXCOORD0) : SV_Target { return tex.Sample(smp, t) * float4(tint, 1); }\n";
    ID3DBlob *v = 0, *p = 0, *er = 0; HRESULT r = comp(src, strlen(src), "t.hlsl", 0, 0, "vs", "vs_5_0", 0, 0, &v, &er); if (er) printf("%s", (char *)ID3D10Blob_GetBufferPointer(er)); ok("compile a vertex shader", !r && v); r = comp(src, strlen(src), "t.hlsl", 0, 0, "ps", "ps_5_0", 0, 0, &p, &er); ok("compile a pixel shader", !r && p); if (!v || !p) return;
    ID3D11ShaderReflection *f = 0; D3D11_SHADER_DESC d; D3D11_SIGNATURE_PARAMETER_DESC s; D3D11_SHADER_BUFFER_DESC b; D3D11_SHADER_VARIABLE_DESC vd; D3D11_SHADER_INPUT_BIND_DESC bd;
    ok("reflect", !refl(ID3D10Blob_GetBufferPointer(v), ID3D10Blob_GetBufferSize(v), &IID_ID3D11ShaderReflection, (void **)&f) && f); if (!f) return; f->lpVtbl->GetDesc(f, &d); ok("its counts", d.InputParameters == 2 && d.OutputParameters == 2 && d.ConstantBuffers == 1 && d.BoundResources == 1);
    f->lpVtbl->GetInputParameterDesc(f, 1, &s); ok("its inputs", !strcmp(s.SemanticName, "TEXCOORD") && s.SemanticIndex == 1 && s.Register == 1 && s.Mask == 3); ID3D11ShaderReflectionConstantBuffer *c = f->lpVtbl->GetConstantBufferByIndex(f, 0); c->lpVtbl->GetDesc(c, &b); ID3D11ShaderReflectionVariable *k = c->lpVtbl->GetVariableByName(c, "k"); k->lpVtbl->GetDesc(k, &vd); ok("its constants", !strcmp(b.Name, "Globals") && b.Variables == 3 && b.Size == 80 && vd.StartOffset == 76 && vd.Size == 4); f->lpVtbl->Release(f);
    refl(ID3D10Blob_GetBufferPointer(p), ID3D10Blob_GetBufferSize(p), &IID_ID3D11ShaderReflection, (void **)&f); ok("a texture's place", !f->lpVtbl->GetResourceBindingDescByName(f, "tex", &bd) && bd.BindPoint == 3); f->lpVtbl->Release(f);
    ID3D11VertexShader *vs = 0; ok("Direct3D takes it", dv && !ID3D11Device_CreateVertexShader(dv, ID3D10Blob_GetBufferPointer(v), ID3D10Blob_GetBufferSize(v), 0, &vs) && vs); if (!vs) return;
    /* as Halo 3 does: the shader carries its input signature, and the layout is made from that */
    HRESULT (WINAPI *sg)(const void *, SIZE_T, ID3DBlob **) = (void *)GetProcAddress(h, "D3DGetInputSignatureBlob"); ID3DBlob *sb = 0, *gb = 0; static const GUID G = {0x12345678, 1, 2, {3, 4, 5, 6, 7, 8, 9, 10}}, G2 = {0x12345679, 1, 2, {3}}; UINT n = 8;
    ok("input signature", sg && !sg(ID3D10Blob_GetBufferPointer(v), ID3D10Blob_GetBufferSize(v), &sb) && sb && !memcmp(ID3D10Blob_GetBufferPointer(sb), "DXBC", 4)); if (!sb) return;
    ok("nothing attached yet", ID3D11VertexShader_GetPrivateData(vs, &G, &n, &gb) == DXGI_ERROR_NOT_FOUND && !gb); n = 8;
    ok("attach an interface", !ID3D11VertexShader_SetPrivateDataInterface(vs, &G, (IUnknown *)sb) && ID3D10Blob_AddRef(sb) == 3 && ID3D10Blob_Release(sb) == 2); ok("read it back", !ID3D11VertexShader_GetPrivateData(vs, &G, &n, &gb) && gb == sb && n == 8 && ID3D10Blob_Release(gb) == 2);
    D3D11_INPUT_ELEMENT_DESC ed[2] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, 0, 0}, {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 16, 0, 0}}; ID3D11InputLayout *il = 0; ok("a layout from the signature", !ID3D11Device_CreateInputLayout(dv, ed, 2, ID3D10Blob_GetBufferPointer(gb), ID3D10Blob_GetBufferSize(gb), &il) && il); if (il) ID3D11InputLayout_Release(il);
    char nm[8] = {0}; n = 2; ok("attach bytes", !ID3D11VertexShader_SetPrivateData(vs, &G2, 5, "name") && ID3D11VertexShader_GetPrivateData(vs, &G2, &n, nm) == DXGI_ERROR_MORE_DATA && n == 5 && !ID3D11VertexShader_GetPrivateData(vs, &G2, &n, nm) && !strcmp(nm, "name")); n = 0; ok("ask for the size", !ID3D11VertexShader_GetPrivateData(vs, &G2, &n, 0) && n == 5);
    ok("take it away", !ID3D11VertexShader_SetPrivateData(vs, &G2, 0, 0) && ID3D11VertexShader_GetPrivateData(vs, &G2, &n, nm) == DXGI_ERROR_NOT_FOUND); ID3D11VertexShader_Release(vs); ok("let go with the shader", ID3D10Blob_Release(sb) == 0); }
#include <winhttp.h>
/* web requests, against tests/server.py */
static struct { HANDLE ev; DWORD st[64], n; DWORD err, api, len, avail; int closed; DWORD_PTR ctx; } ht;
static void CALLBACK hcb(HINTERNET h, DWORD_PTR c, DWORD st, void *i, DWORD n) { if (ht.n < 64) ht.st[ht.n++] = st; ht.ctx = c; if (st == WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING) ht.closed++;
    if (st == WINHTTP_CALLBACK_STATUS_REQUEST_ERROR) { ht.err = ((WINHTTP_ASYNC_RESULT *)i)->dwError; ht.api = (DWORD)((WINHTTP_ASYNC_RESULT *)i)->dwResult; } if (st == WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE) ht.avail = *(DWORD *)i; if (st == WINHTTP_CALLBACK_STATUS_READ_COMPLETE) ht.len = n; SetEvent(ht.ev); }
static int hw(DWORD st) { for (int i = 0; i < 200; i++) { for (DWORD k = 0; k < ht.n; k++) if (ht.st[k] == st) { ht.n = 0; return 1; } WaitForSingleObject(ht.ev, 50); } return 0; }
static void web(void) {
    HINTERNET s = WinHttpOpen(L"tester/1", WINHTTP_ACCESS_TYPE_NO_PROXY, 0, 0, 0), c = WinHttpConnect(s, L"127.0.0.1", 18471, 0), r = WinHttpOpenRequest(c, 0, L"/hello?a=%20b", 0, 0, 0, 0); char b[256]; WCHAR w[256]; DWORD n = 0, k, v = 0;
    ok("WinHttp handles", s && c && r); ok("query before an answer", !WinHttpQueryDataAvailable(r, &n) && GetLastError() == ERROR_WINHTTP_INCORRECT_HANDLE_STATE); ok("a plain GET", WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(r, 0));
    k = 4; ok("status number", WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &v, &k, 0) && v == 200); k = 0; ok("header size", !WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_TYPE, 0, 0, &k, 0) && GetLastError() == 122 && k == 22);
    ok("header text", WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_TYPE, 0, w, &k, 0) && k == 20 && !lstrcmpW(w, L"text/plain")); DWORD ix = 0; k = 512; int a1 = WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, L"x-two", w, &k, &ix) && !lstrcmpW(w, L"a"); k = 512;
    ok("a header given twice", a1 && WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, L"x-two", w, &k, &ix) && !lstrcmpW(w, L"b") && (k = 512, !WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, L"x-two", w, &k, &ix)) && GetLastError() == ERROR_WINHTTP_HEADER_NOT_FOUND);
    k = 512; ok("all headers", WinHttpQueryHeaders(r, WINHTTP_QUERY_RAW_HEADERS_CRLF, 0, w, &k, 0) && !wcsncmp(w, L"HTTP/1.1 200 OK\r\n", 17)); k = 512; ok("status text", WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_TEXT, 0, w, &k, 0) && !lstrcmpW(w, L"OK"));
    memset(b, 0, 256); ok("its text", WinHttpQueryDataAvailable(r, &n) && n > 0 && WinHttpReadData(r, b, 255, &n) && !strcmp(b, "hello /hello?a=%20b") && WinHttpReadData(r, b, 255, &n) && n == 0); WinHttpCloseHandle(r); ok("a closed handle is refused", !WinHttpReceiveResponse(r, 0));
    r = WinHttpOpenRequest(c, L"POST", L"/p", 0, 0, 0, 0); WinHttpAddRequestHeaders(r, L"X-Mine: one\r\n", ~0u, WINHTTP_ADDREQ_FLAG_ADD); WinHttpAddRequestHeaders(r, L"X-Mine: two", ~0u, WINHTTP_ADDREQ_FLAG_REPLACE | WINHTTP_ADDREQ_FLAG_ADD); memset(b, 0, 256);
    ok("a POST", WinHttpSendRequest(r, 0, 0, "ab", 2, 5, 0) && WinHttpWriteData(r, "cde", 3, &n) && n == 3 && WinHttpReceiveResponse(r, 0) && WinHttpReadData(r, b, 255, &n) && !strcmp(b, "POST|two|tester/1|abcde")); WinHttpCloseHandle(r);
    r = WinHttpOpenRequest(c, L"PUT", L"/p", 0, 0, 0, 0); memset(b, 0, 256); ok("a PUT in chunks", WinHttpSendRequest(r, L"Transfer-Encoding: chunked", ~0u, 0, 0, 0, 0) && WinHttpWriteData(r, "3\r\nxyz\r\n0\r\n\r\n", 13, &n) && WinHttpReceiveResponse(r, 0) && WinHttpReadData(r, b, 255, &n) && !strcmp(b, "PUT|None|tester/1|xyz")); WinHttpCloseHandle(r);
    for (int f = 0; f < 2; f++) { r = WinHttpOpenRequest(c, 0, L"/moved", 0, 0, 0, 0); v = WINHTTP_DISABLE_REDIRECTS; if (f) WinHttpSetOption(r, WINHTTP_OPTION_DISABLE_FEATURE, &v, 4); k = 4; ok(f ? "a redirect shown" : "a redirect followed", WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(r, 0) && WinHttpQueryHeaders(r, 0x20000013, 0, &v, &k, 0) && v == (f ? 302 : 200)); memset(b, 0, 256); ok("and its text", WinHttpReadData(r, b, 255, &n) && !strcmp(b, f ? "moved" : "hello /hello")); WinHttpCloseHandle(r); }
    r = WinHttpOpenRequest(c, 0, L"/big", 0, 0, 0, 0); unsigned char *g = malloc(100000); DWORD tot = 0; int good = WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(r, 0); while (good && WinHttpReadData(r, g, 100000, &n) && n) { for (DWORD i = 0; i < n; i++) good &= g[i] == (((tot + i) & 255) * 7 & 255); tot += n; } ok("16 MB in pieces", good && tot == 16u << 20); free(g); WinHttpCloseHandle(r);
    HINTERNET c2 = WinHttpConnect(s, L"127.0.0.1", 18472, 0); r = WinHttpOpenRequest(c2, 0, L"/", 0, 0, 0, WINHTTP_FLAG_SECURE); v = 0x3300; ok("skipping the certificate check is refused", !WinHttpSetOption(r, WINHTTP_OPTION_SECURITY_FLAGS, &v, 4)); ok("an untrusted certificate is refused", WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && !WinHttpReceiveResponse(r, 0) && GetLastError() == ERROR_WINHTTP_SECURE_FAILURE); WinHttpCloseHandle(r); WinHttpCloseHandle(c2);
    c2 = WinHttpConnect(s, L"127.0.0.1", 1, 0); r = WinHttpOpenRequest(c2, 0, L"/", 0, 0, 0, 0); ok("nobody there", WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && !WinHttpReceiveResponse(r, 0) && GetLastError() == ERROR_WINHTTP_CANNOT_CONNECT); WinHttpCloseHandle(r); WinHttpCloseHandle(c2); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    ht.ev = CreateEventA(0, 0, 0, 0); s = WinHttpOpen(L"tester/2", WINHTTP_ACCESS_TYPE_NO_PROXY, 0, 0, WINHTTP_FLAG_ASYNC); ok("SetStatusCallback", !WinHttpSetStatusCallback(s, hcb, WINHTTP_CALLBACK_FLAG_ALL_NOTIFICATIONS, 0)); c = WinHttpConnect(s, L"127.0.0.1", 18471, 0); r = WinHttpOpenRequest(c, 0, L"/hello", 0, 0, 0, 0);
    ok("notified: sent", WinHttpSendRequest(r, 0, 0, 0, 0, 0, 77) && hw(WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE) && ht.ctx == 77); ok("notified: headers", WinHttpReceiveResponse(r, 0) && hw(WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE)); ok("notified: data", WinHttpQueryDataAvailable(r, 0) && hw(WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE) && ht.avail == 12);
    memset(b, 0, 256); ok("notified: read", WinHttpReadData(r, b, 12, 0) && hw(WINHTTP_CALLBACK_STATUS_READ_COMPLETE) && ht.len == 12 && !strcmp(b, "hello /hello")); ok("notified: the end", WinHttpQueryDataAvailable(r, 0) && hw(WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE) && ht.avail == 0); ht.closed = 0; WinHttpCloseHandle(r); ok("notified: closed", hw(WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING) && ht.closed == 1);
    r = WinHttpOpenRequest(c, 0, L"/slow", 0, 0, 0, 0); WinHttpSendRequest(r, 0, 0, 0, 0, 0, 78); hw(WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE); WinHttpReceiveResponse(r, 0); DWORD t0 = GetTickCount(); WinHttpCloseHandle(r); ok("closed while waiting", hw(WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING) && ht.err == ERROR_WINHTTP_OPERATION_CANCELLED && ht.api == API_RECEIVE_RESPONSE && GetTickCount() - t0 < 1000); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    URL_COMPONENTS u = {sizeof u}; u.dwSchemeLength = u.dwHostNameLength = u.dwUrlPathLength = u.dwExtraInfoLength = ~0u; ok("WinHttpCrackUrl", WinHttpCrackUrl(L"https://a.b:8443/c/d?e=f", 0, 0, &u) && u.nScheme == INTERNET_SCHEME_HTTPS && u.nPort == 8443 && u.dwHostNameLength == 3 && !wcsncmp(u.lpszHostName, L"a.b", 3) && u.dwUrlPathLength == 4 && u.dwExtraInfoLength == 4 && !WinHttpCrackUrl(L"ftp://x/", 0, 0, &u) && GetLastError() == ERROR_WINHTTP_UNRECOGNIZED_SCHEME); }
/* a function whose unwind entry stops before its last instruction, as OpenSSL's assembly has them; reached by a pointer only */
__asm__(".text\n.p2align 4\n.globl shortfn\n.def shortfn; .scl 2; .type 32; .endef\n.seh_proc shortfn\nshortfn:\n.seh_endprologue\nleal 5(%rcx), %eax\n.seh_endproc\nrepz ret\n.p2align 4\n"); extern int shortfn(int); static int (*volatile p_short)(int) = shortfn;
#include <cpuid.h>
/* longjmp as MCC's audio libraries use it: Microsoft's own, from vcruntime140.dll */
typedef int (*sjf)(void *, void *) __attribute__((returns_twice)); typedef void (*ljf)(void *, int);
static __declspec(align(16)) unsigned char g_jb[256]; static ljf g_lj; static volatile int g_deep;
static __attribute__((noinline)) void deep(int n) { volatile char pad[64]; pad[0] = (char)n; if (n) deep(n - 1); else { g_deep++; g_lj(g_jb, 7); } pad[1] = pad[0]; }
static __attribute__((noinline)) int jump(sjf sj, int unwind) { volatile int keep = 41; int r = sj(g_jb, unwind ? __builtin_frame_address(0) : 0); if (!r) { keep++; deep(5); return -1; } return keep == 42 ? r : -2; }
static void misc(void) {
    SetLastError(0); ok("GetProcAddress of no library", !GetProcAddress((HMODULE)0xe08, "x") && GetLastError() == ERROR_MOD_NOT_FOUND); SetLastError(0); ok("GetProcAddress of no function", !GetProcAddress(GetModuleHandleA("kernel32.dll"), "NoSuchThing") && GetLastError() == ERROR_PROC_NOT_FOUND);
    {   /* what Halo 3 asks of the audio libraries */
        HMODULE x = LoadLibraryA("XAudio2_9redist.dll"), a = LoadLibraryA("MSACM32.dll"); typedef HRESULT (WINAPI *mkfx)(void **);
        mkfx rv = (mkfx)GetProcAddress(x, (LPCSTR)2); void *fx = 0; ok("reverb by number", rv && rv(&fx) == 0 && fx && ((ULONG (WINAPI ***)(void *))fx)[0][2](fx) == 0);
        ok("3D sound by number", GetProcAddress(x, (LPCSTR)5) && GetProcAddress(x, (LPCSTR)5) == GetProcAddress(x, "X3DAudioCalculate") && GetProcAddress(x, (LPCSTR)6) == GetProcAddress(x, "X3DAudioInitialize"));
        typedef UINT (WINAPI *sg)(void *, void *, void *, DWORD, DWORD); sg s = (sg)GetProcAddress(a, "acmFormatSuggest"); ok("no audio converters", s && s(0, 0, 0, 0, 0) == 512);
    }
    {   HMODULE v = LoadLibraryA("vcruntime140.dll"); sjf sj = (sjf)GetProcAddress(v, "__intrinsic_setjmp"); g_lj = (ljf)GetProcAddress(v, "longjmp");
        unsigned long long s = 5; __asm__ volatile(".byte 0xf3,0x48,0x0f,0x1e,0xc8" : "+a"(s)); ok("no shadow stack", s == 5);
        ok("longjmp, direct", sj && g_lj && jump(sj, 0) == 7 && g_deep == 1); ok("longjmp, unwinding", sj && g_lj && jump(sj, 1) == 7 && g_deep == 2); }
    ok("a function cut short by its unwind entry", p_short(37) == 42);
    { unsigned r[4], nm[13] = {0}; __cpuid(0x80000000, r[0], r[1], r[2], r[3]); ok("cpuid extended leaves", r[0] >= 0x80000008); __cpuid(0x80000006, r[0], r[1], r[2], r[3]); ok("cpuid cache line", (r[2] & 255) == 64); for (int i = 0; i < 3; i++) __cpuid(0x80000002 + i, nm[i * 4], nm[i * 4 + 1], nm[i * 4 + 2], nm[i * 4 + 3]); ok("cpuid name", strlen((char *)nm) > 4); }
    WCHAR sw[64]; char sa[64]; UINT k;   /* asked with no buffer, or a short one: the size with the end; else the length */
#define SIZED(name, w, a) k = w(0, 0); ok(name "W sizes", k > 1 && w(sw, k - 1) == k && w(sw, k) == k - 1 && lstrlenW(sw) == (int)k - 1); k = a(0, 0); ok(name "A sizes", k > 1 && a(sa, k - 1) == k && a(sa, k) == k - 1 && strlen(sa) == k - 1)
    SIZED("GetSystemDirectory", GetSystemDirectoryW, GetSystemDirectoryA); SIZED("GetWindowsDirectory", GetWindowsDirectoryW, GetWindowsDirectoryA);
    { UINT n = GetCurrentDirectoryW(0, 0); WCHAR *c = malloc(n * 2); ok("GetCurrentDirectoryW sizes", n > 1 && GetCurrentDirectoryW(n - 1, c) == n && GetCurrentDirectoryW(n, c) == n - 1); free(c); }
    SetEnvironmentVariableA("MCCT", "abc"); ok("GetEnvironmentVariableA sizes", GetEnvironmentVariableA("MCCT", 0, 0) == 4 && GetEnvironmentVariableA("MCCT", sa, 3) == 4 && GetEnvironmentVariableA("MCCT", sa, 4) == 3 && !strcmp(sa, "abc"));
    CREDENTIALW c = {0}, *r = 0, **v = 0; DWORD n = 0; c.Type = CRED_TYPE_GENERIC; c.TargetName = L"mcc/test"; c.UserName = L"me"; c.CredentialBlob = (BYTE *)"secret"; c.CredentialBlobSize = 6; c.Persist = 1;
    ok("CredWriteW", CredWriteW(&c, 0)); ok("CredReadW", CredReadW(L"MCC/Test", CRED_TYPE_GENERIC, 0, &r) && r->CredentialBlobSize == 6 && !memcmp(r->CredentialBlob, "secret", 6) && !wcscmp(r->UserName, L"me")); if (r) CredFree(r);
    ok("CredEnumerateW", CredEnumerateW(L"mcc/*", 0, &n, &v) && n == 1 && !wcscmp(v[0]->TargetName, L"mcc/test")); if (v) CredFree(v); ok("CredDeleteW", CredDeleteW(L"mcc/test", 1, 0) && !CredReadW(L"mcc/test", 1, 0, &r) && GetLastError() == ERROR_NOT_FOUND);
    char *e = (char *)((void *(WINAPI *)(void))sym("kernel32.dll", "GetEnvironmentStrings"))(); ok("GetEnvironmentStrings", e && strchr(e, '=')); }
/* raw mouse input sent to a hidden window on a thread of its own, as MCC reads it during a mission */
static volatile LONG rmx, rmy, rmb, rmain; static HWND rmw; static HANDLE rmev;
static LRESULT CALLBACK rmproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) { RAWINPUT r; UINT n = 0; GetRawInputData((HRAWINPUT)l, RID_INPUT, 0, &n, sizeof(RAWINPUTHEADER)); if (n <= sizeof r && GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == n && r.header.dwType == RIM_TYPEMOUSE) { if (h != rmw) InterlockedIncrement(&rmain); rmx += r.data.mouse.lLastX; rmy += r.data.mouse.lLastY; rmb |= r.data.mouse.usButtonFlags; } return 0; }
    return DefWindowProcW(h, m, w, l); }
static DWORD WINAPI rmthread(void *a) {
    rmw = CreateWindowExW(0, L"rmtest", L"sink", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0); RAWINPUTDEVICE d = {1, 2, 0x1000, rmw}; int k = rmw && RegisterRawInputDevices(&d, 1, sizeof d); SetEvent(rmev);
    MSG m; while (k && GetMessageW(&m, rmw, 0, 0) > 0) { if (m.message == WM_APP) break; DispatchMessageW(&m); } if (rmw) DestroyWindow(rmw); return k; }
/* a window as large as the screen keeps the size and place asked for, with a title bar and without */
static void fullscreen(void) {
    WNDCLASSW c = {0}; c.lpfnWndProc = DefWindowProcW; c.lpszClassName = L"fstest"; RegisterClassW(&c); int W = GetSystemMetrics(SM_CXSCREEN), H = GetSystemMetrics(SM_CYSCREEN); HWND w = CreateWindowExW(0, L"fstest", L"full", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 80, 400, 300, 0, 0, 0, 0); MSG m;
    for (int k = 0; k < 2; k++) { if (k) SetWindowLongW(w, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(w, 0, 0, 0, W, H, SWP_NOZORDER | SWP_NOACTIVATE); for (int i = 0; i < 25; i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); }
        RECT r; POINT p = {0, 0}; GetClientRect(w, &r); ClientToScreen(w, &p); int good = r.right == W && r.bottom == H && !p.x && !p.y; if (!good) printf("  %ldx%ld at %ld,%ld, wanted %dx%d\n", r.right, r.bottom, p.x, p.y, W, H); ok(k ? "full screen without a title bar" : "full screen with a title bar", good); }
    SetWindowLongW(w, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(w, 0, 60, 90, 500, 320, SWP_NOZORDER | SWP_NOACTIVATE); for (int i = 0; i < 25; i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } RECT r; GetClientRect(w, &r); ok("and back to a window", r.right == 500 && r.bottom == 320); DestroyWindow(w); }
static int devch; static LRESULT CALLBACK pdproc(HWND h, UINT m, WPARAM w, LPARAM l) { if (m == WM_DEVICECHANGE && w == 7 && !l) devch++; return DefWindowProcW(h, m, w, l); }
static void pointer(void) {   /* a controller that turns up is announced; the pointer goes with SetCursor(NULL) (run.sh reads that in the trace) */
    WNDCLASSW c = {0}; c.lpfnWndProc = pdproc; c.lpszClassName = L"pdtest"; RegisterClassW(&c); HWND w = CreateWindowExW(0, L"pdtest", L"pad", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0, 0, 0, 0); MSG m;
    DWORD (WINAPI *get)(DWORD, void *) = (void *)GetProcAddress(LoadLibraryA("xinput1_4.dll"), "XInputGetState"); char st[16]; ok("XInputGetState", get != 0); int first = get(0, st) == 0;
    for (int i = 0; i < 100; i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); }
    if (get(0, st) == 0) { ok("a controller is announced", first || devch); for (int i = 0; i < 50; i++) { get(0, st); while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } int d = devch; for (int i = 0; i < 300; i++) { get(0, st); while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } ok("and not again once it is read", devch == d); } else printf("    (no controller connected: not checked)\n");
    SetCursor(0); for (int i = 0; i < 20; i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } SetCursor(LoadCursorW(0, (void *)IDC_ARROW)); ok("SetCursor gives the last one back", GetCursor() != 0); DestroyWindow(w); }
static void rawmouse(void) {
    { RAWINPUTDEVICELIST l[4]; UINT n = 0, z = 0, sz; int mice = 0, keys = 0, bad = 0; ok("raw device count", GetRawInputDeviceList(0, &n, sizeof *l) == 0 && n == 2); n = 1; ok("raw device list too small", GetRawInputDeviceList(l, &n, sizeof *l) == (UINT)-1 && n == 2 && GetLastError() == ERROR_INSUFFICIENT_BUFFER); n = 4; UINT g = GetRawInputDeviceList(l, &n, sizeof *l);
      for (UINT i = 0; i < g && i < 4; i++) { char a[200]; WCHAR w[200]; RID_DEVICE_INFO d = {sizeof d}; if (GetRawInputDeviceInfoA(l[i].hDevice, RIDI_DEVICENAME, 0, &z) || !z || z > 200) { bad++; continue; } sz = z; if (GetRawInputDeviceInfoA(l[i].hDevice, RIDI_DEVICENAME, a, &sz) != z || strlen(a) + 1 != z || strncmp(a, "\\\\?\\HID#", 8)) bad++; sz = 200; if (GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICENAME, w, &sz) != z || w[4] != 'H') bad++;
        sz = sizeof d; if (GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICEINFO, &d, &sz) != sizeof d || d.dwType != l[i].dwType) bad++; mice += l[i].dwType == RIM_TYPEMOUSE; keys += l[i].dwType == RIM_TYPEKEYBOARD; }
      ok("a mouse and a keyboard, with names and details", g == 2 && mice == 1 && keys == 1 && !bad); ok("an unknown raw device", GetRawInputDeviceInfoW((HANDLE)5, RIDI_DEVICENAME, 0, &z) == (UINT)-1); }
    WNDCLASSW c = {0}; c.lpfnWndProc = rmproc; c.lpszClassName = L"rmtest"; RegisterClassW(&c); HWND w = CreateWindowExW(0, L"rmtest", L"main", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, 0, 0, 0, 0); SetFocus(w);
    rmev = CreateEventW(0, 0, 0, 0); HANDLE t = CreateThread(0, 0, rmthread, 0, 0, 0); WaitForSingleObject(rmev, 5000);
    INPUT in[3] = {{0}}; in[0].mi.dx = 7; in[0].mi.dy = -5; in[0].mi.dwFlags = MOUSEEVENTF_MOVE; in[1].mi.dx = 3; in[1].mi.dy = -4; in[1].mi.dwFlags = MOUSEEVENTF_MOVE; in[2].mi.dwFlags = MOUSEEVENTF_LEFTDOWN; ok("SendInput", SendInput(3, in, sizeof *in) == 3);
    MSG m; for (int i = 0; i < 100 && !(rmb & 1); i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); }
    ok("raw mouse reaches its own window", rmx == 10 && rmy == -9 && (rmb & RI_MOUSE_LEFT_BUTTON_DOWN)); ok("raw mouse not sent to the main window", rmain == 0);
    PostMessageW(rmw, WM_APP, 0, 0); ok("raw mouse thread ends", WaitForSingleObject(t, 5000) == 0); rmw = 0; in[2].mi.dwFlags = MOUSEEVENTF_LEFTUP; SendInput(1, in + 2, sizeof *in);
    RAWINPUTDEVICE d = {1, 2, 0, 0}; RegisterRawInputDevices(&d, 1, sizeof d); rmx = 0; SendInput(1, in, sizeof *in); for (int i = 0; i < 100 && !rmx; i++) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); }
    ok("raw mouse without a window goes to the focused one", rmx == 7 && rmain > 0); d.dwFlags = RIDEV_REMOVE; RegisterRawInputDevices(&d, 1, sizeof d); DestroyWindow(w); }
/* the last steps of a Halo 3 frame: a target with a typeless format drawn through an sRGB view, copied to the window's picture, and a constant subtracted from it */
static UINT pix(ID3D11Texture2D *t, ID3D11Texture2D *s) { ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)s, (ID3D11Resource *)t); return rd4((ID3D11Resource *)s, 0); }
static int near4(UINT a, UINT b) { for (int i = 0; i < 32; i += 8) { int d = (int)(a >> i & 255) - (int)(b >> i & 255); if (d < -1 || d > 1) { printf("  got %08x, wanted %08x\n", a, b); return 0; } } return 1; }
static void older(void) {   /* what Halo 1, 2 and 4 call: looked up by name, since not every import library has them */
#define G(v, d, n, r, ...) r (*v)(__VA_ARGS__) = (void *)GetProcAddress(LoadLibraryA(d), n)
    static const char *sym[] = {"SymInitialize", "SymRefreshModuleList", "SymGetOptions", "SymSetOptions", "SymFromAddr", "StackWalk64", "SymFunctionTableAccess64", "SymGetModuleBase64", "SymGetLineFromAddr64", "SymCleanup", "SymGetSymFromAddr", "UnDecorateSymbolName"};
    HMODULE dh = LoadLibraryA("dbghelp.dll"); for (int i = 0; i < 12; i++) ok(sym[i], GetProcAddress(dh, sym[i]) != 0);   /* Havok calls them unchecked */
    ok("stack functions by name", GetProcAddress(LoadLibraryA("kernel32.dll"), "RtlCaptureStackBackTrace") && GetProcAddress(LoadLibraryA("kernel32.dll"), "RtlCaptureContext"));
    G(und, "dbghelp.dll", "UnDecorateSymbolName", DWORD, const char *, char *, DWORD, DWORD); char ub[8]; ok("UnDecorateSymbolName", und && und("?longname@@", ub, 8, 0) == 7 && !strcmp(ub, "?longna"));
    G(wac, "ws2_32.dll", "WSAAccept", UINT_PTR, UINT_PTR, void *, int *, void *, UINT_PTR); ok("WSAAccept", wac && wac(~(UINT_PTR)0, 0, 0, 0, 0) == ~(UINT_PTR)0);
    G(itow_, "ucrtbase.dll", "_itow", wchar_t *, int, wchar_t *, int); wchar_t w[64]; ok("_itow", itow_ && !wcscmp(itow_(-2147483647 - 1, w, 10), L"-2147483648") && !wcscmp(itow_(-1, w, 16), L"ffffffff") && !wcscmp(itow_(0, w, 10), L"0"));
    G(tok, "ucrtbase.dll", "wcstok", wchar_t *, wchar_t *, const wchar_t *, wchar_t **); wchar_t t[] = L"a, b", *c = 0, *x = tok ? tok(t, L", ", &c) : 0, *y = x ? tok(0, L", ", &c) : 0; ok("wcstok", x && y && !wcscmp(x, L"a") && !wcscmp(y, L"b") && !tok(0, L", ", &c));
    G(wct, "ucrtbase.dll", "_wctime64", wchar_t *, const long long *); long long day = 86400 * 365; wchar_t *d = wct ? wct(&day) : 0; ok("_wctime64", d && wcslen(d) == 25 && d[24] == L'\n' && (!wcsncmp(d + 20, L"1971", 4) || !wcsncmp(d + 20, L"1970", 4)));
    SYSTEMTIME st = {2007, 9, 2, 25, 13, 5, 9, 0}; char b[64]; ok("GetDateFormatA", GetDateFormatA(0x409, 0, &st, "yyyy-MM-dd", b, 64) == 11 && !strcmp(b, "2007-09-25")); ok("GetTimeFormatA", GetTimeFormatA(0x409, 0, &st, "HH:mm:ss", b, 64) == 9 && !strcmp(b, "13:05:09"));
    ok("GetDateFormatA, names and quotes", GetDateFormatA(0x409, 0, &st, "ddd, MMMM d 'of' yy", b, 64) && !strcmp(b, "Tue, September 25 of 07")); wchar_t dw[64]; ok("GetDateFormatW, default", GetDateFormatW(0x409, 0, &st, 0, dw, 64) == 10 && !wcscmp(dw, L"9/25/2007")); ok("GetTimeFormatA, default", GetTimeFormatA(0x409, 0, &st, 0, b, 64) && !strcmp(b, "1:05:09 PM"));
    SetLastError(0); ok("GetDateFormatA, small buffer", !GetDateFormatA(0x409, 0, &st, "yyyy-MM-dd", b, 5) && GetLastError() == 122);
    ok("GetProfileStringA", GetProfileStringA("a", "b", "dflt", b, 64) == 4 && !strcmp(b, "dflt") && GetProfileStringA("a", "b", "dflt", b, 3) == 2 && !strcmp(b, "df"));
    strcpy(b, "AbC1Z"); ok("CharLowerBuffA", CharLowerBuffA(b, 4) == 4 && !strcmp(b, "abc1Z"));
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileExA("*", FindExInfoStandard, &fd, FindExSearchNameMatch, 0, 0); ok("FindFirstFileExA", h != INVALID_HANDLE_VALUE); if (h != INVALID_HANDLE_VALUE) FindClose(h);
    GUITHREADINFO gi = {sizeof gi}; ok("GetGUIThreadInfo", GetGUIThreadInfo(0, &gi)); gi.cbSize = 3; ok("GetGUIThreadInfo, wrong size", !GetGUIThreadInfo(0, &gi));
    char acl[64]; ok("InitializeAcl", InitializeAcl((PACL)acl, 64, 2) && ((PACL)acl)->AclSize == 64 && !((PACL)acl)->AceCount && !InitializeAcl((PACL)acl, 4, 2)); }
static void laststep(void) {
    HMODULE h = LoadLibraryA("d3dcompiler_47.dll"); pD3DCompile comp = h ? (pD3DCompile)GetProcAddress(h, "D3DCompile") : 0; if (!comp || !dv || !im) return; ID3DBlob *v = 0, *p = 0, *q = 0;
    const char *src = "cbuffer A : register(b0) { float4 c; }; Texture2D t : register(t0); SamplerState s : register(s0); float4 vs(uint i : SV_VertexID) : SV_Position { return float4((i << 1 & 2) * 2.0 - 1, 1 - (i & 2) * 2.0, 0.5, 1); }\n"
                      "float4 ps() : SV_Target { return c; } float4 pt() : SV_Target { return t.SampleLevel(s, float2(.5, .5), 0); }\n";
    comp(src, strlen(src), "l", 0, 0, "vs", "vs_5_0", 0, 0, &v, 0); comp(src, strlen(src), "l", 0, 0, "ps", "ps_5_0", 0, 0, &p, 0); comp(src, strlen(src), "l", 0, 0, "pt", "ps_5_0", 0, 0, &q, 0); ok("compile the last step", v && p && q); if (!v || !p || !q) return;
    ID3D11VertexShader *vs = 0; ID3D11PixelShader *ps = 0, *pt = 0; ID3D11Device_CreateVertexShader(dv, ID3D10Blob_GetBufferPointer(v), ID3D10Blob_GetBufferSize(v), 0, &vs); ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(p), ID3D10Blob_GetBufferSize(p), 0, &ps); ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(q), ID3D10Blob_GetBufferSize(q), 0, &pt);
    D3D11_TEXTURE2D_DESC a = {8, 8, 1, 1, DXGI_FORMAT_R8G8B8A8_TYPELESS, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0}, b = a, c; b.Format = DXGI_FORMAT_R8G8B8A8_UNORM; c = b; c.Usage = D3D11_USAGE_STAGING; c.BindFlags = 0; c.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *ta = 0, *tb = 0, *ts = 0; ID3D11Device_CreateTexture2D(dv, &a, 0, &ta); ID3D11Device_CreateTexture2D(dv, &b, 0, &tb); ID3D11Device_CreateTexture2D(dv, &c, 0, &ts);
    D3D11_RENDER_TARGET_VIEW_DESC rd = {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, D3D11_RTV_DIMENSION_TEXTURE2D}; D3D11_SHADER_RESOURCE_VIEW_DESC sd = {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, D3D11_SRV_DIMENSION_TEXTURE2D}, su = {DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_SRV_DIMENSION_TEXTURE2D}; sd.Texture2D.MipLevels = su.Texture2D.MipLevels = 1;
    ID3D11RenderTargetView *ra = 0, *rb = 0; ID3D11ShaderResourceView *sa = 0, *sb = 0; ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)ta, &rd, &ra); ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)tb, 0, &rb); ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)ta, &sd, &sa); ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)ta, &su, &sb);
    float k[4] = {0, .5f, .2140411f, 1}, z[4] = {0, .5f, 1, 1}; D3D11_BUFFER_DESC bd = {16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0}; D3D11_SUBRESOURCE_DATA in = {k, 0, 0}; ID3D11Buffer *cb = 0; ID3D11Device_CreateBuffer(dv, &bd, &in, &cb);
    D3D11_VIEWPORT vp = {0, 0, 8, 8, 0, 1}; ID3D11DeviceContext_ClearState(im); ID3D11DeviceContext_RSSetViewports(im, 1, &vp); ID3D11DeviceContext_IASetPrimitiveTopology(im, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(im, vs, 0, 0); ID3D11DeviceContext_PSSetShader(im, ps, 0, 0); ID3D11DeviceContext_PSSetConstantBuffers(im, 0, 1, &cb);
    ID3D11DeviceContext_OMSetRenderTargets(im, 1, &ra, 0); ID3D11DeviceContext_Draw(im, 3, 0); ok("drawn through an sRGB view", near4(pix(ta, ts), 0xff80bc00)); ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)tb, (ID3D11Resource *)ta); ok("copied as it is", near4(pix(tb, ts), 0xff80bc00));
    ID3D11DeviceContext_OMSetRenderTargets(im, 1, &rb, 0); ID3D11DeviceContext_PSSetShader(im, pt, 0, 0); ID3D11DeviceContext_PSSetShaderResources(im, 0, 1, &sa); ID3D11DeviceContext_Draw(im, 3, 0); ok("read through an sRGB view", near4(pix(tb, ts), 0xff368000)); ID3D11DeviceContext_PSSetShaderResources(im, 0, 1, &sb); ID3D11DeviceContext_Draw(im, 3, 0); ok("read through a plain view", near4(pix(tb, ts), 0xff80bc00));
    static const UINT op[5] = {1, 2, 3, 4, 5}, want[5] = {0xffff9010, 0xff000010, 0xffef7000, 0xff101000, 0xffff8010}; float m[4] = {.062745f, .062745f, .062745f, 1}; ID3D11DeviceContext_PSSetShader(im, ps, 0, 0); ID3D11DeviceContext_UpdateSubresource(im, (ID3D11Resource *)cb, 0, 0, m, 0, 0);
    for (int i = 0; i < 5; i++) { D3D11_BLEND_DESC e = {0}; ID3D11BlendState *bs = 0; e.RenderTarget[0].BlendEnable = 1; e.RenderTarget[0].SrcBlend = e.RenderTarget[0].DestBlend = e.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; e.RenderTarget[0].BlendOp = op[i]; e.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO; e.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD; e.RenderTarget[0].RenderTargetWriteMask = 15;
        ID3D11Device_CreateBlendState(dv, &e, &bs); ID3D11DeviceContext_ClearRenderTargetView(im, rb, z); ID3D11DeviceContext_OMSetBlendState(im, bs, 0, ~0u); ID3D11DeviceContext_Draw(im, 3, 0); char n[40]; sprintf(n, "blend operation %u", op[i]); ok(n, near4(pix(tb, ts), want[i])); if (bs) ID3D11BlendState_Release(bs); }
    /* buffers used again: 4096 draws of one pixel, each with constants of its own (renamed, or replaced whole), submitted in uneven pieces, nine times over */
    D3D11_TEXTURE2D_DESC ga = {64, 64, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0}, gs = ga; gs.Usage = D3D11_USAGE_STAGING; gs.BindFlags = 0; gs.CPUAccessFlags = D3D11_CPU_ACCESS_READ; ID3D11Texture2D *gt = 0, *gr[9] = {0}; ID3D11RenderTargetView *gv = 0; ID3D11Device_CreateTexture2D(dv, &ga, 0, &gt); ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)gt, 0, &gv);
    D3D11_BUFFER_DESC dd = {16, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0}; ID3D11Buffer *dc = 0; ID3D11Device_CreateBuffer(dv, &dd, 0, &dc); ID3D11DeviceContext_ClearState(im); ID3D11DeviceContext_IASetPrimitiveTopology(im, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(im, vs, 0, 0); ID3D11DeviceContext_PSSetShader(im, ps, 0, 0);
    for (int f = 0; f < 9; f++) { ID3D11Device_CreateTexture2D(dv, &gs, 0, &gr[f]); for (int i = 0; i < 4096; i++) { ID3D11DeviceContext_OMSetRenderTargets(im, 1, &gv, 0); D3D11_VIEWPORT o1 = {i % 64, i / 64, 1, 1, 0, 1}; ID3D11DeviceContext_RSSetViewports(im, 1, &o1); float q4[4] = {(i & 255) / 255.f, (i >> 8) / 255.f, (f * 20 + (i & 1)) / 255.f, 1}; ID3D11Buffer *u = i % 3 ? dc : cb;
            if (i % 3) { D3D11_MAPPED_SUBRESOURCE mm; ID3D11DeviceContext_Map(im, (ID3D11Resource *)dc, 0, D3D11_MAP_WRITE_DISCARD, 0, &mm); memcpy(mm.pData, q4, 16); ID3D11DeviceContext_Unmap(im, (ID3D11Resource *)dc, 0); } else ID3D11DeviceContext_UpdateSubresource(im, (ID3D11Resource *)cb, 0, 0, q4, 0, 0);
            ID3D11DeviceContext_PSSetConstantBuffers(im, 0, 1, &u); ID3D11DeviceContext_Draw(im, 3, 0); if (i % 701 == 700) ID3D11DeviceContext_Flush(im); } ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)gr[f], (ID3D11Resource *)gt); }
    int wrong = 0; for (int f = 0; f < 9; f++) { D3D11_MAPPED_SUBRESOURCE mm = {0}; if (ID3D11DeviceContext_Map(im, (ID3D11Resource *)gr[f], 0, D3D11_MAP_READ, 0, &mm)) { wrong++; continue; } for (int i = 0; i < 4096; i++) { UINT g4 = *(UINT *)((char *)mm.pData + i / 64 * mm.RowPitch + i % 64 * 4), w4 = 0xff000000u | (UINT)(f * 20 + (i & 1)) << 16 | (UINT)(i >> 8) << 8 | (UINT)(i & 255); wrong += g4 != w4; } ID3D11DeviceContext_Unmap(im, (ID3D11Resource *)gr[f], 0); }
    if (wrong) printf("  %d pixels wrong\n", wrong); ok("each of 36864 draws has its own constants", !wrong);
    ID3D11DeviceContext_ClearState(im); }
/* BENCH=1: the cost of a draw with fresh constants, as Halo 3 makes some 1700 of in a frame */
static double now(void) { LARGE_INTEGER a, f; QueryPerformanceCounter(&a); QueryPerformanceFrequency(&f); return (double)a.QuadPart / f.QuadPart; }
static int bench(void) {
    if (D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &dv, 0, &im)) return 1; HMODULE h = LoadLibraryA("d3dcompiler_47.dll"); pD3DCompile comp = (pD3DCompile)GetProcAddress(h, "D3DCompile"); ID3DBlob *v = 0, *p = 0;
    const char *src = "cbuffer A : register(b0) { float4 m[4]; }; cbuffer B : register(b1) { float4 c[8]; }; Texture2D t[4] : register(t0); SamplerState s : register(s0); float4 vs(uint i : SV_VertexID) : SV_Position { return float4((i << 1 & 2) * 0.01 - 1, 1 - (i & 2) * 0.01, 0.5, 1) + m[0]; }\n"
                      "float4 ps(float4 q : SV_Position) : SV_Target { float4 r = c[0]; for (int i = 0; i < 4; i++) r += t[i].SampleLevel(s, q.xy, 0); return r + c[7]; }\n";
    comp(src, strlen(src), "b", 0, 0, "vs", "vs_5_0", 0, 0, &v, 0); comp(src, strlen(src), "b", 0, 0, "ps", "ps_5_0", 0, 0, &p, 0); if (!v || !p) return 1; ID3D11VertexShader *vs = 0; ID3D11PixelShader *ps = 0; ID3D11Device_CreateVertexShader(dv, ID3D10Blob_GetBufferPointer(v), ID3D10Blob_GetBufferSize(v), 0, &vs); ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(p), ID3D10Blob_GetBufferSize(p), 0, &ps);
    D3D11_TEXTURE2D_DESC a = {256, 256, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0}, c = a; c.Usage = D3D11_USAGE_STAGING; c.BindFlags = 0; c.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *rt = 0, *st = 0, *tx[4]; ID3D11ShaderResourceView *sv[4]; ID3D11RenderTargetView *rv = 0; ID3D11Device_CreateTexture2D(dv, &a, 0, &rt); ID3D11Device_CreateTexture2D(dv, &c, 0, &st); ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)rt, 0, &rv); for (int i = 0; i < 4; i++) { ID3D11Device_CreateTexture2D(dv, &a, 0, tx + i); ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)tx[i], 0, sv + i); }
    D3D11_BUFFER_DESC bd = {256, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0}; ID3D11Buffer *cb[2]; ID3D11Device_CreateBuffer(dv, &bd, 0, cb); ID3D11Device_CreateBuffer(dv, &bd, 0, cb + 1); D3D11_VIEWPORT vp = {0, 0, 256, 256, 0, 1};
    ID3D11DeviceContext_RSSetViewports(im, 1, &vp); ID3D11DeviceContext_IASetPrimitiveTopology(im, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); double best = 1e9, all_ = 0; int N = 1700;
    for (int f = 0; f < 240; f++) { double t0 = now(); for (int i = 0; i < N; i++) { if (i % 50 == 0) ID3D11DeviceContext_OMSetRenderTargets(im, 1, &rv, 0); for (int k = 0; k < 2; k++) { D3D11_MAPPED_SUBRESOURCE m; ID3D11DeviceContext_Map(im, (ID3D11Resource *)cb[k], 0, D3D11_MAP_WRITE_DISCARD, 0, &m); memset(m.pData, 0, 256); ((float *)m.pData)[0] = i & 1; ID3D11DeviceContext_Unmap(im, (ID3D11Resource *)cb[k], 0); }
            ID3D11DeviceContext_VSSetShader(im, vs, 0, 0); ID3D11DeviceContext_PSSetShader(im, ps, 0, 0); ID3D11DeviceContext_VSSetConstantBuffers(im, 0, 2, cb); ID3D11DeviceContext_PSSetConstantBuffers(im, 0, 2, cb); ID3D11DeviceContext_PSSetShaderResources(im, 0, 4, sv); ID3D11DeviceContext_Draw(im, 3, 0); }
        double t1 = now() - t0; ID3D11DeviceContext_CopyResource(im, (ID3D11Resource *)st, (ID3D11Resource *)rt); rd4((ID3D11Resource *)st, 0); if (f >= 40) { all_ += t1; if (t1 < best) best = t1; } }
    printf("bench: %d draws take %.2f ms on average, %.2f ms at best\n", N, all_ / 200 * 1e3, best * 1e3); return 0; }
int main(void) {
    if (getenv("BENCH")) return bench();
    {   /* run three times by run.sh: write, then read in a new process, then delete */
        char k[16] = ""; GetEnvironmentVariableA("KCTEST", k, 16); CREDENTIALW c = {0}, *r = 0; static BYTE big[2560]; for (int i = 0; i < 2560; i++) big[i] = (BYTE)(i * 7);
        c.Type = CRED_TYPE_GENERIC; c.UserName = L""; c.Comment = L"1|2"; c.CredentialBlob = big; c.CredentialBlobSize = 2560;
        if (*k == 'w') { c.Persist = 2; c.TargetName = L"Xbl|test|1"; int a = CredWriteW(&c, 0); c.TargetName = L"Xbl_Ticket|test"; a &= CredWriteW(&c, 0); c.TargetName = L"other.test"; a &= CredWriteW(&c, 0); c.Persist = 1; c.TargetName = L"Xbl|session"; a &= CredWriteW(&c, 0); return !a; }
        if (*k == 'r') { int a = CredReadW(L"Xbl|test|1", 1, 0, &r) && r->CredentialBlobSize == 2560 && !memcmp(r->CredentialBlob, big, 2560) && !wcscmp(r->Comment, L"1|2") && r->Persist == 2 && r->UserName && !*r->UserName;
            DWORD n = 0; CREDENTIALW **v = 0; a &= CredEnumerateW(L"Xbl*", 0, &n, &v) && n == 2; a &= !CredReadW(L"other.test", 1, 0, &r) && !CredReadW(L"Xbl|session", 1, 0, &r); return !a; }
        if (*k == 'd') return !(CredDeleteW(L"Xbl|test|1", 1, 0) && CredDeleteW(L"Xbl_Ticket|test", 1, 0));
    } async(); pool(); crt(); net(); crypto(); certs(); psapi(); wic(); deferred(); nocef(); d3dc(); older(); laststep(); web(); misc(); fullscreen(); pointer(); rawmouse(); printf("%d checks, %d failed\n", all, bad); fflush(stdout); return bad != 0; }
