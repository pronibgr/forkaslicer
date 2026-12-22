#ifdef ORCA_HAS_WINUI3

#include "WinUI3Controls.hpp"
#include "WinUI3Runtime.hpp"

#include <wx/event.h>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Text.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace Slic3r::GUI::WinUI3 {

namespace {

using winrt::Windows::UI::Color;
using winrt::Microsoft::UI::Xaml::CornerRadius;
using winrt::Microsoft::UI::Xaml::Thickness;
using winrt::Microsoft::UI::Xaml::VerticalAlignment;
using winrt::Microsoft::UI::Xaml::Controls::Button;
using winrt::Microsoft::UI::Xaml::Controls::DropDownButton;
using winrt::Microsoft::UI::Xaml::Controls::FontIcon;
using winrt::Microsoft::UI::Xaml::Controls::MenuFlyout;
using winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItem;
using winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItemBase;
using winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSeparator;
using winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSubItem;
using winrt::Microsoft::UI::Xaml::Controls::Orientation;
using winrt::Microsoft::UI::Xaml::Controls::StackPanel;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Controls::ToggleMenuFlyoutItem;
using winrt::Microsoft::UI::Xaml::Controls::ToolTipService;
using winrt::Microsoft::UI::Xaml::Media::FontFamily;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;

void dispatch_wx_menu_id(wxEvtHandler* target, int id) {
    if (!target || id == wxID_NONE)
        return;
    wxCommandEvent evt(wxEVT_MENU, id);
    evt.SetEventObject(target);
    wxPostEvent(target, evt);
}

void append_wx_menu_items(
    winrt::Windows::Foundation::Collections::IVector<MenuFlyoutItemBase> const& dest,
    wxMenu* wx_menu,
    wxEvtHandler* target)
{
    if (!wx_menu)
        return;

    const auto& items = wx_menu->GetMenuItems();
    for (wxMenuItem* item : items) {
        if (!item)
            continue;

        if (item->IsSeparator()) {
            dest.Append(MenuFlyoutSeparator());
            continue;
        }

        const wxString clean_label = strip_mnemonic(item->GetItemLabelText());
        if (item->IsSubMenu()) {
            MenuFlyoutSubItem sub;
            sub.Text(to_hstring(clean_label));
            sub.IsEnabled(item->IsEnabled());
            append_wx_menu_items(sub.Items(), item->GetSubMenu(), target);
            dest.Append(sub);
            continue;
        }

        const int cmd_id = item->GetId();
        if (item->IsCheckable()) {
            ToggleMenuFlyoutItem toggle;
            toggle.Text(to_hstring(clean_label));
            toggle.IsChecked(item->IsChecked());
            toggle.IsEnabled(item->IsEnabled());
            toggle.Click([target, cmd_id](auto const&, auto const&) {
                dispatch_wx_menu_id(target, cmd_id);
            });
            dest.Append(toggle);
        } else {
            MenuFlyoutItem mi;
            mi.Text(to_hstring(clean_label));
            mi.IsEnabled(item->IsEnabled());
            mi.Click([target, cmd_id](auto const&, auto const&) {
                dispatch_wx_menu_id(target, cmd_id);
            });
            dest.Append(mi);
        }
    }
}

} // namespace

namespace Theme {

SolidColorBrush orca_accent_brush() {
    return SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}); // OrcaSlicer teal
}

SolidColorBrush surface_bg_brush(bool dark_mode) {
    return dark_mode
        ? SolidColorBrush(Color{0xFF, 0x20, 0x20, 0x20})
        : SolidColorBrush(Color{0xFF, 0xF3, 0xF3, 0xF3});
}

SolidColorBrush surface_alt_bg_brush(bool dark_mode) {
    return dark_mode
        ? SolidColorBrush(Color{0xFF, 0x2B, 0x2B, 0x2B})
        : SolidColorBrush(Color{0xFF, 0xFA, 0xFA, 0xFA});
}

SolidColorBrush border_brush(bool dark_mode) {
    return dark_mode
        ? SolidColorBrush(Color{0x33, 0xFF, 0xFF, 0xFF})
        : SolidColorBrush(Color{0x1A, 0x00, 0x00, 0x00});
}

SolidColorBrush text_primary_brush(bool dark_mode) {
    return dark_mode
        ? SolidColorBrush(Color{0xFF, 0xF5, 0xF5, 0xF5})
        : SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A});
}

SolidColorBrush text_secondary_brush(bool dark_mode) {
    return dark_mode
        ? SolidColorBrush(Color{0xCC, 0xC8, 0xC8, 0xC8})
        : SolidColorBrush(Color{0xCC, 0x5C, 0x5C, 0x5C});
}

FontFamily ui_font() {
    return FontFamily(L"Segoe UI Variable Text, Segoe UI");
}

FontFamily icon_font() {
    return FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets");
}

} // namespace Theme

winrt::hstring to_hstring(const wxString& str) {
    const auto wstr = str.ToStdWstring();
    return winrt::hstring(wstr);
}

wxString strip_mnemonic(const wxString& text) {
    wxString out;
    out.reserve(text.length());
    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] == '&') {
            if (i + 1 < text.length() && text[i + 1] == '&') {
                out.Append('&');
                ++i;
            }
            continue;
        }
        out.Append(text[i]);
    }
    return out;
}

FontIcon make_icon(const wchar_t* glyph, double size) {
    FontIcon icon;
    icon.FontFamily(Theme::icon_font());
    icon.Glyph(glyph);
    icon.FontSize(size);
    return icon;
}

TextBlock make_text(const wxString& text, double font_size, bool semibold) {
    TextBlock tb;
    tb.Text(to_hstring(text));
    tb.FontFamily(Theme::ui_font());
    tb.FontSize(font_size);
    tb.VerticalAlignment(VerticalAlignment::Center);
    if (semibold) {
        tb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
    }
    return tb;
}

void set_tooltip(const winrt::Microsoft::UI::Xaml::UIElement& element, const wxString& text) {
    if (text.IsEmpty())
        return;
    ToolTipService::SetToolTip(element, winrt::box_value(to_hstring(text)));
}

Button make_toolbar_button(const wchar_t* glyph,
                           const wxString& tooltip,
                           std::function<void()> on_click)
{
    Button btn;
    btn.Content(make_icon(glyph, 14.0));
    btn.Background(SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
    btn.BorderThickness(Thickness{0, 0, 0, 0});
    btn.CornerRadius(CornerRadius{4, 4, 4, 4});
    btn.Padding(Thickness{8, 5, 8, 5});
    btn.MinWidth(32.0);
    btn.MinHeight(28.0);
    btn.VerticalAlignment(VerticalAlignment::Center);
    set_tooltip(btn, tooltip);

    if (on_click) {
        btn.Click([cb = std::move(on_click)](auto const&, auto const&) {
            cb();
        });
    }
    return btn;
}

DropDownButton make_wx_menu_dropdown(
    const wxString& label,
    const wchar_t* glyph,
    std::function<wxMenu*()> menu_provider,
    wxEvtHandler* event_target)
{
    DropDownButton btn;
    StackPanel panel;
    panel.Orientation(Orientation::Horizontal);
    panel.Spacing(6.0);
    if (glyph && glyph[0] != L'\0') {
        panel.Children().Append(make_icon(glyph, 14.0));
    }
    if (!label.IsEmpty()) {
        panel.Children().Append(make_text(label, 12.5, false));
    }
    btn.Content(panel);
    btn.Background(SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
    btn.BorderThickness(Thickness{0, 0, 0, 0});
    btn.CornerRadius(CornerRadius{4, 4, 4, 4});
    btn.Padding(Thickness{8, 4, 8, 4});
    btn.MinHeight(28.0);
    btn.VerticalAlignment(VerticalAlignment::Center);

    MenuFlyout flyout;
    flyout.Opening([flyout, provider = std::move(menu_provider), event_target](auto const&, auto const&) {
        if (provider) {
            populate_menu_flyout_from_wx_menu(flyout, provider(), event_target);
        }
    });
    btn.Flyout(flyout);
    return btn;
}

void populate_menu_flyout_from_wx_menu(
    const MenuFlyout& flyout,
    wxMenu* wx_menu,
    wxEvtHandler* event_target)
{
    flyout.Items().Clear();
    append_wx_menu_items(flyout.Items(), wx_menu, event_target);
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
