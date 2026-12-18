#include <windows.h>
#include <stdio.h>

static void PrintWindowClass(const wchar_t *label, HWND window)
{
    wchar_t className[256] = L"(none)";

    if (window != NULL) {
        GetClassNameW(window, className, 256);
    }

    wprintf(L"%ls: HWND=%p, Class=%ls\n",
        label, (void *)window, className);
}

static BOOL CALLBACK InspectWindow(HWND window, LPARAM parameter)
{
    (void)parameter;

    wchar_t className[256] = {0};
    GetClassNameW(window, className, 256);

    if (wcscmp(className, L"Progman") == 0 ||
        wcscmp(className, L"WorkerW") == 0) {

        wprintf(L"\n--- %ls ---\n", className);

        PrintWindowClass(L"Parent", GetParent(window));
        PrintWindowClass(L"Previous sibling", GetWindow(window, GW_HWNDPREV));
        PrintWindowClass(L"Next sibling", GetWindow(window, GW_HWNDNEXT));

        HWND child = FindWindowExW(
            window, NULL, L"SHELLDLL_DefView", NULL);

        PrintWindowClass(L"Desktop icon view", child);

        if (child != NULL) {
        PrintWindowClass(
            L"Icon view parent",
            GetParent(child)
        );

        PrintWindowClass(
            L"Icon view previous sibling",
            GetWindow(child, GW_HWNDPREV)
        );

        PrintWindowClass(
            L"Icon view next sibling",
            GetWindow(child, GW_HWNDNEXT)
       );
}
    }

    return TRUE;
}

static BOOL CALLBACK InspectProgmanChild(
    HWND window,
    LPARAM parameter
)
{
    (void)parameter;

    wchar_t className[256] = L"(unknown)";
    GetClassNameW(window, className, 256);

    wprintf(
        L"Progman child: HWND=%p, Class=%ls\n",
        (void *)window,
        className
    );

    return TRUE;
}

int wmain(void)
{
    wprintf(L"Desktop window relationship diagnostic\n");

    HWND progman = FindWindowW(L"Progman", NULL);
    PrintWindowClass(L"\nProgman", progman);

    if (progman != NULL) {
    EnumChildWindows(
        progman,
        InspectProgmanChild,
        0
    );
}

    if (progman != NULL) {
    HWND child = FindWindowExW(
        progman,
        NULL,
        L"SHELLDLL_DefView",
        NULL
    );

    PrintWindowClass(
        L"Progman icon view parent",
        GetParent(child)
    );
}

    EnumWindows(InspectWindow, 0);

    return 0;
}