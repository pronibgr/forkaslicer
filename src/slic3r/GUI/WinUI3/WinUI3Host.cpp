#ifdef ORCA_HAS_WINUI3

#include "WinUI3Host.hpp"
#include "WinUI3Runtime.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include <winrt/Microsoft.UI.Interop.h>

#include <winrt/base.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Microsoft.UI.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>

namespace Slic3r::GUI::WinUI3 {

struct Host::Impl {
    winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSource source{nullptr};
    winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSource::TakeFocusRequested_revoker take_focus_revoker;
    std::function<void(bool forward)> focus_escape_handler;
    uint64_t theme_listener_token{0};
    bool ready{false};
};

Host::Host(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style)
    : wxWindow(parent, id, pos, size, style | wxCLIP_CHILDREN | wxNO_FULL_REPAINT_ON_RESIZE)
    , m_impl(new Impl())
{
    Bind(wxEVT_SIZE, &Host::on_size, this);
    Bind(wxEVT_DPI_CHANGED, &Host::on_dpi_changed, this);
    Bind(wxEVT_SET_FOCUS, &Host::on_set_focus, this);
    Bind(wxEVT_DESTROY, &Host::on_destroy, this);

    init_island();
}

Host::~Host() {
    teardown_island();
    delete m_impl;
    m_impl = nullptr;
}

void Host::init_island() {
    if (!m_impl || m_impl->ready || !Runtime::is_available())
        return;

    HWND hwnd = reinterpret_cast<HWND>(GetHWND());
    if (!hwnd)
        return;

    try {
        m_impl->source = winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSource();
        const auto window_id = winrt::Microsoft::UI::GetWindowIdFromWindow(hwnd);
        m_impl->source.Initialize(window_id);

        // Forward Tab/Shift+Tab focus escape from WinUI 3 back to wxWidgets.
        m_impl->take_focus_revoker = m_impl->source.TakeFocusRequested(
            winrt::auto_revoke,
            [this](auto const&, winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSourceTakeFocusRequestedEventArgs const& args) {
                const auto reason = args.Request().Reason();
                const bool forward = (reason == winrt::Microsoft::UI::Xaml::Hosting::XamlSourceFocusNavigationReason::First);
                if (m_impl && m_impl->focus_escape_handler) {
                    m_impl->focus_escape_handler(forward);
                } else if (wxWindow* parent = GetParent()) {
                    parent->Navigate(forward ? wxNavigationKeyEvent::IsForward : wxNavigationKeyEvent::IsBackward);
                }
            });

        m_impl->theme_listener_token = Runtime::register_theme_listener([this](bool dark_mode) {
            set_theme(dark_mode);
        });

        m_impl->ready = true;
        sync_island_geometry();
    } catch (...) {
        m_impl->source = nullptr;
        m_impl->ready = false;
    }
}

void Host::teardown_island() {
    if (!m_impl)
        return;

    if (m_impl->theme_listener_token != 0) {
        Runtime::unregister_theme_listener(m_impl->theme_listener_token);
        m_impl->theme_listener_token = 0;
    }

    m_impl->take_focus_revoker.revoke();

    try {
        if (m_impl->source) {
            m_impl->source.Close();
            m_impl->source = nullptr;
        }
    } catch (...) {
    }

    m_impl->ready = false;
}

bool Host::is_island_ready() const {
    return m_impl && m_impl->ready && m_impl->source != nullptr;
}

void Host::set_content(const winrt::Microsoft::UI::Xaml::UIElement& content) {
    if (!is_island_ready())
        return;

    try {
        m_impl->source.Content(content);
        set_theme(Runtime::is_dark_mode());
        sync_island_geometry();
    } catch (...) {
    }
}

void Host::set_theme(bool dark_mode) {
    if (!is_island_ready())
        return;

    try {
        if (auto fe = m_impl->source.Content().try_as<winrt::Microsoft::UI::Xaml::FrameworkElement>()) {
            fe.RequestedTheme(dark_mode
                ? winrt::Microsoft::UI::Xaml::ElementTheme::Dark
                : winrt::Microsoft::UI::Xaml::ElementTheme::Light);
        }
    } catch (...) {
    }
}

void Host::set_focus_escape_handler(std::function<void(bool forward)> handler) {
    if (m_impl)
        m_impl->focus_escape_handler = std::move(handler);
}

void Host::sync_island_geometry() {
    if (!is_island_ready())
        return;

    HWND hwnd = reinterpret_cast<HWND>(GetHWND());
    if (!hwnd)
        return;

    RECT rc{};
    if (!::GetClientRect(hwnd, &rc))
        return;

    const int width  = rc.right - rc.left;
    const int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0)
        return;

    try {
        if (auto bridge = m_impl->source.SiteBridge()) {
            bridge.MoveAndResize(winrt::Windows::Graphics::RectInt32{0, 0, width, height});
            bridge.Show();
        }
    } catch (...) {
    }
}

bool Host::focus_island(bool forward) {
    if (!is_island_ready())
        return false;

    try {
        const auto reason = forward
            ? winrt::Microsoft::UI::Xaml::Hosting::XamlSourceFocusNavigationReason::First
            : winrt::Microsoft::UI::Xaml::Hosting::XamlSourceFocusNavigationReason::Last;
        winrt::Microsoft::UI::Xaml::Hosting::XamlSourceFocusNavigationRequest req(reason);
        const auto result = m_impl->source.NavigateFocus(req);
        return result.WasFocusMoved();
    } catch (...) {
        return false;
    }
}

winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSource* Host::xaml_source() const {
    return (m_impl && m_impl->source) ? &m_impl->source : nullptr;
}

void Host::on_size(wxSizeEvent& event) {
    sync_island_geometry();
    event.Skip();
}

void Host::on_dpi_changed(wxDPIChangedEvent& event) {
    sync_island_geometry();
    event.Skip();
}

void Host::on_set_focus(wxFocusEvent& event) {
    if (is_island_ready()) {
        focus_island(true);
    }
    event.Skip();
}

void Host::on_destroy(wxWindowDestroyEvent& event) {
    if (event.GetWindow() == this) {
        teardown_island();
    }
    event.Skip();
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
