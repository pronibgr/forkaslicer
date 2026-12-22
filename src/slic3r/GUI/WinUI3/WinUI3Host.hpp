#pragma once

#ifdef ORCA_HAS_WINUI3

#include <wx/window.h>

#include <cstdint>
#include <functional>

namespace winrt::Microsoft::UI::Xaml {
    struct UIElement;
    struct FrameworkElement;
}

namespace winrt::Microsoft::UI::Xaml::Hosting {
    struct DesktopWindowXamlSource;
}

namespace Slic3r::GUI::WinUI3 {

/// Reusable wxWindow container hosting a single WinUI 3 DesktopWindowXamlSource
/// (XAML Island). Create one Host per major UI region (topbar, tab bar, sidebar, etc.)
/// rather than one island per control to minimize HWND overhead.
class Host : public wxWindow {
public:
    Host(wxWindow* parent,
         wxWindowID id = wxID_ANY,
         const wxPoint& pos = wxDefaultPosition,
         const wxSize& size = wxDefaultSize,
         long style = wxBORDER_NONE | wxTAB_TRAVERSAL);
    ~Host() override;

    /// Returns true if the underlying DesktopWindowXamlSource was created and attached.
    bool is_island_ready() const;

    /// Sets the root WinUI 3 UIElement displayed inside this XAML Island.
    void set_content(const winrt::Microsoft::UI::Xaml::UIElement& content);

    /// Updates RequestedTheme on the island's root FrameworkElement.
    void set_theme(bool dark_mode);

    /// Optional callback invoked when the XAML island finishes navigating focus out.
    void set_focus_escape_handler(std::function<void(bool forward)> handler);

    /// Explicitly updates the XAML island bridge size to match the wxWindow client rect.
    void sync_island_geometry();

    /// Moves keyboard focus into the XAML island.
    bool focus_island(bool forward = true);

    /// Access to the underlying DesktopWindowXamlSource (null if unavailable).
    winrt::Microsoft::UI::Xaml::Hosting::DesktopWindowXamlSource* xaml_source() const;

protected:
    void on_size(wxSizeEvent& event);
    void on_dpi_changed(wxDPIChangedEvent& event);
    void on_set_focus(wxFocusEvent& event);
    void on_destroy(wxWindowDestroyEvent& event);

private:
    void init_island();
    void teardown_island();

    struct Impl;
    Impl* m_impl{nullptr};
};

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
