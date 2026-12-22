#pragma once

#ifdef ORCA_HAS_WINUI3

#include <wx/menu.h>
#include <wx/string.h>

#include <functional>
#include <string>

namespace winrt::Microsoft::UI::Xaml {
    struct Thickness;
    struct CornerRadius;
    struct UIElement;
}

namespace winrt::Microsoft::UI::Xaml::Media {
    struct SolidColorBrush;
    struct FontFamily;
}

namespace winrt::Microsoft::UI::Xaml::Controls {
    struct Button;
    struct ToggleButton;
    struct DropDownButton;
    struct FontIcon;
    struct MenuFlyout;
    struct TextBlock;
}

namespace Slic3r::GUI::WinUI3 {

/// Shared Fluent Design / OrcaSlicer color & typography helpers for real WinUI 3 controls.
namespace Theme {
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush orca_accent_brush();
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush surface_bg_brush(bool dark_mode);
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush surface_alt_bg_brush(bool dark_mode);
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush border_brush(bool dark_mode);
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush text_primary_brush(bool dark_mode);
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush text_secondary_brush(bool dark_mode);
    winrt::Microsoft::UI::Xaml::Media::FontFamily ui_font();
    winrt::Microsoft::UI::Xaml::Media::FontFamily icon_font();
} // namespace Theme

/// Converts wxString (UTF-16 on Windows) to winrt::hstring without lossy conversion.
winrt::hstring to_hstring(const wxString& str);

/// Strips wxWidgets mnemonic '&' markers while preserving literal '&&'.
wxString strip_mnemonic(const wxString& text);

/// Creates a Segoe Fluent Icons / Segoe MDL2 Assets glyph icon.
winrt::Microsoft::UI::Xaml::Controls::FontIcon make_icon(const wchar_t* glyph, double size = 14.0);

/// Creates a Fluent TextBlock styled with Segoe UI Variable.
winrt::Microsoft::UI::Xaml::Controls::TextBlock make_text(const wxString& text,
                                                          double font_size = 13.0,
                                                          bool semibold = false);

/// Attaches a WinUI 3 ToolTip to any DependencyObject.
void set_tooltip(const winrt::Microsoft::UI::Xaml::UIElement& element, const wxString& text);

/// Creates a borderless Fluent toolbar Button with an icon and optional tooltip.
winrt::Microsoft::UI::Xaml::Controls::Button make_toolbar_button(const wchar_t* glyph,
                                                                 const wxString& tooltip,
                                                                 std::function<void()> on_click);

/// Creates a borderless Fluent DropDownButton populated dynamically from an existing wxMenu.
/// Opening the menu rebuilds the MenuFlyout so checked/enabled states stay synced with OrcaSlicer.
winrt::Microsoft::UI::Xaml::Controls::DropDownButton make_wx_menu_dropdown(
    const wxString& label,
    const wchar_t* glyph,
    std::function<wxMenu*()> menu_provider,
    wxEvtHandler* event_target);

/// Populates a WinUI 3 MenuFlyout from an existing wxMenu, forwarding clicks as wxEVT_MENU.
void populate_menu_flyout_from_wx_menu(
    const winrt::Microsoft::UI::Xaml::Controls::MenuFlyout& flyout,
    wxMenu* wx_menu,
    wxEvtHandler* event_target);

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
