// 路线 B 骨架主程序：Win32 + Direct2D
// 功能：本地 CSV(K线) -> 指标(MA/MACD/VOL) -> 多 pane 渲染 -> 滚轮缩放/拖拽平移/十字光标
#include <windows.h>
#include <windowsx.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>
#include "KLineData.h"
#include "ChartView.h"
#include "Renderer.h"
#include "LocalDataLoader.h"

static Renderer             g_renderer;
static ChartView            g_view;
static KLineSeries          g_bars;
static std::vector<float>   g_ma5, g_ma10, g_ma20;
static indicator::MACDResult g_macd;

static int g_clientW = 1280;
static int g_clientH = 720;

struct PaneRect { float top, bottom; };
static PaneRect g_mainPane, g_volPane, g_macdPane;

static bool g_dragging  = false;
static int  g_dragLastX = 0;

// 右侧价格轴 / 底部时间轴占位
static const float kAxisRight  = 64.f;
static const float kAxisBottom = 20.f;

// 右键框选缩放状态
static bool g_selDragging = false;
static int  g_selStartX = 0, g_selStartY = 0;
static int  g_selCurX   = 0, g_selCurY   = 0;

static D2D1_COLOR_F Col(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}

// 中国习惯：涨红跌绿
static const D2D1_COLOR_F kBg    = Col(18, 20, 26);
static const D2D1_COLOR_F kGrid  = Col(40, 44, 54);
static const D2D1_COLOR_F kUp    = Col(230, 60, 60);
static const D2D1_COLOR_F kDown  = Col(0, 180, 120);
static const D2D1_COLOR_F kText  = Col(200, 205, 215);
static const D2D1_COLOR_F kCross = Col(150, 150, 160);
static const D2D1_COLOR_F kMa5   = Col(255, 220, 120);
static const D2D1_COLOR_F kMa10  = Col(120, 200, 255);
static const D2D1_COLOR_F kMa20  = Col(220, 130, 255);

static std::string GetExeDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring ws(buf);
    size_t pos = ws.find_last_of(L"\\/");
    std::wstring dir = (pos == std::wstring::npos) ? L"." : ws.substr(0, pos);
    int len = WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(len > 0 ? len - 1 : 0), '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, &s[0], len, nullptr, nullptr);
    return s;
}

static void GenerateFakeData(int count) {
    g_bars.clear();
    float price = 100.f;
    unsigned seed = 12345u;
    for (int i = 0; i < count; ++i) {
        seed = seed * 1103515245u + 12345u;
        float rnd = (float)((seed >> 16) & 0x7fff) / 32767.f;
        float drift = (rnd - 0.5f) * 4.f;
        Bar b;
        b.time  = 1700000000LL + (int64_t)i * 86400LL;
        b.open  = price;
        b.close = (price + drift > 1.f) ? price + drift : 1.f;
        b.high  = ((b.open > b.close) ? b.open : b.close) + rnd * 1.5f;
        b.low   = ((b.open < b.close) ? b.open : b.close) - (1.f - rnd) * 1.5f;
        b.volume = 1000.f + rnd * 5000.f;
        g_bars.push_back(b);
        price = b.close;
    }
}

static void UpdateIndicators() {
    g_ma5  = indicator::MA(g_bars, 5);
    g_ma10 = indicator::MA(g_bars, 10);
    g_ma20 = indicator::MA(g_bars, 20);
    g_macd = indicator::CalcMACD(g_bars);
}

static void FormatDate(int64_t t, wchar_t* buf, size_t n) {
    if (t > 10000000LL && t < 100000000LL) {          // YYYYMMDD
        int y = (int)(t / 10000);
        int m = (int)((t / 100) % 100);
        int d = (int)(t % 100);
        swprintf_s(buf, n, L"%04d-%02d-%02d", y, m, d);
    } else {                                           // Unix 秒
        time_t tt = (time_t)t;
        struct tm tmv{};
        localtime_s(&tmv, &tt);
        swprintf_s(buf, n, L"%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    }
}

static float ValueToY(float v, float vmin, float vmax, float top, float bottom) {
    if (vmax <= vmin) vmax = vmin + 1.f;
    return bottom - (v - vmin) / (vmax - vmin) * (bottom - top);
}

// 三 pane 布局：主图(K线) / VOL / MACD
static void LayoutPanes(int w, int h) {
    const float gap = 4.f;
    float plotW  = (float)w - kAxisRight;
    float usable = (float)h - kAxisBottom;

    g_mainPane.top    = 0.f;
    g_mainPane.bottom = usable * 0.56f;
    g_volPane.top     = g_mainPane.bottom + gap;
    g_volPane.bottom  = usable * 0.72f;
    g_macdPane.top    = g_volPane.bottom + gap;
    g_macdPane.bottom = usable - gap;

    g_view.SetPlotRect(0.f, g_mainPane.top, plotW, g_mainPane.bottom);
}

static void DrawVolPane(int first, int last, float barW, float drawW) {
    float maxVol = 1.f;
    for (int i = first; i <= last; ++i) maxVol = std::max(maxVol, g_bars[i].volume);

    g_renderer.PushClip(0, g_volPane.top, (float)g_clientW, g_volPane.bottom);
    float half = drawW * 0.5f;
    for (int i = first; i <= last; ++i) {
        const Bar& b = g_bars[i];
        float cx = g_view.IndexToX((float)i);
        if (cx < -barW || cx > (float)g_clientW + barW) continue;
        float yTop = ValueToY(b.volume, 0.f, maxVol, g_volPane.top, g_volPane.bottom);
        bool up = b.close >= b.open;
        g_renderer.FillRect(cx - half, yTop, cx + half, g_volPane.bottom, up ? kUp : kDown);
    }
    g_renderer.DrawTextAt(4, g_volPane.top + 1, L"VOL", kText);
    g_renderer.PopClip();
}

static void DrawMacdPane(int first, int last, float barW, float drawW) {
    float vmin = 0.f, vmax = 0.f;
    for (int i = first; i <= last; ++i) {
        if (i >= (int)g_macd.macd.size()) continue;
        vmin = std::min(std::min(vmin, g_macd.dif[i]), std::min(g_macd.dea[i], g_macd.macd[i]));
        vmax = std::max(std::max(vmax, g_macd.dif[i]), std::max(g_macd.dea[i], g_macd.macd[i]));
    }
    if (vmax <= vmin) { vmin = -1.f; vmax = 1.f; }

    g_renderer.PushClip(0, g_macdPane.top, (float)g_clientW, g_macdPane.bottom);
    float y0 = ValueToY(0.f, vmin, vmax, g_macdPane.top, g_macdPane.bottom);
    g_renderer.DrawLine(0, y0, (float)g_clientW, y0, kGrid, 1.f);

    float half = drawW * 0.5f;
    for (int i = first; i <= last; ++i) {
        if (i >= (int)g_macd.macd.size()) continue;
        float cx = g_view.IndexToX((float)i);
        float yv = ValueToY(g_macd.macd[i], vmin, vmax, g_macdPane.top, g_macdPane.bottom);
        float t = std::min(yv, y0);
        float bb = std::max(yv, y0);
        if (bb - t < 1.f) bb = t + 1.f;
        g_renderer.FillRect(cx - half, t, cx + half, bb,
                            g_macd.macd[i] >= 0.f ? kUp : kDown);
    }

    auto drawLine = [&](const std::vector<float>& vals, D2D1_COLOR_F c) {
        std::vector<D2D1_POINT_2F> pts;
        for (int i = first; i <= last; ++i) {
            if (i < (int)vals.size() && IsValid(vals[i]))
                pts.push_back(D2D1::Point2F(g_view.IndexToX((float)i),
                                            ValueToY(vals[i], vmin, vmax,
                                                     g_macdPane.top, g_macdPane.bottom)));
        }
        g_renderer.DrawPolyline(pts, c, 1.f);
    };
    drawLine(g_macd.dif, kMa5);
    drawLine(g_macd.dea, kMa10);
    g_renderer.DrawTextAt(4, g_macdPane.top + 1, L"MACD(12,26,9)  DIF/DEA", kText);
    g_renderer.PopClip();
}

static void DrawChart() {
    float w = (float)g_clientW;
    float h = (float)g_clientH;
    g_renderer.FillRect(0, 0, w, h, kBg);

    int first = g_view.FirstVisibleIndex();
    int last  = g_view.LastVisibleIndex();
    if (last < first) return;

    // 主图网格 + 右侧价格刻度
    for (int i = 0; i <= 4; ++i) {
        float y = g_mainPane.top + (g_mainPane.bottom - g_mainPane.top) * (float)i / 4.f;
        g_renderer.DrawLine(0, y, w - kAxisRight, y, kGrid, 1.f);
        wchar_t pb[32];
        swprintf_s(pb, L"%.2f", g_view.YToPrice(y));
        g_renderer.DrawTextAt(w - kAxisRight + 4.f, y - 7.f, pb, kText);
    }
    // 右侧轴分隔线
    g_renderer.DrawLine(w - kAxisRight, 0, w - kAxisRight, (float)g_clientH - kAxisBottom, kGrid, 1.f);

    float barW  = g_view.BarWidth();
    float drawW = (barW - 1.f > 1.f) ? barW - 1.f : 1.f;

    // 主图裁剪（对应 IntersectClipRect）
    g_renderer.PushClip(0, g_mainPane.top, w, g_mainPane.bottom);

    // K 线（只画可见区）
    for (int i = first; i <= last; ++i) {
        const Bar& b = g_bars[i];
        float cx = g_view.IndexToX((float)i);
        if (cx < -barW || cx > w + barW) continue;
        g_renderer.DrawKLine(cx,
                             g_view.PriceToY(b.open),
                             g_view.PriceToY(b.close),
                             g_view.PriceToY(b.high),
                             g_view.PriceToY(b.low),
                             drawW, kUp, kDown, true);
    }

    // MA
    auto drawMA = [&](const std::vector<float>& vals, D2D1_COLOR_F c) {
        std::vector<D2D1_POINT_2F> pts;
        for (int i = first; i <= last; ++i) {
            if (i < (int)vals.size() && IsValid(vals[i]))
                pts.push_back(D2D1::Point2F(g_view.IndexToX((float)i),
                                            g_view.PriceToY(vals[i])));
        }
        g_renderer.DrawPolyline(pts, c, 1.f);
    };
    drawMA(g_ma5, kMa5);
    drawMA(g_ma10, kMa10);
    drawMA(g_ma20, kMa20);

    g_renderer.PopClip();

    // 子图
    DrawVolPane(first, last, barW, drawW);
    DrawMacdPane(first, last, barW, drawW);

    // pane 分隔线
    g_renderer.DrawLine(0, g_volPane.top - 2.f, w - kAxisRight, g_volPane.top - 2.f, kGrid, 1.f);
    g_renderer.DrawLine(0, g_macdPane.top - 2.f, w - kAxisRight, g_macdPane.top - 2.f, kGrid, 1.f);

    // 底部时间轴刻度
    {
        float plotW = w - kAxisRight;
        int step = std::max(1, (int)std::ceil(96.f / (barW > 1.f ? barW : 1.f)));
        int idx = (first / step) * step;
        if (idx < first) idx += step;
        float ty = (float)g_clientH - kAxisBottom + 2.f;
        for (; idx <= last; idx += step) {
            float x = g_view.IndexToX((float)idx);
            if (x < 0.f || x > plotW) continue;
            g_renderer.DrawLine(x, g_macdPane.bottom, x, g_macdPane.bottom + 3.f, kGrid, 1.f);
            wchar_t db[32];
            FormatDate(g_bars[idx].time, db, 32);
            g_renderer.DrawTextAt(x - 34.f, ty, db, kText);
        }
    }

    // 十字光标（垂直线贯穿全部 pane）
    if (g_view.HasCrosshair()) {
        float cx = g_view.CrossX();
        float cy = g_view.CrossY();
        g_renderer.DrawLine(cx, 0, cx, h, kCross, 1.f);
        if (cy >= g_mainPane.top && cy <= g_mainPane.bottom)
            g_renderer.DrawLine(0, cy, w, cy, kCross, 1.f);

        int idx = g_view.CrossIndex();
        if (idx >= 0 && idx < (int)g_bars.size()) {
            const Bar& b = g_bars[idx];
            wchar_t buf[256];
            swprintf_s(buf, L"Date %lld   O %.2f   H %.2f   L %.2f   C %.2f   V %.0f",
                       (long long)b.time, b.open, b.high, b.low, b.close, b.volume);
            g_renderer.DrawTextAt(8, 22, buf, kText);
        }
    }

    // 框选矩形（右键拖拽）
    if (g_selDragging) {
        float x1 = (float)((g_selStartX < g_selCurX) ? g_selStartX : g_selCurX);
        float x2 = (float)((g_selStartX < g_selCurX) ? g_selCurX : g_selStartX);
        float y1 = (float)((g_selStartY < g_selCurY) ? g_selStartY : g_selCurY);
        float y2 = (float)((g_selStartY < g_selCurY) ? g_selCurY : g_selStartY);
        g_renderer.FillRect(x1, y1, x2, y2, Col(100, 160, 255, 0.18f));
        g_renderer.DrawRect(x1, y1, x2, y2, Col(120, 180, 255, 0.9f), 1.f);
    }

    wchar_t info[240];
    swprintf_s(info, L"bars=%zu  visible=[%d..%d]  barWidth=%.1f   滚轮=缩放  左拖=平移  右拖=框选缩放",
               g_bars.size(), first, last, barW);
    g_renderer.DrawTextAt(8, 4.f, info, kText);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        g_clientW = LOWORD(lp);
        g_clientH = HIWORD(lp);
        g_renderer.Resize((UINT)g_clientW, (UINT)g_clientH);
        g_view.SetViewport(g_clientW, g_clientH);
        LayoutPanes(g_clientW, g_clientH);
        g_view.RecalcPriceRange();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_MOUSEWHEEL: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        float factor = (delta > 0) ? 1.15f : (1.f / 1.15f);
        g_view.ZoomAtPixel((float)pt.x, factor);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_LBUTTONDOWN:
        g_dragging = true;
        g_dragLastX = GET_X_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        g_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_RBUTTONDOWN:
        g_selDragging = true;
        g_selStartX = g_selCurX = GET_X_LPARAM(lp);
        g_selStartY = g_selCurY = GET_Y_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_RBUTTONUP:
        if (g_selDragging) {
            g_selDragging = false;
            int x1 = g_selStartX;
            int x2 = g_selCurX;
            int dxSel = x2 - x1;
            if (dxSel > 8 || dxSel < -8) {
                float i0 = g_view.XToIndex((float)((x1 < x2) ? x1 : x2));
                float i1 = g_view.XToIndex((float)((x1 < x2) ? x2 : x1));
                g_view.ZoomToIndexRange(i0, i1);
            }
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);
        if (g_selDragging) {
            g_selCurX = x;
            g_selCurY = y;
        } else if (g_dragging) {
            int dx = x - g_dragLastX;
            g_dragLastX = x;
            g_view.PanByPixels((float)dx);
        } else {
            g_view.SetCrosshair((float)x, (float)y);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        g_renderer.Begin();
        DrawChart();
        g_renderer.End();
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    std::string csvPath = GetExeDir() + "\\data\\sh000001_daily.csv";
    if (!LoadBaostockCsv(csvPath, g_bars)) {
        GenerateFakeData(500);
        MessageBoxA(nullptr, ("CSV load failed: " + csvPath).c_str(), "Data", MB_ICONWARNING);
    }
    UpdateIndicators();

    g_view.SetData(&g_bars);
    g_view.SetViewport(g_clientW, g_clientH);
    LayoutPanes(g_clientW, g_clientH);
    g_view.ShowLastBars(120);

    const wchar_t* cls = L"KLineChartWnd";
    WNDCLASS wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, cls, L"KLine Engine (Route B / Direct2D + 3 Panes)",
                               WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               1280, 720, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    if (!g_renderer.Init(hwnd)) {
        MessageBox(hwnd, L"Direct2D 初始化失败", L"Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    g_renderer.Shutdown();
    return 0;
}
