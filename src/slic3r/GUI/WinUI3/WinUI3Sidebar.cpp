#ifdef ORCA_HAS_WINUI3

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include "WinUI3Sidebar.hpp"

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
using winrt::Microsoft::UI::Xaml::GridLength;
using winrt::Microsoft::UI::Xaml::GridUnitType;
using winrt::Microsoft::UI::Xaml::HorizontalAlignment;
using winrt::Microsoft::UI::Xaml::Thickness;
using winrt::Microsoft::UI::Xaml::UIElement;
using winrt::Microsoft::UI::Xaml::VerticalAlignment;
using winrt::Microsoft::UI::Xaml::Visibility;
using winrt::Microsoft::UI::Xaml::Controls::AutoSuggestBox;
using winrt::Microsoft::UI::Xaml::Controls::Border;
using winrt::Microsoft::UI::Xaml::Controls::Button;
using winrt::Microsoft::UI::Xaml::Controls::ColumnDefinition;
using winrt::Microsoft::UI::Xaml::Controls::ComboBox;
using winrt::Microsoft::UI::Xaml::Controls::FontIcon;
using winrt::Microsoft::UI::Xaml::Controls::Grid;
using winrt::Microsoft::UI::Xaml::Controls::InfoBar;
using winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity;
using winrt::Microsoft::UI::Xaml::Controls::Orientation;
using winrt::Microsoft::UI::Xaml::Controls::ProgressBar;
using winrt::Microsoft::UI::Xaml::Controls::RowDefinition;
using winrt::Microsoft::UI::Xaml::Controls::StackPanel;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Controls::ToolTipService;
using winrt::Microsoft::UI::Xaml::Controls::Primitives::ToggleButton;
using winrt::Microsoft::UI::Xaml::Media::FontFamily;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;

SolidColorBrush orca_teal() { return SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}); }
SolidColorBrush white_brush() { return SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}); }
SolidColorBrush panel_bg(bool dark) {
    return dark ? SolidColorBrush(Color{0xFF, 0x20, 0x20, 0x20})
                : SolidColorBrush(Color{0xFF, 0xF3, 0xF3, 0xF3});
}
SolidColorBrush card_bg(bool dark) {
    return dark ? SolidColorBrush(Color{0xFF, 0x2B, 0x2B, 0x2B})
                : SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF});
}
SolidColorBrush border_clr(bool dark) {
    return dark ? SolidColorBrush(Color{0x30, 0xFF, 0xFF, 0xFF})
                : SolidColorBrush(Color{0x1A, 0x00, 0x00, 0x00});
}
SolidColorBrush fg_pri(bool dark) {
    return dark ? SolidColorBrush(Color{0xFF, 0xF5, 0xF5, 0xF5})
                : SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A});
}
SolidColorBrush fg_sec(bool dark) {
    return dark ? SolidColorBrush(Color{0xCC, 0xC8, 0xC8, 0xC8})
                : SolidColorBrush(Color{0xCC, 0x5C, 0x5C, 0x5C});
}
FontFamily ui_font() { return FontFamily(L"Segoe UI Variable Text, Segoe UI"); }
FontFamily ico_font() { return FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets"); }

FontIcon glyph_icon(const wchar_t* glyph, double size = 13.0) {
    FontIcon i;
    i.FontFamily(ico_font());
    i.Glyph(glyph);
    i.FontSize(size);
    return i;
}

UIElement make_preset_row(
    const wchar_t* title,
    const wchar_t* icon_glyph,
    const std::vector<std::wstring>& items,
    int selected_index,
    const wchar_t* action_glyph,
    const wchar_t* action_tip,
    std::function<void(int)> on_change,
    std::function<void()> on_action,
    bool dark)
{
    StackPanel section;
    section.Orientation(Orientation::Vertical);
    section.Spacing(3.0);

    StackPanel hdr;
    hdr.Orientation(Orientation::Horizontal);
    hdr.Spacing(6.0);
    auto ic = glyph_icon(icon_glyph, 12.0);
    ic.Foreground(orca_teal());
    hdr.Children().Append(ic);
    TextBlock tb;
    tb.Text(title);
    tb.FontFamily(ui_font());
    tb.FontSize(11.5);
    tb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
    tb.Foreground(fg_sec(dark));
    hdr.Children().Append(tb);
    section.Children().Append(hdr);

    Grid row;
    ColumnDefinition c0;
    c0.Width(GridLength{1.0, GridUnitType::Star});
    ColumnDefinition c1;
    c1.Width(GridLength{1.0, GridUnitType::Auto});
    row.ColumnDefinitions().Append(c0);
    row.ColumnDefinitions().Append(c1);

    ComboBox cb;
    cb.HorizontalAlignment(HorizontalAlignment::Stretch);
    cb.FontFamily(ui_font());
    cb.FontSize(12.5);
    for (const auto& s : items) {
        cb.Items().Append(winrt::box_value(winrt::hstring(s)));
    }
    if (!items.empty()) {
        const int idx = (selected_index >= 0 && selected_index < static_cast<int>(items.size()))
            ? selected_index : 0;
        cb.SelectedIndex(idx);
    }
    if (on_change) {
        cb.SelectionChanged([cb, on_change](auto const&, auto const&) {
            on_change(cb.SelectedIndex());
        });
    }
    Grid::SetColumn(cb, 0);
    row.Children().Append(cb);

    Button act;
    act.Content(glyph_icon(action_glyph, 13.0));
    act.Margin(Thickness{4, 0, 0, 0});
    act.Padding(Thickness{7, 6, 7, 6});
    act.CornerRadius(CornerRadius{4, 4, 4, 4});
    ToolTipService::SetToolTip(act, winrt::box_value(action_tip));
    if (on_action) {
        act.Click([on_action](auto const&, auto const&) { on_action(); });
    }
    Grid::SetColumn(act, 1);
    row.Children().Append(act);

    section.Children().Append(row);
    return section;
}

} // namespace

UIElement build_sidebar_element(
    const SidebarModel& model,
    const SidebarCallbacks& callbacks,
    bool dark_mode)
{
    Border root;
    root.Background(panel_bg(dark_mode));
    root.BorderBrush(border_clr(dark_mode));
    root.BorderThickness(Thickness{0, 0, 1, 0});

    Grid shell;
    RowDefinition r_presets;
    r_presets.Height(GridLength{1.0, GridUnitType::Auto});
    RowDefinition r_mode;
    r_mode.Height(GridLength{1.0, GridUnitType::Auto});
    RowDefinition r_cats;
    r_cats.Height(GridLength{1.0, GridUnitType::Auto});
    RowDefinition r_opts;
    r_opts.Height(GridLength{1.0, GridUnitType::Star});
    RowDefinition r_footer;
    r_footer.Height(GridLength{1.0, GridUnitType::Auto});
    shell.RowDefinitions().Append(r_presets);
    shell.RowDefinitions().Append(r_mode);
    shell.RowDefinitions().Append(r_cats);
    shell.RowDefinitions().Append(r_opts);
    shell.RowDefinitions().Append(r_footer);

    // 1. Preset selectors card (Printer / Filament / Process)
    Border preset_card;
    preset_card.Background(card_bg(dark_mode));
    preset_card.BorderBrush(border_clr(dark_mode));
    preset_card.BorderThickness(Thickness{1, 1, 1, 1});
    preset_card.CornerRadius(CornerRadius{8, 8, 8, 8});
    preset_card.Margin(Thickness{8, 8, 8, 4});
    preset_card.Padding(Thickness{10, 8, 10, 10});

    StackPanel preset_stack;
    preset_stack.Orientation(Orientation::Vertical);
    preset_stack.Spacing(8.0);
    preset_stack.Children().Append(make_preset_row(
        L"Printer", L"\xE749", model.printers, model.selected_printer,
        L"\xE70F", L"Edit printer preset",
        callbacks.on_printer_changed, callbacks.on_edit_printer, dark_mode));
    preset_stack.Children().Append(make_preset_row(
        L"Filament", L"\xE790", model.filaments, model.selected_filament,
        L"\xE710", L"Add filament",
        callbacks.on_filament_changed, callbacks.on_add_filament, dark_mode));
    preset_stack.Children().Append(make_preset_row(
        L"Process", L"\xE713", model.processes, model.selected_process,
        L"\xE74E", L"Save process preset",
        callbacks.on_process_changed, callbacks.on_save_process, dark_mode));
    preset_card.Child(preset_stack);
    Grid::SetRow(preset_card, 0);
    shell.Children().Append(preset_card);

    // 2. Global / Objects toggle + Search bar
    Grid mode_row;
    mode_row.Margin(Thickness{8, 4, 8, 4});
    ColumnDefinition cm0; cm0.Width(GridLength{1.0, GridUnitType::Auto});
    ColumnDefinition cm1; cm1.Width(GridLength{1.0, GridUnitType::Star});
    mode_row.ColumnDefinitions().Append(cm0);
    mode_row.ColumnDefinitions().Append(cm1);

    StackPanel mode_toggle;
    mode_toggle.Orientation(Orientation::Horizontal);
    mode_toggle.Spacing(2.0);

    ToggleButton global_btn;
    global_btn.Content(winrt::box_value(L"Global"));
    global_btn.IsChecked(model.global_mode);
    global_btn.FontFamily(ui_font());
    global_btn.FontSize(12.0);
    global_btn.CornerRadius(CornerRadius{4, 4, 4, 4});
    global_btn.Padding(Thickness{10, 4, 10, 4});

    ToggleButton objects_btn;
    objects_btn.Content(winrt::box_value(L"Objects"));
    objects_btn.IsChecked(!model.global_mode);
    objects_btn.FontFamily(ui_font());
    objects_btn.FontSize(12.0);
    objects_btn.CornerRadius(CornerRadius{4, 4, 4, 4});
    objects_btn.Padding(Thickness{10, 4, 10, 4});

    global_btn.Click([global_btn, objects_btn, cb = callbacks.on_mode_changed](auto const&, auto const&) {
        global_btn.IsChecked(true);
        objects_btn.IsChecked(false);
        if (cb) cb(true);
    });
    objects_btn.Click([global_btn, objects_btn, cb = callbacks.on_mode_changed](auto const&, auto const&) {
        global_btn.IsChecked(false);
        objects_btn.IsChecked(true);
        if (cb) cb(false);
    });

    mode_toggle.Children().Append(global_btn);
    mode_toggle.Children().Append(objects_btn);
    Grid::SetColumn(mode_toggle, 0);
    mode_row.Children().Append(mode_toggle);

    AutoSuggestBox search;
    search.PlaceholderText(L"Search settings");
    search.FontFamily(ui_font());
    search.FontSize(12.0);
    search.Margin(Thickness{8, 0, 0, 0});
    search.QueryIcon(winrt::Microsoft::UI::Xaml::Controls::SymbolIcon(
        winrt::Microsoft::UI::Xaml::Controls::Symbol::Find));
    if (callbacks.on_search_changed) {
        search.TextChanged([cb = callbacks.on_search_changed](AutoSuggestBox const& sender, auto const&) {
            cb(std::wstring(sender.Text().c_str()));
        });
    }
    Grid::SetColumn(search, 1);
    mode_row.Children().Append(search);

    Grid::SetRow(mode_row, 1);
    shell.Children().Append(mode_row);

    // 3. Process category strip (Quality, Strength, Speed, Support, Others)
    static const wchar_t* const kCategories[] = {L"Quality", L"Strength", L"Speed", L"Support", L"Others"};
    StackPanel cat_bar;
    cat_bar.Orientation(Orientation::Horizontal);
    cat_bar.Spacing(2.0);
    cat_bar.Margin(Thickness{8, 2, 8, 4});
    for (int i = 0; i < 5; ++i) {
        ToggleButton cat;
        cat.Content(winrt::box_value(kCategories[i]));
        cat.FontFamily(ui_font());
        cat.FontSize(11.5);
        cat.Padding(Thickness{8, 4, 8, 4});
        cat.CornerRadius(CornerRadius{4, 4, 4, 4});
        cat.BorderThickness(Thickness{0, 0, 0, 0});
        const bool is_sel = (i == model.selected_category);
        cat.IsChecked(is_sel);
        if (is_sel) {
            cat.Background(orca_teal());
            cat.Foreground(white_brush());
        } else {
            cat.Background(SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
            cat.Foreground(fg_pri(dark_mode));
        }
        if (callbacks.on_category_changed) {
            cat.Click([i, cb = callbacks.on_category_changed](auto const&, auto const&) {
                cb(i);
            });
        }
        cat_bar.Children().Append(cat);
    }
    Grid::SetRow(cat_bar, 2);
    shell.Children().Append(cat_bar);

    // 4. Parameter groups ScrollViewer
    auto opts_el = build_options_panel_element(model.groups, dark_mode);
    Grid::SetRow(opts_el.as<winrt::Microsoft::UI::Xaml::FrameworkElement>(), 3);
    opts_el.as<winrt::Microsoft::UI::Xaml::FrameworkElement>().Margin(Thickness{4, 0, 4, 0});
    shell.Children().Append(opts_el);

    // 5. Footer (Status InfoBar + ProgressBar + Slice Plate primary action button)
    StackPanel footer;
    footer.Orientation(Orientation::Vertical);
    footer.Spacing(6.0);
    footer.Margin(Thickness{8, 6, 8, 8});

    if (!model.status_message.empty()) {
        InfoBar info;
        info.IsOpen(true);
        info.IsClosable(false);
        info.Severity(InfoBarSeverity::Informational);
        info.Message(winrt::hstring(model.status_message));
        footer.Children().Append(info);
    }

    ProgressBar prog;
    prog.Minimum(0.0);
    prog.Maximum(100.0);
    prog.Value(model.slice_progress);
    prog.Foreground(orca_teal());
    prog.Visibility(model.is_slicing ? Visibility::Visible : Visibility::Collapsed);
    footer.Children().Append(prog);

    Button slice_btn;
    slice_btn.HorizontalAlignment(HorizontalAlignment::Stretch);
    slice_btn.Background(orca_teal());
    slice_btn.Foreground(white_brush());
    slice_btn.CornerRadius(CornerRadius{6, 6, 6, 6});
    slice_btn.Padding(Thickness{12, 8, 12, 8});
    slice_btn.FontFamily(ui_font());
    slice_btn.FontSize(13.5);
    slice_btn.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
    slice_btn.Content(winrt::box_value(model.is_slicing ? L"Slicing..." : L"Slice plate"));
    if (callbacks.on_slice_clicked) {
        slice_btn.Click([cb = callbacks.on_slice_clicked](auto const&, auto const&) { cb(); });
    }
    footer.Children().Append(slice_btn);

    Grid::SetRow(footer, 4);
    shell.Children().Append(footer);

    root.Child(shell);
    return root;
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
