
//
// Idk why but a few years ago i really wanted to do 
//
#include <phnt_windows.h>
#include <phnt.h>
#include "Utils.h"

#define ERR_FAIL() \
__fastfail(FAST_FAIL_FATAL_APP_EXIT); 

#pragma region Structs

typedef struct _LARGE_STRING {
    ULONG Length;
    union {
        ULONG MaximumLength;
        struct {
            ULONG Capacity : 31;
            ULONG IsAnsi : 1;
        };
    };
    union {
        LPSTR AnsiBuffer;
        LPWSTR UnicodeBuffer;
        PVOID Buffer;
    };
} LARGE_STRING, * PLARGE_STRING;

typedef struct _CLASS_NAME_STRING {
    UNICODE_STRING Name;
    struct _CLASS_NAME_STRING* Self;
    DWORD64 Reserved0;
} CLASS_NAME_STRING, * PCLASS_NAME_STRING;

typedef struct _CLASS_MENU_NAME {
    LPSTR AnsiBuffer;
    LPWSTR UnicodeBuffer;
    PUNICODE_STRING MenuName;
} CLASS_MENU_NAME, * PCLASS_MENU_NAME;

#pragma endregion

#pragma region Win32u Exports

BOOL(NTAPI* pNtUserShowWindow)(HWND, LONG);
BOOL(NTAPI* pNtUserUpdateWindow)(HWND);
ATOM(NTAPI* pNtUserRegisterClassExWOW)(const WNDCLASSEXW*, struct _CLASS_NAME_STRING*, struct _CLASS_NAME_STRING*, struct _CLASS_NAME_STRING*, WORD, DWORD, PDWORD);
NTSTATUS(NTAPI* pNtUserCreateWindowEx)(DWORD, struct _LARGE_STRING*, struct _LARGE_STRING*, struct _LARGE_STRING*, DWORD, INT, INT, INT, INT, HWND, HMENU, HINSTANCE, PVOID, DWORD, DWORD, DWORD, HANDLE);
LRESULT(NTAPI* pNtUserMessageCall)(HWND, UINT, WPARAM, LPARAM, ULONG_PTR, DWORD, BOOL);
BOOL(NTAPI* pNtUserPostThreadMessage)(DWORD, UINT, WPARAM, LPARAM);
BOOL(NTAPI* pNtUserDestroyWindow)(HWND);
BOOL(NTAPI* pNtUserDefSetText)(HWND, PLARGE_STRING);
HDC(NTAPI* pNtUserBeginPaint)(HWND, PAINTSTRUCT*);
BOOL(NTAPI* pNtUserEndPaint)(HWND, PAINTSTRUCT*);
NTSTATUS(NTAPI* pNtUserMoveWindow)(HWND, LONG, LONG, LONG, LONG, BOOL);
NTSTATUS(NTAPI* pNtUserGetAncestor)(HWND, ULONG);
NTSTATUS(NTAPI* pNtUserGetThreadState)(ULONG);
LRESULT(NTAPI* pNtUserMessageCall)(HWND, UINT, WPARAM, LPARAM, ULONG_PTR, DWORD, BOOL);
BOOL(NTAPI* pNtUserInternalGetWindowText)(HWND, LPWSTR, INT);
BOOL(NTAPI* pNtUserGetCursorPos)(LPPOINT);
BOOL(NTAPI* pNtUserAutoPromoteMouseInPointer)(UINT);
BOOL(NTAPI* pNtUserSetDpiForWindow)(HWND, UINT);
BOOL(NTAPI* pNtUserPostMessage)(HWND, UINT, WPARAM, LPARAM);
BOOL(NTAPI* pNtUserGetMessage)(LPMSG, HWND, UINT, UINT);
BOOL(NTAPI* pNtUserTranslateMessage)(const MSG*, UINT);
LRESULT(NTAPI* pNtUserDispatchMessage)(const MSG*);

#pragma endregion

//
// GetWin32uExports
//
VOID GetWin32uExports();

//
// InitLargeString
//
inline ULONG InitLargeString(PLARGE_STRING pLargeString, LPWSTR wszString, ULONG uLength);

//
// InitClassNameString
//
inline VOID InitClassNameString(PCLASS_NAME_STRING pClassName, LPWSTR wszName);

//
// CbWindowProcHandler (very silly)
//
LRESULT CALLBACK CbWindowProcHandler(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {

    LRESULT lResult = pNtUserMessageCall(
        hWnd,
        uMsg,
        wParam,
        lParam,
        NULL,
        0x029E, // default fnid differs across windows versions
        FALSE
    );

    return lResult;
}

//
// WinMain
//
INT WINAPI WinMain(HINSTANCE hCurrentInstance, HINSTANCE hPreviousInstance, LPSTR szCommandLine, UINT nShowCmd) {
    GetWin32uExports();

    LARGE_STRING lsClassName;
    LARGE_STRING lsWindowTitle;
    ULONG uClassNameLength = InitLargeString(&lsClassName, L"Win32u_Gui Class", 0);
    ULONG uWindowTitleLength = InitLargeString(&lsWindowTitle, L"Win32u_Gui Title", 0);

    WNDCLASSEXW WindowClass;
    ZeroMemory(&WindowClass, sizeof(WindowClass));
    WindowClass.cbSize = sizeof(WindowClass);
    WindowClass.lpfnWndProc = CbWindowProcHandler;
    WindowClass.hInstance = hCurrentInstance;
    WindowClass.lpszClassName = lsClassName.UnicodeBuffer;
    WindowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    CLASS_NAME_STRING ClassName;
    CLASS_NAME_STRING VersionName;
    InitClassNameString(&ClassName, lsClassName.UnicodeBuffer);
    InitClassNameString(&VersionName, lsClassName.UnicodeBuffer);

    UNICODE_STRING usMenuName;
    ZeroMemory(&usMenuName, sizeof(usMenuName));

    CLASS_MENU_NAME ClassMenuName;
    ZeroMemory(&ClassMenuName, sizeof(ClassMenuName));
    ClassMenuName.MenuName = &usMenuName;

    ATOM Atom = pNtUserRegisterClassExWOW(
        &WindowClass,
        &ClassName,
        &VersionName,
        &ClassMenuName,
        0,
        0x40u, // unicode
        NULL
    );

    if (Atom == 0) {
        ERR_FAIL();
    }

    HWND hWindow = pNtUserCreateWindowEx(
        0,
        &lsClassName,
        &lsClassName,
        &lsWindowTitle,
        WS_OVERLAPPEDWINDOW,
        200, 200,
        800, 600,
        NULL,
        NULL,
        hCurrentInstance,
        NULL,
        0,
        0x0A00,
        0,
        NULL
    );

    if (!hWindow) {
        ERR_FAIL();
    }

    pNtUserShowWindow(hWindow, SW_SHOW);
    pNtUserUpdateWindow(hWindow);

    MSG Msg;
    while (pNtUserGetMessage(&Msg, NULL, 0, 0) > 0) {
        pNtUserTranslateMessage(&Msg, 0);
        pNtUserDispatchMessage(&Msg);
    }

    return 0;
}

#pragma region Utilities

#define GET_API(mod_handle,fn_name) \
p##fn_name = GetProcAddress( mod_handle , #fn_name ); \
if( p##fn_name == NULL ) { ERR_FAIL(); }

VOID GetWin32uExports() {
    HMODULE hUser32 = LoadLibraryW(L"user32.dll");
    HMODULE hWin32u = GetModuleHandleW(L"win32u.dll");

    GET_API(hWin32u, NtUserRegisterClassExWOW);
    GET_API(hWin32u, NtUserCreateWindowEx);
    GET_API(hWin32u, NtUserShowWindow);
    GET_API(hWin32u, NtUserUpdateWindow);
    GET_API(hWin32u, NtUserMessageCall);
    GET_API(hWin32u, NtUserPostThreadMessage);
    GET_API(hWin32u, NtUserDestroyWindow);
    GET_API(hWin32u, NtUserDefSetText);
    GET_API(hWin32u, NtUserBeginPaint);
    GET_API(hWin32u, NtUserEndPaint);
    GET_API(hWin32u, NtUserMoveWindow);
    GET_API(hWin32u, NtUserGetAncestor);
    GET_API(hWin32u, NtUserGetThreadState);
    GET_API(hWin32u, NtUserMessageCall);
    GET_API(hWin32u, NtUserInternalGetWindowText);
    GET_API(hWin32u, NtUserGetCursorPos);
    GET_API(hWin32u, NtUserAutoPromoteMouseInPointer);
    GET_API(hWin32u, NtUserSetDpiForWindow);
    GET_API(hWin32u, NtUserPostMessage);
    GET_API(hWin32u, NtUserGetMessage);
    GET_API(hWin32u, NtUserTranslateMessage);
    GET_API(hWin32u, NtUserDispatchMessage);
}

inline VOID InitClassNameString(PCLASS_NAME_STRING pClassName, LPWSTR wszName) {
    pClassName->Self = pClassName;
    pClassName->Reserved0 = 0;
    RtlInitUnicodeString(&pClassName->Name, wszName);
}

inline ULONG InitLargeString(PLARGE_STRING pLargeString, LPWSTR wszString, ULONG uLength) {
    if (uLength == 0) {
        while (wszString[uLength] != L'\0') uLength++;
    }

    ULONG64 uDataSize = (uLength * sizeof(WCHAR));
    ULONG64 uAllocationSize = ((uLength + 1) * sizeof(WCHAR));

    if (uDataSize > (ULONG)-1 || uAllocationSize > (ULONG)-1) {
        return 0;
    }

    pLargeString->UnicodeBuffer = wszString;
    pLargeString->Length = (ULONG)uDataSize;
    pLargeString->MaximumLength = (ULONG)uAllocationSize;
    return uLength;
}

#pragma endregion