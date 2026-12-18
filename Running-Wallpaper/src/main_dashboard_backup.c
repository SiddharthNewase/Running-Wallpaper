#include <windows.h>
#include <commdlg.h>
#include <stdio.h>

#define APP_NAME "Running Wallpaper"
#define WINDOW_WIDTH 1040
#define WINDOW_HEIGHT 680

#define COLOR_BG       RGB(18, 18, 22)
#define COLOR_SIDEBAR  RGB(23, 23, 29)
#define COLOR_PANEL    RGB(30, 30, 38)
#define COLOR_CARD     RGB(37, 37, 46)
#define COLOR_ACCENT   RGB(75, 115, 245)
#define COLOR_TEXT     RGB(240, 240, 245)
#define COLOR_MUTED    RGB(150, 150, 165)
#define COLOR_BORDER   RGB(52, 52, 64)

static char g_selectedPath[MAX_PATH] = "";
static char g_status[256] = "Ready. No wallpaper selected.";
static RECT g_addButtonRect;

static void DrawTextStyled(
    HDC hdc,
    const char *text,
    int x,
    int y,
    int width,
    int height,
    COLORREF color,
    int fontSize,
    int bold
) {
    HFONT font = CreateFontA(
        -fontSize,
        0, 0, 0,
        bold ? FW_BOLD : FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        "Segoe UI"
    );

    HFONT oldFont = (HFONT)SelectObject(hdc, font);

    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);

    RECT rect = { x, y, x + width, y + height };

    DrawTextA(
        hdc,
        text,
        -1,
        &rect,
        DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS | DT_SINGLELINE
    );

    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

static void FillRoundedRect(
    HDC hdc,
    RECT rect,
    COLORREF color,
    int radius
) {
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);

    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    RoundRect(
        hdc,
        rect.left,
        rect.top,
        rect.right,
        rect.bottom,
        radius,
        radius
    );

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(brush);
    DeleteObject(pen);
}

static void DrawDashboard(HWND hwnd, HDC hdc) {
    RECT client;
    GetClientRect(hwnd, &client);

    int width = client.right;
    int height = client.bottom;

    HBRUSH background = CreateSolidBrush(COLOR_BG);
    FillRect(hdc, &client, background);
    DeleteObject(background);

    // Sidebar
    RECT sidebar = { 0, 0, 220, height };

    HBRUSH sidebarBrush = CreateSolidBrush(COLOR_SIDEBAR);
    FillRect(hdc, &sidebar, sidebarBrush);
    DeleteObject(sidebarBrush);

    // Branding
    DrawTextStyled(
        hdc, "RUNNING WALLPAPER",
        22, 24, 185, 32,
        COLOR_TEXT, 17, 1
    );

    DrawTextStyled(
        hdc, "DESKTOP ENVIRONMENT",
        23, 55, 180, 20,
        COLOR_MUTED, 10, 1
    );

    // Navigation
    DrawTextStyled(
        hdc, "WORKSPACE",
        23, 112, 170, 24,
        COLOR_MUTED, 10, 1
    );

    RECT activeNav = { 12, 145, 208, 190 };
    FillRoundedRect(hdc, activeNav, COLOR_CARD, 8);

    DrawTextStyled(
        hdc, "Dashboard",
        32, 145, 160, 45,
        COLOR_TEXT, 14, 1
    );

    DrawTextStyled(
        hdc, "My Wallpapers",
        32, 205, 165, 40,
        COLOR_MUTED, 13, 0
    );

    DrawTextStyled(
        hdc, "Settings",
        32, 250, 165, 40,
        COLOR_MUTED, 13, 0
    );

    // Sidebar footer
    DrawTextStyled(
        hdc, "RUNNING WALLPAPER",
        22, height - 55, 185, 22,
        COLOR_MUTED, 10, 0
    );

    DrawTextStyled(
        hdc, "Version 0.1.0",
        22, height - 32, 185, 20,
        COLOR_MUTED, 10, 0
    );

    // Main header
    DrawTextStyled(
        hdc, "Dashboard",
        252, 25, 400, 38,
        COLOR_TEXT, 24, 1
    );

    DrawTextStyled(
        hdc, "Manage your desktop wallpaper.",
        253, 64, 450, 25,
        COLOR_MUTED, 12, 0
    );

    // Main preview panel
    RECT preview = { 250, 115, width - 30, height - 160 };
    FillRoundedRect(hdc, preview, COLOR_PANEL, 12);

    DrawTextStyled(
        hdc, "WALLPAPER PREVIEW",
        275, 135, 300, 25,
        COLOR_MUTED, 11, 1
    );

    int previewCenter = (preview.left + preview.right) / 2;

    DrawTextStyled(
        hdc, "No wallpaper selected",
        previewCenter - 180,
        height / 2 - 35,
        360, 35,
        COLOR_TEXT, 20, 1
    );

    DrawTextStyled(
        hdc, "Add an MP4 video to get started.",
        previewCenter - 180,
        height / 2 + 5,
        360, 28,
        COLOR_MUTED, 12, 0
    );

    // Add wallpaper button
    g_addButtonRect.left = 275;
    g_addButtonRect.top = height - 205;
    g_addButtonRect.right = 465;
    g_addButtonRect.bottom = height - 155;

    FillRoundedRect(
        hdc,
        g_addButtonRect,
        COLOR_ACCENT,
        9
    );

    DrawTextStyled(
        hdc, "+  Add Wallpaper",
        290, height - 205,
        165, 50,
        RGB(255, 255, 255), 13, 1
    );

    // Status panel
    DrawTextStyled(
        hdc, "STATUS",
        495, height - 205, 100, 20,
        COLOR_MUTED, 10, 1
    );

    DrawTextStyled(
        hdc, g_status,
        495, height - 183,
        width - 530, 30,
        COLOR_TEXT, 11, 0
    );

    // Selected file
    if (g_selectedPath[0] != '\0') {
        DrawTextStyled(
            hdc, "SELECTED VIDEO",
            275, height - 105, 150, 20,
            COLOR_MUTED, 10, 1
        );

        DrawTextStyled(
            hdc, g_selectedPath,
            275, height - 82,
            width - 330, 28,
            COLOR_TEXT, 11, 0
        );
    }
}

static void SelectWallpaper(HWND hwnd) {
    OPENFILENAMEA dialog = {0};

    char filePath[MAX_PATH] = "";

    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd;
    dialog.lpstrFilter =
        "MP4 Videos\0*.mp4\0"
        "Video Files\0*.mp4;*.m4v;*.mov\0"
        "All Files\0*.*\0";

    dialog.lpstrFile = filePath;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrTitle = "Select a Wallpaper Video";
    dialog.Flags =
        OFN_EXPLORER |
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST |
        OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&dialog)) {
        lstrcpynA(
            g_selectedPath,
            filePath,
            MAX_PATH
        );

        lstrcpynA(
            g_status,
            "Video selected. Playback engine is not connected yet.",
            sizeof(g_status)
        );

        InvalidateRect(hwnd, NULL, TRUE);
    }
}

static LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
) {
    switch (message) {

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            DrawDashboard(hwnd, hdc);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONUP: {
            POINT point = {
                (LONG)LOWORD(lParam),
                (LONG)HIWORD(lParam)
            };

            if (PtInRect(&g_addButtonRect, point)) {
                SelectWallpaper(hwnd);
            }

            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcA(
                hwnd,
                message,
                wParam,
                lParam
            );
    }
}

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow
) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    const char CLASS_NAME[] = "RunningWallpaperWindow";

    WNDCLASSA wc = {0};

    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;

    if (!RegisterClassA(&wc)) {
        return 1;
    }

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        APP_NAME,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {0};

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return (int)msg.wParam;
}
