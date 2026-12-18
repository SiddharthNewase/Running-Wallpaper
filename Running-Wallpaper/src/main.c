#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <wchar.h>

#include "video/video_player.h"
#include "video/d3d_renderer.h"

static VideoPlayer *g_player = NULL;
static D3DRenderer *g_renderer = NULL;

static ULONGLONG g_nextFrameTime = 0;
static HWND g_desktopHost = NULL;

static BOOL PrepareDesktopHost(void)
{
    HWND progman = FindWindowW(L"Progman", NULL);

    if (progman == NULL) {
        return FALSE;
    }

    g_desktopHost = progman;

    return TRUE;
}

static LRESULT CALLBACK TestWindowProcedure(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (message) {

        case WM_TIMER:

            if (g_player == NULL || g_renderer == NULL) {
                return 0;
            }

            if (!g_player->playing) {
                return 0;
            }

            if (GetTickCount64() < g_nextFrameTime) {
                return 0;
            }

            if (VideoPlayer_ReadFrame(g_player)) {

                if (D3DRenderer_UploadFrame(
                    g_renderer,
                    g_player->frameBuffer,
                    g_player->frameBufferSize,
                    g_player->frameStride
                )) {
                    D3DRenderer_Present(g_renderer);
                }

                ULONGLONG frameDelay =
                    (ULONGLONG)(g_player->frameDuration / 10000);

                if (frameDelay < 1) {
                    frameDelay = 33;
                }

                g_nextFrameTime = GetTickCount64() + frameDelay;
            }

            return 0;

case WM_KEYDOWN:

    if (wParam == VK_SPACE && g_player != NULL) {

        if (g_player->playing) {
            VideoPlayer_Pause(g_player);
        } else {
            VideoPlayer_Play(g_player);

            g_nextFrameTime =
                GetTickCount64() + 33;
        }

        return 0;
    }

    if (wParam == VK_ESCAPE) {
        DestroyWindow(window);
        return 0;
        
    }

    return DefWindowProcW(
        window,
        message,
        wParam,
        lParam
    );

        case WM_DESTROY:
            KillTimer(window, 1);
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(
                window,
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
)

{
    (void)nCmdShow;
    (void)hPrevInstance;
    (void)lpCmdLine;

    OPENFILENAMEW fileDialog = {0};
    wchar_t filePath[MAX_PATH] = {0};

    fileDialog.lStructSize = sizeof(fileDialog);
    fileDialog.lpstrFilter =
        L"MP4 Video Files (*.mp4)\0*.mp4\0All Files (*.*)\0*.*\0";
    fileDialog.lpstrFile = filePath;
    fileDialog.nMaxFile = MAX_PATH;
    fileDialog.Flags =
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&fileDialog)) {
        return 0;
    }

    VideoPlayer player = {0};

    if (!VideoPlayer_Initialize(&player)) {
        MessageBoxW(NULL,
            L"Media Foundation initialization failed.",
            L"Running Wallpaper",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!VideoPlayer_Load(&player, filePath)) {
        VideoPlayer_Shutdown(&player);

        MessageBoxW(NULL,
            L"Unable to load the video.",
            L"Running Wallpaper",
            MB_OK | MB_ICONERROR);
        return 1;
    }

if (!VideoPlayer_Play(&player)) {

    MessageBoxW(
        NULL,
        L"VideoPlayer_Play() failed.",
        L"Diagnostic Error",
        MB_OK | MB_ICONERROR
    );

    VideoPlayer_Shutdown(&player);
    return 1;
}

if (!VideoPlayer_ReadFrame(&player)) {

    MessageBoxW(
        NULL,
        L"VideoPlayer_ReadFrame() failed.",
        L"Diagnostic Error",
        MB_OK | MB_ICONERROR
    );

    VideoPlayer_Shutdown(&player);
    return 1;
}

    WNDCLASSW windowClass = {0};

    windowClass.lpfnWndProc = TestWindowProcedure;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = L"RunningWallpaperCombinedTest";
    windowClass.hCursor =
        LoadCursorW(NULL, MAKEINTRESOURCEW(32512));

if (!RegisterClassW(&windowClass)) {
    DWORD error = GetLastError();

    wchar_t message[256];

    swprintf(
        message,
        256,
        L"Window class registration failed.\n\nWindows error: %lu",
        error
    );

    MessageBoxW(
        NULL,
        message,
        L"Running Wallpaper - Diagnostic",
        MB_OK | MB_ICONERROR
    );

    VideoPlayer_Shutdown(&player);
    return 1;
}
if (!PrepareDesktopHost()) {

    MessageBoxW(
        NULL,
        L"Unable to locate the Windows desktop WorkerW window.",
        L"Running Wallpaper - Desktop Integration",
        MB_OK | MB_ICONERROR
    );

    VideoPlayer_Shutdown(&player);
    return 1;
}


if (!PrepareDesktopHost()) {
    MessageBoxW(
        NULL,
        L"Could not locate the Windows desktop.",
        L"Running Wallpaper",
        MB_OK | MB_ICONERROR
    );
    return 1;
}

HWND window = CreateWindowExW(
    WS_EX_NOACTIVATE,
    windowClass.lpszClassName,
    L"Running Wallpaper",
    WS_POPUP | WS_VISIBLE,
    0,
    0,
    GetSystemMetrics(SM_CXSCREEN),
    GetSystemMetrics(SM_CYSCREEN),
    NULL,
    NULL,
    hInstance,
    NULL
);

if (window == NULL) {
    MessageBoxW(
        NULL,
        L"Failed to create desktop wallpaper window.",
        L"Running Wallpaper",
        MB_OK | MB_ICONERROR
    );
    return 1;
}

ShowWindow(window, SW_SHOW);
UpdateWindow(window);

UpdateWindow(window);
    D3DRenderer renderer = {0};
    g_player = &player;
    g_renderer = &renderer;

    if (!D3DRenderer_Initialize(&renderer, window)) {
        D3DRenderer_Shutdown(&renderer);
        DestroyWindow(window);
        VideoPlayer_Shutdown(&player);

        MessageBoxW(NULL,
            L"Direct3D initialization failed.",
            L"Running Wallpaper",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!D3DRenderer_CreateVideoTexture(
        &renderer,
        player.videoWidth,
        player.videoHeight
    )) {
        D3DRenderer_Shutdown(&renderer);
        DestroyWindow(window);
        VideoPlayer_Shutdown(&player);

        MessageBoxW(NULL,
            L"Unable to create the video texture.",
            L"Running Wallpaper",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!D3DRenderer_UploadFrame(
        &renderer,
        player.frameBuffer,
        player.frameBufferSize,
        player.frameStride
    )) {
        D3DRenderer_Shutdown(&renderer);
        DestroyWindow(window);
        VideoPlayer_Shutdown(&player);

        MessageBoxW(NULL,
            L"Unable to upload the decoded frame to the GPU.\n\n"
            L"Check the video frame stride and buffer size.",
            L"Running Wallpaper",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    D3DRenderer_Present(&renderer);
    ULONGLONG firstFrameDelay =
    (ULONGLONG)(player.frameDuration / 10000);

    if (firstFrameDelay < 1) {
        firstFrameDelay = 33;
    }

    g_nextFrameTime = GetTickCount64() + firstFrameDelay;

    SetTimer(window, 1, 5, NULL);

    MSG message;

    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    g_player = NULL;
    g_renderer = NULL;

    D3DRenderer_Shutdown(&renderer);
    VideoPlayer_Shutdown(&player);

    return (int)message.wParam;
}