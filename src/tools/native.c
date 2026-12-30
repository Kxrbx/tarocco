// DPAPI, the one Win32 call Blood's std does not give us.
#include <windows.h>
#include <wincrypt.h>
#include <stddef.h>
#include <string.h>

// Encrypts (decrypt = 0) or decrypts for the current Windows user. Returns the length, 0 on failure.
size_t ba_dpapi(const unsigned char *in, size_t n, unsigned char *out, size_t cap, int decrypt) {
    DATA_BLOB src = { (DWORD)n, (BYTE *)in }, dst = { 0, NULL };
    BOOL ok = decrypt
        ? CryptUnprotectData(&src, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &dst)
        : CryptProtectData(&src, L"BloodAgent", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &dst);
    if (!ok) return 0;
    size_t len = dst.cbData <= cap ? dst.cbData : 0;
    if (len) memcpy(out, dst.pbData, len);
    SecureZeroMemory(dst.pbData, dst.cbData);
    LocalFree(dst.pbData);
    return len;
}
