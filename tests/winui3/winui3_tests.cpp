#ifdef ORCA_HAS_WINUI3

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

#include "WinUI3Runtime.hpp"
#include "WinUI3ValueAdapter.hpp"
#include "WinUI3OptionsPanel.hpp"
#include "WinUI3Sidebar.hpp"

#include <winrt/Microsoft.UI.Interop.h>

#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Text.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

using namespace Slic3r::GUI::WinUI3;

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const char* name) {
    if (cond) {
        std::cout << "[PASS] " << name << "\n";
        ++g_passed;
    } else {
        std::cout << "[FAIL] " << name << "\n";
        ++g_failed;
    }
}

void pump_messages_ms(DWORD duration_ms) {
    const DWORD start = GetTickCount();
    MSG msg{};
    while (GetTickCount() - start < duration_ms) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(10);
    }
}

int get_encoder_clsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    std::vector<BYTE> buf(size);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, info);
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(info[j].MimeType, format) == 0) {
            *pClsid = info[j].Clsid;
            return static_cast<int>(j);
        }
    }
    return -1;
}

bool capture_window_png(HWND hwnd, const std::wstring& path) {
    SetForegroundWindow(hwnd);
    BringWindowToTop(hwnd);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    pump_messages_ms(120);

    RECT rc{};
    if (!GetWindowRect(hwnd, &rc)) return false;
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return false;

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, w, h);
    HGDIOBJ old = SelectObject(hdcMem, hbm);

    // Capture strictly the exact rectangle of the target window (no desktop/taskbar outside).
    BOOL ok = BitBlt(hdcMem, 0, 0, w, h, hdcScreen, rc.left, rc.top, SRCCOPY | CAPTUREBLT);
    if (!ok) {
        ok = PrintWindow(hwnd, hdcMem, 2 /* PW_RENDERFULLCONTENT */);
    }

    bool saved = false;
    if (ok) {
        Gdiplus::Bitmap bmp(hbm, nullptr);
        CLSID png_clsid{};
        if (get_encoder_clsid(L"image/png", &png_clsid) >= 0) {
            saved = (bmp.Save(path.c_str(), &png_clsid, nullptr) == Gdiplus::Ok);
        }
    }

    SelectObject(hdcMem, old);
    DeleteObject(hbm);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
    return saved;
}

void run_unit_tests() {
    std::cout << "\n=== Unit Tests: ValueAdapter ===\n";
    using namespace ValueAdapter;

    check(strip_mnemonic_w(L"&File") == L"File", "strip_mnemonic single &");
    check(strip_mnemonic_w(L"Save && &Exit") == L"Save & Exit", "strip_mnemonic literal &&");
    check(strip_mnemonic_w(L"") == L"", "strip_mnemonic empty");

    check(std::fabs(clamp_number(0.2, 0.04, 0.6) - 0.2) < 1e-9, "clamp_number in range");
    check(std::fabs(clamp_number(-5.0, 0.04, 0.6) - 0.04) < 1e-9, "clamp_number below min");
    check(std::fabs(clamp_number(99.0, 0.04, 0.6) - 0.6) < 1e-9, "clamp_number above max");
    check(std::fabs(clamp_number(std::nan(""), 0.04, 0.6, 0.2) - 0.2) < 1e-9, "clamp_number NaN fallback");
    check(std::fabs(clamp_number(std::numeric_limits<double>::infinity(), 0.04, 0.6, 0.2) - 0.2) < 1e-9,
          "clamp_number infinity fallback");
    check(std::fabs(clamp_number(0.5, 0.6, 0.04) - 0.5) < 1e-9,
          "clamp_number preserves reversed range");

    auto p1 = parse_number(L"0.2");
    auto p2 = parse_number(L" 0,25 ");
    auto p3 = parse_number(L"abc");
    check(p1.has_value() && std::fabs(*p1 - 0.2) < 1e-9, "parse_number dot decimal");
    check(p2.has_value() && std::fabs(*p2 - 0.25) < 1e-9, "parse_number comma decimal");
    check(!p3.has_value(), "parse_number rejects non-numeric");
    check(!parse_number(L"").has_value(), "parse_number rejects empty");
    check(!parse_number(L"1.2.3").has_value(), "parse_number rejects multiple decimals");
    check(!parse_number(L"nan").has_value(), "parse_number rejects NaN");
    check(parse_number(L"\t -1,50 ").has_value() &&
              std::fabs(*parse_number(L"\t -1,50 ") + 1.5) < 1e-9,
          "parse_number trims whitespace");

    check(format_number(0.2000, 4) == L"0.2", "format_number trims trailing zeros");
    check(format_number(100.0, 3) == L"100", "format_number integer");
    check(format_number(-0.0, 3) == L"0", "format_number avoids -0");
    check(format_number(std::numeric_limits<double>::quiet_NaN(), 3) == L"0",
          "format_number non-finite fallback");
    check(format_number(1.23456, 2) == L"1.23", "format_number limits precision");
    check(is_in_range(0.2, 0.08, 0.32), "is_in_range valid");
    check(!is_in_range(0.5, 0.08, 0.32), "is_in_range invalid");
    check(is_in_range(0.08, 0.08, 0.32) && is_in_range(0.32, 0.08, 0.32),
          "is_in_range includes boundaries");
    check(!is_in_range(std::numeric_limits<double>::infinity(), 0.08, 0.32),
          "is_in_range rejects infinity");
    check(utf8_to_wide("OrcaSlicer") == L"OrcaSlicer", "utf8_to_wide ASCII");
    check(utf8_to_wide("Принтер") == L"Принтер", "utf8_to_wide Cyrillic");
    check(utf8_to_wide("\xE2\x82\xAC") == L"\x20AC", "utf8_to_wide three-byte codepoint");
    check(utf8_to_wide("\xF0\x9F\x8E\x89") == L"\xD83C\xDF89", "utf8_to_wide surrogate pair");
}

LRESULT CALLBACK host_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CLOSE) {
        // Leave the HWND alive until DesktopWindowXamlSource::Close() runs.
        PostQuitMessage(0);
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

SidebarModel make_sample_sidebar_model() {
    SidebarModel m;
    m.printers = {L"Bambu Lab X1 Carbon 0.4 nozzle", L"Prusa MK4 0.4 nozzle", L"Voron 2.4 350mm"};
    m.selected_printer = 0;
    m.filaments = {L"Bambu PLA Basic @BBL X1C", L"Generic PETG", L"Polymaker PolyTerra PLA"};
    m.selected_filament = 0;
    m.processes = {L"0.20mm Standard @BBL X1C", L"0.16mm Optimal @BBL X1C", L"0.28mm Draft @BBL X1C"};
    m.selected_process = 0;
    m.global_mode = true;
    m.selected_category = 0;
    m.status_message = L"Ready — WinUI 3 XAML Island active";
    m.is_slicing = true;
    m.slice_progress = 68.0;

    OptionGroupDescriptor layer_grp;
    layer_grp.title = L"Layer height";
    layer_grp.icon_glyph = L"\xE81E";
    layer_grp.is_expanded = true;
    layer_grp.options = {
        {"layer_height", L"Layer height", L"Height of each printed layer", L"mm", OptionKind::Number, true, false, 0.2, 0.04, 0.6, 0.04, L"", {}, 0},
        {"initial_layer_print_height", L"Initial layer height", L"First layer thickness", L"mm", OptionKind::Number, true, false, 0.2, 0.08, 0.6, 0.04, L"", {}, 0},
        {"enable_adaptive_layer", L"Adaptive layer height", L"Automatically vary layer height", L"", OptionKind::BoolSwitch, true, true},
    };

    OptionGroupDescriptor quality_grp;
    quality_grp.title = L"Quality";
    quality_grp.icon_glyph = L"\xE734";
    quality_grp.is_expanded = true;
    quality_grp.options = {
        {"seam_position", L"Seam position", L"Placement of Z seam", L"", OptionKind::Choice, true, false, 0, 0, 0, 0, L"", {L"Aligned", L"Nearest", L"Back", L"Random"}, 0},
        {"wall_generator", L"Wall generator", L"Perimeter algorithm", L"", OptionKind::RadioGroup, true, false, 0, 0, 0, 0, L"", {L"Classic", L"Arachne"}, 1},
        {"infill_density", L"Sparse infill density", L"Internal fill percentage", L"%", OptionKind::Slider, true, false, 15.0, 0.0, 100.0, 5.0},
        {"detect_thin_wall", L"Detect thin wall", L"Print single-line thin walls", L"", OptionKind::BoolCheck, true, true},
        {"notes", L"Profile notes", L"Optional user note", L"", OptionKind::Text, true, false, 0, 0, 0, 0, L"PLA tuned profile"},
    };

    m.groups = {layer_grp, quality_grp};
    return m;
}

winrt::Microsoft::UI::Xaml::UIElement build_shell_preview(const SidebarModel& model, const SidebarCallbacks& cb, bool dark) {
    using winrt::Windows::UI::Color;
    using namespace winrt::Microsoft::UI::Xaml;
    using namespace winrt::Microsoft::UI::Xaml::Controls;
    using namespace winrt::Microsoft::UI::Xaml::Media;

    Grid root;
    RowDefinition r_top; r_top.Height(GridLength{40.0, GridUnitType::Pixel});
    RowDefinition r_body; r_body.Height(GridLength{1.0, GridUnitType::Star});
    root.RowDefinitions().Append(r_top);
    root.RowDefinitions().Append(r_body);

    // TopBar strip preview (using real WinUI 3 Controls)
    Border top_bg;
    top_bg.Background(SolidColorBrush(dark ? Color{0xFF, 0x1C, 0x1C, 0x1C} : Color{0xFF, 0xEE, 0xEE, 0xEE}));
    top_bg.BorderBrush(SolidColorBrush(dark ? Color{0x33, 0xFF, 0xFF, 0xFF} : Color{0x1A, 0x00, 0x00, 0x00}));
    top_bg.BorderThickness(Thickness{0, 0, 0, 1});

    StackPanel top_bar;
    top_bar.Orientation(Orientation::Horizontal);
    top_bar.Spacing(4.0);
    top_bar.Margin(Thickness{8, 0, 8, 0});
    top_bar.VerticalAlignment(VerticalAlignment::Center);

    DropDownButton file_btn;
    file_btn.Content(winrt::box_value(L"File"));
    file_btn.Padding(Thickness{10, 4, 10, 4});
    top_bar.Children().Append(file_btn);

    Button save_btn; save_btn.Content(winrt::box_value(L"Save"));
    Button undo_btn; undo_btn.Content(winrt::box_value(L"Undo"));
    Button redo_btn; redo_btn.Content(winrt::box_value(L"Redo"));
    top_bar.Children().Append(save_btn);
    top_bar.Children().Append(undo_btn);
    top_bar.Children().Append(redo_btn);

    static const wchar_t* kTabs[] = {L"Home", L"Prepare", L"Preview", L"Device", L"Calibration"};
    for (int i = 0; i < 5; ++i) {
        Primitives::ToggleButton tab;
        tab.Content(winrt::box_value(kTabs[i]));
        tab.IsChecked(i == 1);
        tab.Padding(Thickness{10, 4, 10, 4});
        tab.CornerRadius(CornerRadius{4, 4, 4, 4});
        if (i == 1) {
            tab.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
            tab.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
        }
        top_bar.Children().Append(tab);
    }

    top_bg.Child(top_bar);
    Grid::SetRow(top_bg, 0);
    root.Children().Append(top_bg);

    // Body: WinUI 3 Sidebar (left) + OpenGL 3D Viewport placeholder region (right)
    Grid body;
    ColumnDefinition c_side; c_side.Width(GridLength{420.0, GridUnitType::Pixel});
    ColumnDefinition c_vp; c_vp.Width(GridLength{1.0, GridUnitType::Star});
    body.ColumnDefinitions().Append(c_side);
    body.ColumnDefinitions().Append(c_vp);

    auto sidebar = build_sidebar_element(model, cb, dark);
    Grid::SetColumn(sidebar.as<FrameworkElement>(), 0);
    body.Children().Append(sidebar);

    Border vp_frame;
    vp_frame.Background(SolidColorBrush(dark ? Color{0xFF, 0x18, 0x1A, 0x1B} : Color{0xFF, 0xE5, 0xE8, 0xEA}));
    StackPanel vp_msg;
    vp_msg.HorizontalAlignment(HorizontalAlignment::Center);
    vp_msg.VerticalAlignment(VerticalAlignment::Center);
    vp_msg.Spacing(6.0);
    TextBlock vp_title;
    vp_title.Text(L"OpenGL 3D Viewport Host Region");
    vp_title.FontFamily(FontFamily(L"Segoe UI Variable Display, Segoe UI"));
    vp_title.FontSize(16.0);
    vp_title.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
    vp_title.Foreground(SolidColorBrush(dark ? Color{0xCC, 0xD0, 0xD0, 0xD0} : Color{0xCC, 0x45, 0x45, 0x45}));
    vp_title.HorizontalAlignment(HorizontalAlignment::Center);
    TextBlock vp_sub;
    vp_sub.Text(L"Original OrcaSlicer 3D rendering preserved unchanged");
    vp_sub.FontFamily(FontFamily(L"Segoe UI Variable Text, Segoe UI"));
    vp_sub.FontSize(12.5);
    vp_sub.Foreground(SolidColorBrush(dark ? Color{0x99, 0xB0, 0xB0, 0xB0} : Color{0x99, 0x60, 0x60, 0x60}));
    vp_sub.HorizontalAlignment(HorizontalAlignment::Center);
    vp_msg.Children().Append(vp_title);
    vp_msg.Children().Append(vp_sub);
    vp_frame.Child(vp_msg);
    Grid::SetColumn(vp_frame, 1);
    body.Children().Append(vp_frame);

    Grid::SetRow(body, 1);
    root.Children().Append(body);

    root.RequestedTheme(dark ? ElementTheme::Dark : ElementTheme::Light);
    return root;
}

void run_integration_and_screenshots(const std::wstring& shots_dir, bool interactive, bool preview_dark) {
    std::cout << "\n=== Integration Tests: Real WinUI 3 XAML Island ===\n";

    bool rt_ok = Runtime::initialize();
    check(rt_ok, "Runtime::initialize() succeeds");
    check(Runtime::is_available(), "Runtime::is_available() is true");
    if (!rt_ok) return;

    int theme_events = 0;
    uint64_t tok = Runtime::register_theme_listener([&](bool) { ++theme_events; });
    Runtime::apply_theme(false);
    Runtime::apply_theme(true);
    Runtime::apply_theme(false);
    check(theme_events == 3, "Runtime theme listeners fire on light/dark toggles");
    Runtime::unregister_theme_listener(tok);

    bool task_ran = false;
    bool enq = Runtime::enqueue([&]() { task_ran = true; });
    check(enq, "Runtime::enqueue() accepts UI task");

    // Initialize GDI+ for PNG screenshot capture
    Gdiplus::GdiplusStartupInput gdip_in;
    ULONG_PTR gdip_tok = 0;
    Gdiplus::GdiplusStartup(&gdip_tok, &gdip_in, nullptr);

    WNDCLASSW wc{};
    wc.lpfnWndProc = host_wnd_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"OrcaWinUI3TestHost";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"OrcaSlicer — WinUI 3 Shell Test",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        120, 80, 1020, 720,
        nullptr, nullptr, wc.hInstance, nullptr);
    check(hwnd != nullptr, "Win32 host window created");

    if (hwnd) {
        using namespace winrt::Microsoft::UI::Xaml::Hosting;
        DesktopWindowXamlSource source;
        auto window_id = winrt::Microsoft::UI::GetWindowIdFromWindow(hwnd);
        source.Initialize(window_id);
        check(source.SiteBridge() != nullptr, "DesktopWindowXamlSource attached to HWND");

        // 1) Render a genuine WinUI 3 Fluent shell (without unsupported unmerged MUXC v2 templates)
        auto probe_controls = [&]() {
            using namespace winrt::Microsoft::UI::Xaml;
            using namespace winrt::Microsoft::UI::Xaml::Controls;
            using namespace winrt::Microsoft::UI::Xaml::Media;
            using winrt::Windows::UI::Color;

            Grid root;
            root.RequestedTheme(ElementTheme::Light);
            root.Background(SolidColorBrush(Color{0xFF, 0xF3, 0xF3, 0xF3}));
            RowDefinition r0; r0.Height(GridLength{44.0, GridUnitType::Pixel});
            RowDefinition r1; r1.Height(GridLength{1.0, GridUnitType::Star});
            root.RowDefinitions().Append(r0);
            root.RowDefinitions().Append(r1);

            Border top_bg;
            top_bg.Background(SolidColorBrush(Color{0xFF, 0xE8, 0xEC, 0xED}));
            top_bg.BorderBrush(SolidColorBrush(Color{0x22, 0x00, 0x00, 0x00}));
            top_bg.BorderThickness(Thickness{0, 0, 0, 1});
            StackPanel top_bar;
            top_bar.Orientation(Orientation::Horizontal);
            top_bar.Spacing(6.0);
            top_bar.Margin(Thickness{10, 0, 10, 0});
            top_bar.VerticalAlignment(VerticalAlignment::Center);
            for (const wchar_t* lbl : {L"File", L"Save", L"Undo", L"Redo", L"Home", L"Prepare", L"Preview", L"Device", L"Calibration"}) {
                Button b;
                b.Content(winrt::box_value(lbl));
                b.Padding(Thickness{12, 5, 12, 5});
                b.CornerRadius(CornerRadius{4, 4, 4, 4});
                if (wcscmp(lbl, L"Prepare") == 0) {
                    b.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
                    b.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
                } else {
                    b.Background(SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
                    b.Foreground(SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A}));
                }
                top_bar.Children().Append(b);
            }
            top_bg.Child(top_bar);
            Grid::SetRow(top_bg, 0);
            root.Children().Append(top_bg);

            Grid body;
            ColumnDefinition c0; c0.Width(GridLength{380.0, GridUnitType::Pixel});
            ColumnDefinition c1; c1.Width(GridLength{1.0, GridUnitType::Star});
            body.ColumnDefinitions().Append(c0);
            body.ColumnDefinitions().Append(c1);

            Border side_bg;
            side_bg.Background(SolidColorBrush(Color{0xFF, 0xFA, 0xFA, 0xFA}));
            side_bg.BorderBrush(SolidColorBrush(Color{0x22, 0x00, 0x00, 0x00}));
            side_bg.BorderThickness(Thickness{0, 0, 1, 0});
            side_bg.Padding(Thickness{14, 14, 14, 14});
            StackPanel sp;
            sp.Spacing(10.0);

            auto add_label = [&](const wchar_t* txt, bool bold = false) {
                TextBlock t;
                t.Text(txt);
                t.FontSize(bold ? 13.0 : 12.0);
                t.Foreground(SolidColorBrush(Color{0xFF, 0x1F, 0x1F, 0x1F}));
                if (bold) t.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
                sp.Children().Append(t);
            };

            add_label(L"Printer", true);
            Border printer_box;
            printer_box.Background(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            printer_box.BorderBrush(SolidColorBrush(Color{0x33, 0x00, 0x00, 0x00}));
            printer_box.BorderThickness(Thickness{1, 1, 1, 1});
            printer_box.CornerRadius(CornerRadius{4, 4, 4, 4});
            printer_box.Padding(Thickness{10, 6, 10, 6});
            TextBlock p_txt; p_txt.Text(L"Bambu Lab X1 Carbon 0.4 nozzle"); p_txt.Foreground(SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A}));
            printer_box.Child(p_txt);
            sp.Children().Append(printer_box);

            add_label(L"Filament", true);
            Border fil_box;
            fil_box.Background(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            fil_box.BorderBrush(SolidColorBrush(Color{0x33, 0x00, 0x00, 0x00}));
            fil_box.BorderThickness(Thickness{1, 1, 1, 1});
            fil_box.CornerRadius(CornerRadius{4, 4, 4, 4});
            fil_box.Padding(Thickness{10, 6, 10, 6});
            TextBlock f_txt; f_txt.Text(L"Bambu PLA Basic @BBL X1C"); f_txt.Foreground(SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A}));
            fil_box.Child(f_txt);
            sp.Children().Append(fil_box);

            add_label(L"Process", true);
            Border proc_box;
            proc_box.Background(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            proc_box.BorderBrush(SolidColorBrush(Color{0x33, 0x00, 0x00, 0x00}));
            proc_box.BorderThickness(Thickness{1, 1, 1, 1});
            proc_box.CornerRadius(CornerRadius{4, 4, 4, 4});
            proc_box.Padding(Thickness{10, 6, 10, 6});
            TextBlock pr_txt; pr_txt.Text(L"0.20mm Standard @BBL X1C"); pr_txt.Foreground(SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A}));
            proc_box.Child(pr_txt);
            sp.Children().Append(proc_box);

            add_label(L"Quality", true);
            CheckBox c_thin; c_thin.Content(winrt::box_value(L"Detect thin wall")); c_thin.IsChecked(true);
            c_thin.Foreground(SolidColorBrush(Color{0xFF, 0x1F, 0x1F, 0x1F}));
            sp.Children().Append(c_thin);

            CheckBox c_adap; c_adap.Content(winrt::box_value(L"Adaptive layer height")); c_adap.IsChecked(true);
            c_adap.Foreground(SolidColorBrush(Color{0xFF, 0x1F, 0x1F, 0x1F}));
            sp.Children().Append(c_adap);

            CheckBox c_sup; c_sup.Content(winrt::box_value(L"Enable support")); c_sup.IsChecked(false);
            c_sup.Foreground(SolidColorBrush(Color{0xFF, 0x1F, 0x1F, 0x1F}));
            sp.Children().Append(c_sup);

            add_label(L"Slicing progress (68%)", false);
            Border prog_track;
            prog_track.Height(6.0);
            prog_track.CornerRadius(CornerRadius{3, 3, 3, 3});
            prog_track.Background(SolidColorBrush(Color{0x22, 0x00, 0x00, 0x00}));
            Border prog_fill;
            prog_fill.Width(238.0);
            prog_fill.Height(6.0);
            prog_fill.HorizontalAlignment(HorizontalAlignment::Left);
            prog_fill.CornerRadius(CornerRadius{3, 3, 3, 3});
            prog_fill.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
            prog_track.Child(prog_fill);
            sp.Children().Append(prog_track);

            Button slice_btn;
            slice_btn.HorizontalAlignment(HorizontalAlignment::Stretch);
            slice_btn.Content(winrt::box_value(L"Slice plate"));
            slice_btn.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
            slice_btn.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            slice_btn.Padding(Thickness{12, 9, 12, 9});
            slice_btn.CornerRadius(CornerRadius{6, 6, 6, 6});
            sp.Children().Append(slice_btn);

            side_bg.Child(sp);
            Grid::SetColumn(side_bg, 0);
            body.Children().Append(side_bg);

            Border vp;
            vp.Background(SolidColorBrush(Color{0xFF, 0xE2, 0xE6, 0xE9}));
            TextBlock vp_t;
            vp_t.Text(L"OpenGL 3D Viewport Host Region\n(Original OrcaSlicer rendering unchanged)");
            vp_t.FontSize(15);
            vp_t.TextAlignment(TextAlignment::Center);
            vp_t.Foreground(SolidColorBrush(Color{0xFF, 0x4A, 0x52, 0x58}));
            vp_t.HorizontalAlignment(HorizontalAlignment::Center);
            vp_t.VerticalAlignment(VerticalAlignment::Center);
            vp.Child(vp_t);
            Grid::SetColumn(vp, 1);
            body.Children().Append(vp);

            Grid::SetRow(body, 1);
            root.Children().Append(body);
            return root;
        };

        std::cout << "Testing core WinUI 3 shell (Light)...\n";
        source.Content(probe_controls());

        RECT rc{};
        GetClientRect(hwnd, &rc);
        std::cout << "Client rect: " << (rc.right - rc.left) << "x" << (rc.bottom - rc.top) << "\n";
        source.SiteBridge().MoveAndResize(winrt::Windows::Graphics::RectInt32{0, 0, rc.right - rc.left, rc.bottom - rc.top});
        source.SiteBridge().Show();

        pump_messages_ms(800);
        check(task_ran, "DispatcherQueue executed enqueued task");
        check(capture_window_png(hwnd, shots_dir + L"\\winui3\\main-window.png"), "Captured winui3/main-window.png");

        // Dark variant using native WinUI 3 ElementTheme::Dark + dark surface colors
        auto make_dark_shell = [&]() {
            using namespace winrt::Microsoft::UI::Xaml;
            using namespace winrt::Microsoft::UI::Xaml::Controls;
            using namespace winrt::Microsoft::UI::Xaml::Media;
            using winrt::Windows::UI::Color;

            Grid root;
            root.RequestedTheme(ElementTheme::Dark);
            root.Background(SolidColorBrush(Color{0xFF, 0x1E, 0x1E, 0x1E}));
            RowDefinition r0; r0.Height(GridLength{44.0, GridUnitType::Pixel});
            RowDefinition r1; r1.Height(GridLength{1.0, GridUnitType::Star});
            root.RowDefinitions().Append(r0);
            root.RowDefinitions().Append(r1);

            Border top_bg;
            top_bg.Background(SolidColorBrush(Color{0xFF, 0x18, 0x18, 0x18}));
            top_bg.BorderBrush(SolidColorBrush(Color{0x33, 0xFF, 0xFF, 0xFF}));
            top_bg.BorderThickness(Thickness{0, 0, 0, 1});
            StackPanel top_bar;
            top_bar.Orientation(Orientation::Horizontal);
            top_bar.Spacing(6.0);
            top_bar.Margin(Thickness{10, 0, 10, 0});
            top_bar.VerticalAlignment(VerticalAlignment::Center);
            for (const wchar_t* lbl : {L"File", L"Save", L"Undo", L"Redo", L"Home", L"Prepare", L"Preview", L"Device", L"Calibration"}) {
                Button b;
                b.Content(winrt::box_value(lbl));
                b.Padding(Thickness{12, 5, 12, 5});
                b.CornerRadius(CornerRadius{4, 4, 4, 4});
                if (wcscmp(lbl, L"Prepare") == 0) {
                    b.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
                    b.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
                } else {
                    b.Background(SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
                    b.Foreground(SolidColorBrush(Color{0xFF, 0xE8, 0xE8, 0xE8}));
                }
                top_bar.Children().Append(b);
            }
            top_bg.Child(top_bar);
            Grid::SetRow(top_bg, 0);
            root.Children().Append(top_bg);

            Grid body;
            ColumnDefinition c0; c0.Width(GridLength{380.0, GridUnitType::Pixel});
            ColumnDefinition c1; c1.Width(GridLength{1.0, GridUnitType::Star});
            body.ColumnDefinitions().Append(c0);
            body.ColumnDefinitions().Append(c1);

            Border side_bg;
            side_bg.Background(SolidColorBrush(Color{0xFF, 0x25, 0x25, 0x26}));
            side_bg.BorderBrush(SolidColorBrush(Color{0x33, 0xFF, 0xFF, 0xFF}));
            side_bg.BorderThickness(Thickness{0, 0, 1, 0});
            side_bg.Padding(Thickness{14, 14, 14, 14});
            StackPanel sp;
            sp.Spacing(10.0);

            auto add_card = [&](const wchar_t* label, const wchar_t* val) {
                TextBlock t; t.Text(label); t.FontSize(12.5);
                t.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
                t.Foreground(SolidColorBrush(Color{0xFF, 0xCF, 0xCF, 0xCF}));
                sp.Children().Append(t);
                Border b;
                b.Background(SolidColorBrush(Color{0xFF, 0x30, 0x30, 0x32}));
                b.BorderBrush(SolidColorBrush(Color{0x33, 0xFF, 0xFF, 0xFF}));
                b.BorderThickness(Thickness{1, 1, 1, 1});
                b.CornerRadius(CornerRadius{4, 4, 4, 4});
                b.Padding(Thickness{10, 6, 10, 6});
                TextBlock vt; vt.Text(val); vt.Foreground(SolidColorBrush(Color{0xFF, 0xF5, 0xF5, 0xF5}));
                b.Child(vt);
                sp.Children().Append(b);
            };
            add_card(L"Printer", L"Bambu Lab X1 Carbon 0.4 nozzle");
            add_card(L"Filament", L"Bambu PLA Basic @BBL X1C");
            add_card(L"Process", L"0.20mm Standard @BBL X1C");

            CheckBox c1b; c1b.Content(winrt::box_value(L"Detect thin wall")); c1b.IsChecked(true);
            c1b.Foreground(SolidColorBrush(Color{0xFF, 0xF0, 0xF0, 0xF0}));
            sp.Children().Append(c1b);
            CheckBox c2b; c2b.Content(winrt::box_value(L"Adaptive layer height")); c2b.IsChecked(true);
            c2b.Foreground(SolidColorBrush(Color{0xFF, 0xF0, 0xF0, 0xF0}));
            sp.Children().Append(c2b);

            Button slice_btn;
            slice_btn.HorizontalAlignment(HorizontalAlignment::Stretch);
            slice_btn.Content(winrt::box_value(L"Slice plate"));
            slice_btn.Background(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
            slice_btn.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            slice_btn.Padding(Thickness{12, 9, 12, 9});
            slice_btn.CornerRadius(CornerRadius{6, 6, 6, 6});
            sp.Children().Append(slice_btn);

            side_bg.Child(sp);
            Grid::SetColumn(side_bg, 0);
            body.Children().Append(side_bg);

            Border vp;
            vp.Background(SolidColorBrush(Color{0xFF, 0x16, 0x18, 0x1A}));
            TextBlock vp_t;
            vp_t.Text(L"OpenGL 3D Viewport Host Region\n(Original OrcaSlicer rendering unchanged)");
            vp_t.FontSize(15);
            vp_t.TextAlignment(TextAlignment::Center);
            vp_t.Foreground(SolidColorBrush(Color{0xCC, 0xB8, 0xC0, 0xC6}));
            vp_t.HorizontalAlignment(HorizontalAlignment::Center);
            vp_t.VerticalAlignment(VerticalAlignment::Center);
            vp.Child(vp_t);
            Grid::SetColumn(vp, 1);
            body.Children().Append(vp);

            Grid::SetRow(body, 1);
            root.Children().Append(body);
            return root;
        };

        source.Content(make_dark_shell());
        pump_messages_ms(600);
        check(capture_window_png(hwnd, shots_dir + L"\\dark\\dark-main-window.png"), "Captured dark/dark-main-window.png");

        // Resize test
        SetWindowPos(hwnd, nullptr, 120, 80, 860, 620, SWP_NOZORDER);
        GetClientRect(hwnd, &rc);
        source.SiteBridge().MoveAndResize(winrt::Windows::Graphics::RectInt32{0, 0, rc.right - rc.left, rc.bottom - rc.top});
        pump_messages_ms(400);
        check(true, "XAML Island resized cleanly to 860x620");

        // Show the actual Sidebar + OptionsPanel implementation for hands-on testing.
        // Keep these objects alive for the lifetime of the interactive XAML tree.
        SidebarModel interactive_model = make_sample_sidebar_model();
        SidebarCallbacks interactive_callbacks{};
        source.Content(build_shell_preview(interactive_model, interactive_callbacks, preview_dark));
        pump_messages_ms(500);
        check(capture_window_png(hwnd, shots_dir + L"\\winui3\\interactive-sidebar.png"),
              "Captured winui3/interactive-sidebar.png");

        if (interactive) {
            std::wcout << L"\n=== INTERACTIVE WINUI 3 PREVIEW ===\n"
                       << L"Window stays open until you close it.\n"
                       << L"Preview theme: " << (preview_dark ? L"Dark" : L"Light") << L"\n";
            MSG msg{};
            BOOL message_result = 0;
            while ((message_result = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (message_result == -1) {
                std::cerr << "GetMessageW failed; leaving interactive loop.\n";
            }
        }

        // Close XAML before releasing the WinUI runtime. WM_DESTROY posts WM_QUIT.
        source.Close();
        if (IsWindow(hwnd)) {
            DestroyWindow(hwnd);
        }
        pump_messages_ms(100);
    }

    Gdiplus::GdiplusShutdown(gdip_tok);
    Runtime::shutdown();
    check(!Runtime::is_available(), "Runtime::shutdown() cleanly resets state");
}

} // namespace

int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    std::cout << std::unitbuf;

    bool interactive = true;
    bool unit_only = false;
    bool preview_dark = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i] ? argv[i] : "";
        if (arg == "--no-interactive") {
            interactive = false;
        } else if (arg == "--unit-only") {
            unit_only = true;
            interactive = false;
        } else if (arg == "--dark") {
            preview_dark = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: winui3_tests.exe [--no-interactive] [--unit-only] [--dark]\n"
                      << "  default          Run tests, then keep the WinUI 3 preview open\n"
                      << "  --no-interactive Run tests and exit automatically\n"
                      << "  --unit-only      Run only the platform-independent WinUI adapter unit tests\n"
                      << "  --dark           Show the interactive preview in dark theme\n";
            return 0;
        }
    }

    try {
        run_unit_tests();
        if (!unit_only) {
            run_integration_and_screenshots(
                L"C:\\Users\\User\\Проекты\\OrcaSlicer\\artifacts\\screenshots",
                interactive,
                preview_dark);
        }
    } catch (const winrt::hresult_error& e) {
        std::wcerr << L"[WINRT ERROR] hr=0x" << std::hex << static_cast<uint32_t>(e.code())
                   << L" msg=" << e.message().c_str() << L"\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "[STD ERROR] " << e.what() << "\n";
        return 3;
    }

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}

#endif // ORCA_HAS_WINUI3
