#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <shellapi.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "windowscodecs.lib")

using Microsoft::WRL::ComPtr;

namespace {
constexpr wchar_t kClassName[] = L"RadialLauncherWindow";
constexpr int kWindowSize = 760;
constexpr float kPi = 3.14159265358979323846f;
constexpr UINT kToggleHotkey = 1;

struct MenuItem {
    const wchar_t* label;
    const wchar_t* command;
    const wchar_t* iconFilename;
    ComPtr<ID2D1Bitmap> bitmap;
};

// App Launcher Mode Items (8 items)
std::array<MenuItem, 8> kApps{{
    {L"Chrome", L"chrome", L"icons/chrome.png", nullptr},
    {L"Spotify", L"spotify", L"icons/spotify.png", nullptr},
    {L"Steam", L"steam", L"icons/steam.png", nullptr},
    {L"Explorer", L"explorer", L"icons/explorer.png", nullptr},
    {L"Task Manager", L"taskmgr", L"icons/taskmgr.png", nullptr},
    {L"Edge", L"msedge", L"icons/msedge.png", nullptr},
    {L"Terminal", L"wt", L"icons/wt.png", nullptr},
    {L"Settings", L"ms-settings:", L"icons/settings.png", nullptr}
}};

// Media Controller Mode Items (4 items)
std::array<MenuItem, 4> kMediaItems{{
    {L"Play / Pause", L"playpause", L"icons/playpause.png", nullptr},
    {L"Next Track", L"next", L"icons/next.png", nullptr},
    {L"Prev Track", L"prev", L"icons/prev.png", nullptr},
    {L"Like Song", L"like", L"icons/like.png", nullptr}
}};

HWND g_hwnd = nullptr;
bool g_isMediaMode = false;
int g_hoverIndex = 0;

ComPtr<ID2D1Factory> g_d2dFactory;
ComPtr<IWICImagingFactory> g_wicFactory;
ComPtr<ID2D1HwndRenderTarget> g_renderTarget;
ComPtr<ID2D1SolidColorBrush> g_segmentBrush;
ComPtr<ID2D1SolidColorBrush> g_outlineBrush;
ComPtr<ID2D1SolidColorBrush> g_textBrush;
ComPtr<ID2D1SolidColorBrush> g_centerBrush;
ComPtr<ID2D1SolidColorBrush> g_mediaAccentBrush;

ComPtr<IDWriteFactory> g_writeFactory;
ComPtr<IDWriteTextFormat> g_labelFormat;
ComPtr<IDWriteTextFormat> g_centerFormat;

D2D1_COLOR_F Color(BYTE r, BYTE g, BYTE b, BYTE a = 255) {
    return D2D1::ColorF(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

ComPtr<ID2D1Bitmap> LoadBitmapFromFile(ID2D1HwndRenderTarget* renderTarget, const wchar_t* uri) {
    if (!g_wicFactory || !renderTarget) return nullptr;
    ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(g_wicFactory->CreateDecoderFromFilename(uri, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))) return nullptr;
    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame))) return nullptr;
    ComPtr<IWICFormatConverter> converter;
    if (FAILED(g_wicFactory->CreateFormatConverter(&converter))) return nullptr;
    if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeMedianCut))) return nullptr;
    
    ComPtr<ID2D1Bitmap> bitmap;
    if (FAILED(renderTarget->CreateBitmapFromWicBitmap(converter.Get(), &bitmap))) return nullptr;
    return bitmap;
}

void DiscardDeviceResources() {
    g_renderTarget.Reset();
    g_segmentBrush.Reset();
    g_outlineBrush.Reset();
    g_textBrush.Reset();
    g_centerBrush.Reset();
    g_mediaAccentBrush.Reset();

    for (auto& app : kApps) app.bitmap.Reset();
    for (auto& media : kMediaItems) media.bitmap.Reset();
}

HRESULT CreateDeviceResources() {
    if (g_renderTarget) return S_OK;

    RECT rc{};
    GetClientRect(g_hwnd, &rc);
    const auto size = D2D1::SizeU(
        static_cast<UINT32>(rc.right - rc.left),
        static_cast<UINT32>(rc.bottom - rc.top));

    HRESULT hr = g_d2dFactory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(g_hwnd, size),
        &g_renderTarget);
    if (FAILED(hr)) return hr;

    if (FAILED(hr = g_renderTarget->CreateSolidColorBrush(Color(220, 225, 235), &g_segmentBrush))) return hr;
    if (FAILED(hr = g_renderTarget->CreateSolidColorBrush(Color(45, 50, 65), &g_outlineBrush))) return hr;
    if (FAILED(hr = g_renderTarget->CreateSolidColorBrush(Color(20, 24, 32), &g_textBrush))) return hr;
    if (FAILED(hr = g_renderTarget->CreateSolidColorBrush(Color(15, 18, 25, 200), &g_centerBrush))) return hr;
    if (FAILED(hr = g_renderTarget->CreateSolidColorBrush(Color(220, 90, 140), &g_mediaAccentBrush))) return hr;

    for (auto& app : kApps) {
        app.bitmap = LoadBitmapFromFile(g_renderTarget.Get(), app.iconFilename);
    }
    for (auto& media : kMediaItems) {
        media.bitmap = LoadBitmapFromFile(g_renderTarget.Get(), media.iconFilename);
    }

    return S_OK;
}

void DrawTextCentered(const wchar_t* text, IDWriteTextFormat* format,
                      const D2D1_RECT_F& rect, ID2D1Brush* brush) {
    if (!g_renderTarget) return;
    g_renderTarget->DrawText(
        text, static_cast<UINT32>(wcslen(text)), format, rect, brush,
        D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
}

void DrawWheel() {
    if (FAILED(CreateDeviceResources())) return;

    const float cx = kWindowSize / 2.0f;
    const float cy = kWindowSize / 2.0f;
    const float outerR = 345.0f;
    const float innerR = 158.0f;

    const int count = g_isMediaMode ? static_cast<int>(kMediaItems.size()) : static_cast<int>(kApps.size());
    const float step = 2.0f * kPi / count;
    const float start = -kPi / 2.0f - step / 2.0f;

    g_renderTarget->BeginDraw();
    // Fully transparent clear so the native DWM blur backdrop shows through perfectly
    g_renderTarget->Clear(Color(0, 0, 0, 0));

    for (int i = 0; i < count; ++i) {
        const float a0 = start + i * step;
        const float a1 = a0 + step;
        ComPtr<ID2D1PathGeometry> geometry;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(g_d2dFactory->CreatePathGeometry(&geometry))) continue;
        if (FAILED(geometry->Open(&sink))) continue;

        const D2D1_POINT_2F p0 = {cx + outerR * cosf(a0), cy + outerR * sinf(a0)};
        const D2D1_POINT_2F p1 = {cx + outerR * cosf(a1), cy + outerR * sinf(a1)};
        const D2D1_POINT_2F q1 = {cx + innerR * cosf(a1), cy + innerR * sinf(a1)};
        const D2D1_POINT_2F q0 = {cx + innerR * cosf(a0), cy + innerR * sinf(a0)};

        sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddArc(D2D1::ArcSegment(p1, D2D1::SizeF(outerR, outerR), 0,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
        sink->AddLine(q1);
        sink->AddArc(D2D1::ArcSegment(q0, D2D1::SizeF(innerR, innerR), 0,
            D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();

        ID2D1SolidColorBrush* fill = (i == g_hoverIndex) ? g_mediaAccentBrush.Get() : g_segmentBrush.Get();
        g_renderTarget->FillGeometry(geometry.Get(), fill);
        g_renderTarget->DrawGeometry(geometry.Get(), g_outlineBrush.Get(), 3.5f);

        const float mid = (a0 + a1) / 2.0f;
        const float labelR = (outerR + innerR) / 2.0f;
        const float tx = cx + cosf(mid) * labelR;
        const float ty = cy + sinf(mid) * labelR;

        ID2D1Bitmap* bmp = g_isMediaMode ? kMediaItems[i].bitmap.Get() : kApps[i].bitmap.Get();
        if (bmp) {
            float iconSize = 44.0f;
            D2D1_RECT_F destRect = D2D1::RectF(tx - iconSize / 2.0f, ty - iconSize / 2.0f - 10, tx + iconSize / 2.0f, ty + iconSize / 2.0f - 10);
            g_renderTarget->DrawBitmap(bmp, destRect);
        }

        const D2D1_RECT_F textRect = D2D1::RectF(tx - 68, ty + 12, tx + 68, ty + 36);
        const wchar_t* labelText = g_isMediaMode ? kMediaItems[i].label : kApps[i].label;
        DrawTextCentered(labelText, g_labelFormat.Get(), textRect, g_textBrush.Get());
    }

    g_renderTarget->FillEllipse(
        D2D1::Ellipse(D2D1::Point2F(cx, cy), innerR - 5, innerR - 5),
        g_centerBrush.Get());
    
    const D2D1_RECT_F centerRect = D2D1::RectF(cx - 120, cy - 28, cx + 120, cy + 10);
    const D2D1_RECT_F hintRect = D2D1::RectF(cx - 120, cy + 12, cx + 120, cy + 42);
    
    if (g_isMediaMode) {
        DrawTextCentered(L"MEDIA CONTROL", g_centerFormat.Get(), centerRect, g_mediaAccentBrush.Get());
        DrawTextCentered(L"RIGHT-CLICK TO SWITCH", g_labelFormat.Get(), hintRect, g_segmentBrush.Get());
    } else {
        DrawTextCentered(L"QUICK SELECT", g_centerFormat.Get(), centerRect, g_segmentBrush.Get());
        DrawTextCentered(L"RIGHT-CLICK FOR MEDIA", g_labelFormat.Get(), hintRect, g_segmentBrush.Get());
    }

    const HRESULT hr = g_renderTarget->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) DiscardDeviceResources();
}

int HitTestWheel(float x, float y) {
    const float cx = kWindowSize / 2.0f;
    const float cy = kWindowSize / 2.0f;
    const float dx = x - cx;
    const float dy = y - cy;
    const float radius = sqrtf(dx * dx + dy * dy);
    if (radius < 158.0f || radius > 345.0f) return -1;

    const int count = g_isMediaMode ? static_cast<int>(kMediaItems.size()) : static_cast<int>(kApps.size());
    const float step = 2.0f * kPi / count;
    float angle = atan2f(dy, dx) + kPi / 2.0f + step / 2.0f;
    while (angle < 0) angle += 2.0f * kPi;
    while (angle >= 2.0f * kPi) angle -= 2.0f * kPi;
    return static_cast<int>(angle / step) % count;
}

void ExecuteAction(int index) {
    if (g_isMediaMode) {
        if (index < 0 || index >= static_cast<int>(kMediaItems.size())) return;
        
        WORD vkKey = 0;
        if (index == 0) vkKey = VK_MEDIA_PLAY_PAUSE;
        else if (index == 1) vkKey = VK_MEDIA_NEXT_TRACK;
        else if (index == 2) vkKey = VK_MEDIA_PREV_TRACK;

        if (index == 3) {
            keybd_event(VK_CONTROL, 0, 0, 0);
            keybd_event('L', 0, 0, 0);
            keybd_event('L', 0, KEYEVENTF_KEYUP, 0);
            keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0);
        } else if (vkKey != 0) {
            keybd_event(vkKey, 0, KEYEVENTF_EXTENDEDKEY, 0);
            keybd_event(vkKey, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
        }
    } else {
        if (index < 0 || index >= static_cast<int>(kApps.size())) return;
        ShellExecuteW(nullptr, L"open", kApps[index].command, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void SetupWindowBackdrop(HWND hwnd) {
    BOOL useDark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));

    int backdropType = 3; // Acrylic blur backdrop
    DwmSetWindowAttribute(hwnd, 38, &backdropType, sizeof(backdropType));

    MARGINS margins = {-1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
}

void CenterWindow() {
    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);
    SetWindowPos(g_hwnd, HWND_TOPMOST,
        (screenW - kWindowSize) / 2, (screenH - kWindowSize) / 2,
        kWindowSize, kWindowSize, SWP_NOACTIVATE);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        SetupWindowBackdrop(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        DrawWheel();
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        const int hit = HitTestWheel(static_cast<float>(x), static_cast<float>(y));
        if (hit != g_hoverIndex && hit >= 0) {
            g_hoverIndex = hit;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        const int count = g_isMediaMode ? static_cast<int>(kMediaItems.size()) : static_cast<int>(kApps.size());
        if (zDelta > 0) {
            g_hoverIndex = (g_hoverIndex - 1 + count) % count;
        } else {
            g_hoverIndex = (g_hoverIndex + 1) % count;
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_RBUTTONDOWN: {
        g_isMediaMode = !g_isMediaMode;
        g_hoverIndex = 0;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const int index = HitTestWheel(
            static_cast<float>(GET_X_LPARAM(lParam)),
            static_cast<float>(GET_Y_LPARAM(lParam)));
        if (index >= 0) {
            ExecuteAction(index);
        }
        ShowWindow(hwnd, SW_HIDE);
        g_isMediaMode = false;
        return 0;
    }
    case WM_KEYUP:
        if (wParam == VK_SPACE) {
            if (IsWindowVisible(hwnd)) {
                if (g_hoverIndex >= 0) {
                    ExecuteAction(g_hoverIndex);
                }
                ShowWindow(hwnd, SW_HIDE);
                g_isMediaMode = false;
            }
        }
        return 0;
    case WM_SIZE:
        DiscardDeviceResources();
        return 0;
    case WM_HOTKEY:
        if (wParam == kToggleHotkey) {
            if (IsWindowVisible(hwnd)) {
                ShowWindow(hwnd, SW_HIDE);
                g_isMediaMode = false;
            } else {
                g_isMediaMode = false;
                g_hoverIndex = 0;
                CenterWindow();
                ShowWindow(hwnd, SW_SHOWNOACTIVATE);
                SetForegroundWindow(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        return 0;
    case WM_DESTROY:
        UnregisterHotKey(hwnd, kToggleHotkey);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    (void)hr;

    if (FAILED(D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        __uuidof(ID2D1Factory),
        nullptr,
        &g_d2dFactory))) {
        return 1;
    }

    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wicFactory)))) {
        MessageBoxW(nullptr, L"Could not initialise WIC Imaging Factory.", L"Radial Launcher", MB_ICONERROR);
        return 1;
    }

    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(g_writeFactory.GetAddressOf())))) {
        MessageBoxW(nullptr, L"Could not initialise DirectWrite.", L"Radial Launcher", MB_ICONERROR);
        return 1;
    }

    g_writeFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us", &g_labelFormat);
    g_writeFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 21.0f, L"en-us", &g_centerFormat);
    if (g_labelFormat) g_labelFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (g_labelFormat) g_labelFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    if (g_centerFormat) g_centerFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (g_centerFormat) g_centerFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    WNDCLASSEXW wc{sizeof(WNDCLASSEXW)};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    if (!RegisterClassExW(&wc)) return 1;

    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        kClassName, L"Radial Launcher",
        WS_POPUP,
        0, 0, kWindowSize, kWindowSize,
        nullptr, nullptr, instance, nullptr);
    if (!g_hwnd) return 1;

    if (!RegisterHotKey(g_hwnd, kToggleHotkey, MOD_CONTROL | MOD_NOREPEAT, VK_SPACE)) {
        MessageBoxW(nullptr, L"Could not register Ctrl+Space. Another app may already use it.",
            L"Radial Launcher", MB_ICONWARNING);
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DiscardDeviceResources();
    g_labelFormat.Reset();
    g_centerFormat.Reset();
    g_writeFactory.Reset();
    g_wicFactory.Reset();
    g_d2dFactory.Reset();
    CoUninitialize();
    return static_cast<int>(msg.wParam);
}