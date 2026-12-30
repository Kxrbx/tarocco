/* The few Win32 things the app needs that pkg/ui does not expose. */
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <stdint.h>

/* Modern folder picker; writes UTF-8, returns its length (0 = cancelled or too long). */
size_t app_pick_folder(uint8_t *out, size_t cap) {
    size_t n = 0;
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *dlg = NULL;
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&dlg))) {
        DWORD options = 0;
        IFileOpenDialog_GetOptions(dlg, &options);
        IFileOpenDialog_SetOptions(dlg, options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        IFileOpenDialog_SetTitle(dlg, L"Choose project folder");
        IShellItem *item = NULL;
        if (SUCCEEDED(IFileOpenDialog_Show(dlg, GetActiveWindow())) && SUCCEEDED(IFileOpenDialog_GetResult(dlg, &item))) {
            PWSTR path = NULL;
            if (SUCCEEDED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path))) {
                int len = WideCharToMultiByte(CP_UTF8, 0, path, -1, (char *)out, (int)cap, NULL, NULL);
                if (len > 1) n = (size_t)len - 1;
                CoTaskMemFree(path);
            }
            IShellItem_Release(item);
        }
        IFileOpenDialog_Release(dlg);
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return n;
}

int32_t app_system_dark(void) {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size);
    return light == 0;
}

/* 1 when the user turned Windows' animation effects off. */
int32_t app_reduce_motion(void) {
    BOOL animate = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
    return animate == FALSE;
}

int32_t app_double_click_ms(void) { return (int32_t)GetDoubleClickTime(); }

/* The caller has already checked the scheme; checked again here because ShellExecute runs anything. */
void app_open_url(const uint8_t *url, size_t n) {
    WCHAR wide[2084];
    int len = MultiByteToWideChar(CP_UTF8, 0, (const char *)url, (int)n, wide, 2083);
    if (len <= 0) return;
    wide[len] = 0;
    if (_wcsnicmp(wide, L"https://", 8) != 0 && _wcsnicmp(wide, L"http://", 7) != 0) return;
    ShellExecuteW(NULL, L"open", wide, NULL, NULL, SW_SHOWNORMAL);
}
