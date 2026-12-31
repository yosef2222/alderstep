// Win32 desktop bridge. The caller pumps messages on the context's own thread.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdlib.h>
#include "drawing.h"

static const WCHAR class_name[] = L"AlderstepWindow";
static ATOM registered;
static HWND window;
static HDC dc;
static HGLRC context;
static HANDLE timer;
static uint32_t pressed;
static bool quitting;
static uint8_t *viewport;
static const DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

static uint32_t key_bit(WPARAM key) {
    switch (key) {
    case VK_ESCAPE: return 1;
    case VK_LEFT: case 'A': return 2;
    case VK_RIGHT: case 'D': return 4;
    case VK_UP: case 'W': return 8;
    case VK_DOWN: case 'S': return 16;
    case VK_SPACE: return 32;
    case VK_SHIFT: return 64;
    case VK_TAB: return 128;
    case 'R': return 256;
    case 'T': return 512;
    case 'P': return 1024;
    case VK_OEM_PERIOD: return 2048;
    case 'Q': return 4096;
    case 'E': return 8192;
    case VK_F2: return 16384;
    case 'Z': return 32768;
    case 'Y': return 65536;
    case VK_F5: return 131072;
    default: return 0;
    }
}

static LRESULT CALLBACK events(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CLOSE: quitting = true; return 0;
    case WM_GETMINMAXINFO: {
        RECT r = {0, 0, 640, 480};
        AdjustWindowRect(&r, style, FALSE);
        MINMAXINFO *limits = (MINMAXINFO *)l;
        limits->ptMinTrackSize.x = r.right - r.left;
        limits->ptMinTrackSize.y = r.bottom - r.top;
        return 0;
    }
    case WM_SIZE:
        if (w != SIZE_MINIMIZED && LOWORD(l) && HIWORD(l)) {
            width = LOWORD(l);
            height = HIWORD(l);
        }
        return 0;
    case WM_KILLFOCUS: keys = pressed = 0; return 0;
    case WM_KEYDOWN: keys |= key_bit(w); pressed |= key_bit(w); return 0;
    case WM_KEYUP: keys &= ~key_bit(w); return 0;
    case WM_LBUTTONDOWN:
        click_x = (short)LOWORD(l);
        click_y = (short)HIWORD(l);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

void ald_close(void) {
    if (context) {
        if (wglGetCurrentContext() == context) {
            if (font) glDeleteLists(font, 128);
            wglMakeCurrent(NULL, NULL);
        }
        wglDeleteContext(context);
    }
    if (dc) ReleaseDC(window, dc);
    if (window) DestroyWindow(window);
    if (registered) UnregisterClassW(class_name, GetModuleHandleW(NULL));
    if (timer) CloseHandle(timer);
    free(viewport);
    viewport = NULL;
    timer = NULL;
    context = NULL;
    dc = NULL;
    window = NULL;
    registered = 0;
    font = keys = pressed = 0;
    target_w = target_h = width = height = 0;
    quitting = offscreen = false;
}

bool ald_open(int w, int h) {
    if (window || w <= 0 || h <= 0 || w > 32767 || h > 32767) return false;
    WNDCLASSW cls = {
        .style = CS_OWNDC, .lpfnWndProc = events,
        .hInstance = GetModuleHandleW(NULL), .lpszClassName = class_name,
        .hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512))
    };
    RECT r = {0, 0, w, h};
    if (!AdjustWindowRect(&r, style, FALSE)) return false;
    registered = RegisterClassW(&cls);
    if (!registered) return false;
    window = CreateWindowExW(0, class_name, L"Alderstep   /   Field trials", style,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
        NULL, NULL, cls.hInstance, NULL);
    if (!window || !(dc = GetDC(window))) goto failed;
    PIXELFORMATDESCRIPTOR request = {
        .nSize = sizeof(request), .nVersion = 1,
        .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        .iPixelType = PFD_TYPE_RGBA, .cColorBits = 24, .cDepthBits = 24
    };
    int format = ChoosePixelFormat(dc, &request);
    if (!format || !SetPixelFormat(dc, format, &request)) goto failed;
    context = wglCreateContext(dc);
    if (!context || !wglMakeCurrent(dc, context)) goto failed;
    font = glGenLists(128);
    HGDIOBJ original = SelectObject(dc, GetStockObject(ANSI_FIXED_FONT));
    BOOL ready = original && font && wglUseFontBitmapsW(dc, 32, 95, font + 32);
    if (original) SelectObject(dc, original);
    if (!ready || glGetError() != GL_NO_ERROR) goto failed;
    timer = CreateWaitableTimerW(NULL, FALSE, NULL);
    if (!GetClientRect(window, &r)) goto failed;
    width = r.right;
    height = r.bottom;
#ifndef ALD_HIDDEN_TEST
    ShowWindow(window, SW_SHOWNORMAL);
#endif
    return true;
failed:
    ald_close();
    return false;
}

uint32_t ald_poll(void) {
    MSG msg;
    click_x = click_y = -1;
    while (PeekMessageW(&msg, window, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) quitting = true;
        DispatchMessageW(&msg);
    }
    uint32_t result = quitting ? 1 : keys | pressed;
    pressed = 0;
    return result;
}

void ald_request_close(void) { PostMessageW(window, WM_CLOSE, 0, 0); }
void ald_test_click(int x, int y) {
    PostMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
}
void ald_resize(int w, int h) {
    if (w <= 0 || h <= 0 || w > 32767 || h > 32767) return;
    RECT r = {0, 0, w, h};
    if (AdjustWindowRect(&r, style, FALSE))
        SetWindowPos(window, NULL, 0, 0, r.right - r.left, r.bottom - r.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

uint64_t ald_now_us(void) {
    LARGE_INTEGER now, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    uint64_t n = now.QuadPart, hz = frequency.QuadPart;
    return n / hz * 1000000 + n % hz * 1000000 / hz;
}

void ald_wait_us(uint64_t us) {
    if (!us) return;
    LARGE_INTEGER due;
    due.QuadPart = -10 * (LONGLONG)us;
    if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE))
        WaitForSingleObject(timer, INFINITE);
    else Sleep((DWORD)((us + 999) / 1000));
}

// Keep the editor usable on the system OpenGL 1.1 driver without extensions.
// The back buffer holds the preview until it is copied into the inspector.
bool ald_target(int w, int h) {
    if (w <= 0 || h <= 0 || w > width || h > height || offscreen) return false;
    if (w != target_w || h != target_h) {
        uint8_t *pixels = realloc(viewport, (size_t)w * h * 4);
        if (!pixels) return false;
        viewport = pixels;
        target_w = w;
        target_h = h;
    }
    offscreen = true;
    return true;
}

void ald_composite(int x, int y, uint32_t background) {
    if (!offscreen) return;
    glReadPixels(0, 0, target_w, target_h, GL_RGBA, GL_UNSIGNED_BYTE, viewport);
    offscreen = false;
    ald_begin(background, 0, 0, 1, 0);
    ui_projection();
    glRasterPos2i(x, y + target_h);
    glDrawPixels(target_w, target_h, GL_RGBA, GL_UNSIGNED_BYTE, viewport);
}

void ald_present(void) { SwapBuffers(dc); }
