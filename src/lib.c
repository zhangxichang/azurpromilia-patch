#include <windows.h>
#include <wchar.h>
#include "qtmetad.inc"

typedef void *(*QtPluginInstance)(void);
typedef const char *(*QtPluginMetadata)(void);

static HMODULE g_orig;
static QtPluginInstance g_instance;
static QtPluginMetadata g_metadata;
static volatile LONG g_stop;
static HANDLE g_thread;
static HANDLE g_stop_event;
static HWND g_unity;
static DWORD g_unity_pid;

static BOOL CALLBACK FixChild(HWND w, LPARAM target_pid) {
    char cls[256];
    DWORD pid;
    GetClassNameA(w, cls, 256);
    GetWindowThreadProcessId(w, &pid);
    if (pid != (DWORD)target_pid) return TRUE;
    if (!IsWindowVisible(w)) return TRUE;
    if (lstrcmpA(cls, "Qt5152QWindowToolSaveBits") != 0) return TRUE;

    RECT original;
    if (!GetWindowRect(w, &original)) return TRUE;
    int width = original.right - original.left;
    int height = original.bottom - original.top;
    if (width < 2 || height < 2) return TRUE;

    SetParent(w, NULL);
    ShowWindow(w, SW_SHOW);
    SetWindowPos(w, HWND_TOPMOST, original.left, original.top, width - 1, height - 1, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
    Sleep(100);
    SetWindowPos(w, HWND_TOPMOST, original.left, original.top, width, height, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
    RedrawWindow(w, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    return TRUE;
}

static void WatchTick(void) {
    if (g_unity == NULL || !IsWindow(g_unity)) {
        g_unity = FindWindowW(L"UnityWndClass", L"AzurPromilia");
        if (g_unity == NULL) return;
        GetWindowThreadProcessId(g_unity, &g_unity_pid);
    }
    EnumChildWindows(g_unity, FixChild, (LPARAM)g_unity_pid);
}

static DWORD WINAPI WatchThread(LPVOID unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    while (!g_stop) {
        WatchTick();
        if (g_stop_event != NULL) {
            WaitForSingleObject(g_stop_event, 1000);
        } else {
            Sleep(1000);
        }
    }
    return 0;
}

static BOOL LoadOriginal(HINSTANCE hinst) {
    WCHAR path[MAX_PATH];
    DWORD len = GetModuleFileNameW(hinst, path, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return FALSE;

    WCHAR *slash = wcsrchr(path, L'\\');
    if (slash == NULL) return FALSE;
    wcsncpy(slash + 1, L"qwindows_orig.bin", MAX_PATH - (slash + 1 - path));
    path[MAX_PATH - 1] = L'\0';

    g_orig = LoadLibraryW(path);
    if (g_orig == NULL) return FALSE;

    g_instance = (QtPluginInstance)GetProcAddress(g_orig, "qt_plugin_instance");
    g_metadata = (QtPluginMetadata)GetProcAddress(g_orig, "qt_plugin_query_metadata");
    return g_instance != NULL && g_metadata != NULL;
}

__declspec(dllexport) void *qt_plugin_instance(void) {
    return g_instance != NULL ? g_instance() : NULL;
}

__declspec(dllexport) const char *qt_plugin_query_metadata(void) {
    return g_metadata != NULL ? g_metadata() : "";
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        HMODULE self;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)(void *)&DllMain, &self);
        if (!LoadOriginal(hinst)) return FALSE;
        g_stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
        g_thread = CreateThread(NULL, 0, WatchThread, NULL, 0, NULL);
        return TRUE;
    }
    if (reason == DLL_PROCESS_DETACH) {
        InterlockedExchange(&g_stop, 1);
        if (g_stop_event != NULL) {
            SetEvent(g_stop_event);
        }
        if (g_thread != NULL) {
            CloseHandle(g_thread);
            g_thread = NULL;
        }
        if (g_stop_event != NULL) {
            CloseHandle(g_stop_event);
            g_stop_event = NULL;
        }
        if (g_orig != NULL) {
            FreeLibrary(g_orig);
            g_orig = NULL;
        }
    }
    return TRUE;
}
