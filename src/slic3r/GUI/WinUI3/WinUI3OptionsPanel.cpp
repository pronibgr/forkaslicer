#ifdef ORCA_HAS_WINUI3

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include "WinUI3OptionsPanel.hpp"
#include "WinUI3ValueAdapter.hpp"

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
using winrt::Microsoft::UI::Xaml::Controls::Border;
using winrt::Microsoft::UI::Xaml::Controls::CheckBox;
using winrt::Microsoft::UI::Xaml::Controls::ColumnDefinition;
using winrt::Microsoft::UI::Xaml::Controls::ComboBox;
using winrt::Microsoft::UI::Xaml::Controls::Expander;
using winrt::Microsoft::UI::Xaml::Controls::FontIcon;
using winrt::Microsoft::UI::Xaml::Controls::Grid;
using winrt::Microsoft::UI::Xaml::Controls::NumberBox;
using winrt::Microsoft::UI::Xaml::Controls::NumberBoxSpinButtonPlacementMode;
using winrt::Microsoft::UI::Xaml::Controls::Orientation;
using winrt::Microsoft::UI::Xaml::Controls::RadioButton;
using winrt::Microsoft::UI::Xaml::Controls::ScrollViewer;
using winrt::Microsoft::UI::Xaml::Controls::Slider;
using winrt::Microsoft::UI::Xaml::Controls::StackPanel;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Controls::TextBox;
using winrt::Microsoft::UI::Xaml::Controls::ToggleSwitch;
using winrt::Microsoft::UI::Xaml::Controls::ToolTipService;
using winrt::Microsoft::UI::Xaml::Media::FontFamily;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;

SolidColorBrush fg_primary(bool dark) {
    return dark ? SolidColorBrush(Color{0xFF, 0xF5, 0xF5, 0xF5})
                : SolidColorBrush(Color{0xFF, 0x1A, 0x1A, 0x1A});
}

SolidColorBrush fg_secondary(bool dark) {
    return dark ? SolidColorBrush(Color{0xCC, 0xC8, 0xC8, 0xC8})
                : SolidColorBrush(Color{0xCC, 0x5C, 0x5C, 0x5C});
}

SolidColorBrush card_bg(bool dark) {
    return dark ? SolidColorBrush(Color{0xFF, 0x2B, 0x2B, 0x2B})
                : SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF});
}

SolidColorBrush card_border(bool dark) {
    return dark ? SolidColorBrush(Color{0x28, 0xFF, 0xFF, 0xFF})
                : SolidColorBrush(Color{0x18, 0x00, 0x00, 0x00});
}

FontFamily ui_font_family() {
    return FontFamily(L"Segoe UI Variable Text, Segoe UI");
}

FontFamily icon_font_family() {
    return FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets");
}

void attach_tooltip(const UIElement& el, const std::wstring& tip) {
    if (!tip.empty()) {
        ToolTipService::SetToolTip(el, winrt::box_value(winrt::hstring(tip)));
    }
}

UIElement build_option_row(const OptionDescriptor& opt, bool dark) {
    Grid row;
    row.Margin(Thickness{0, 3, 0, 3});
    ColumnDefinition col_label;
    col_label.Width(GridLength{1.0, GridUnitType::Star});
    ColumnDefinition col_ctrl;
    col_ctrl.Width(GridLength{155.0, GridUnitType::Pixel});
    row.ColumnDefinitions().Append(col_label);
    row.ColumnDefinitions().Append(col_ctrl);

    TextBlock label;
    label.Text(winrt::hstring(opt.label));
    label.FontFamily(ui_font_family());
    label.FontSize(12.5);
    label.Foreground(fg_primary(dark));
    label.VerticalAlignment(VerticalAlignment::Center);
    label.TextTrimming(winrt::Microsoft::UI::Xaml::TextTrimming::CharacterEllipsis);
    Grid::SetColumn(label, 0);
    row.Children().Append(label);

    UIElement ctrl{nullptr};

    switch (opt.kind) {
    case OptionKind::BoolCheck: {
        CheckBox cb;
        cb.IsChecked(opt.bool_value);
        cb.IsEnabled(opt.enabled);
        cb.HorizontalAlignment(HorizontalAlignment::Right);
        cb.MinWidth(0.0);
        if (opt.on_bool_change) {
            cb.Checked([fn = opt.on_bool_change](auto const&, auto const&) { fn(true); });
            cb.Unchecked([fn = opt.on_bool_change](auto const&, auto const&) { fn(false); });
        }
        ctrl = cb;
        break;
    }
    case OptionKind::BoolSwitch: {
        ToggleSwitch sw;
        sw.IsOn(opt.bool_value);
        sw.IsEnabled(opt.enabled);
        sw.OnContent(winrt::box_value(L""));
        sw.OffContent(winrt::box_value(L""));
        sw.MinWidth(0.0);
        sw.HorizontalAlignment(HorizontalAlignment::Right);
        if (opt.on_bool_change) {
            sw.Toggled([sw, fn = opt.on_bool_change](auto const&, auto const&) { fn(sw.IsOn()); });
        }
        ctrl = sw;
        break;
    }
    case OptionKind::Number: {
        NumberBox nb;
        try {
            nb.Value(opt.number_value);
            nb.Minimum(opt.min_value);
            nb.Maximum(opt.max_value);
            nb.SmallChange(opt.step_value);
            nb.SpinButtonPlacementMode(NumberBoxSpinButtonPlacementMode::Compact);
            nb.IsEnabled(opt.enabled);
            nb.FontFamily(ui_font_family());
            nb.FontSize(12.5);
            if (opt.on_number_change) {
                nb.ValueChanged([min_v = opt.min_value, max_v = opt.max_value, def_v = opt.number_value, fn = opt.on_number_change](
                                    auto const&, winrt::Microsoft::UI::Xaml::Controls::NumberBoxValueChangedEventArgs const& args) {
                    const double clamped = ValueAdapter::clamp_number(args.NewValue(), min_v, max_v, def_v);
                    fn(clamped);
                });
            }
        } catch (...) {
        }
        if (!opt.unit.empty()) {
            Grid num_wrap;
            ColumnDefinition c_nb;
            c_nb.Width(GridLength{1.0, GridUnitType::Star});
            ColumnDefinition c_u;
            c_u.Width(GridLength{1.0, GridUnitType::Auto});
            num_wrap.ColumnDefinitions().Append(c_nb);
            num_wrap.ColumnDefinitions().Append(c_u);
            Grid::SetColumn(nb, 0);
            num_wrap.Children().Append(nb);

            TextBlock unit_tb;
            unit_tb.Text(winrt::hstring(opt.unit));
            unit_tb.FontFamily(ui_font_family());
            unit_tb.FontSize(11.5);
            unit_tb.Foreground(fg_secondary(dark));
            unit_tb.Margin(Thickness{5, 0, 0, 0});
            unit_tb.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(unit_tb, 1);
            num_wrap.Children().Append(unit_tb);
            ctrl = num_wrap;
        } else {
            ctrl = nb;
        }
        break;
    }
    case OptionKind::Slider: {
        Grid s_wrap;
        ColumnDefinition c_s;
        c_s.Width(GridLength{1.0, GridUnitType::Star});
        ColumnDefinition c_v;
        c_v.Width(GridLength{38.0, GridUnitType::Pixel});
        s_wrap.ColumnDefinitions().Append(c_s);
        s_wrap.ColumnDefinitions().Append(c_v);

        Slider sl;
        sl.Minimum(opt.min_value);
        sl.Maximum(opt.max_value);
        sl.StepFrequency(opt.step_value);
        sl.Value(opt.number_value);
        sl.IsEnabled(opt.enabled);
        sl.VerticalAlignment(VerticalAlignment::Center);

        TextBlock val_tb;
        val_tb.Text(winrt::hstring(ValueAdapter::format_number(opt.number_value, 2) + opt.unit));
        val_tb.FontFamily(ui_font_family());
        val_tb.FontSize(11.5);
        val_tb.Foreground(fg_secondary(dark));
        val_tb.HorizontalAlignment(HorizontalAlignment::Right);
        val_tb.VerticalAlignment(VerticalAlignment::Center);

        sl.ValueChanged([val_tb, unit = opt.unit, fn = opt.on_number_change](
                            auto const&, winrt::Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args) {
            const double v = args.NewValue();
            val_tb.Text(winrt::hstring(ValueAdapter::format_number(v, 2) + unit));
            if (fn) fn(v);
        });

        Grid::SetColumn(sl, 0);
        Grid::SetColumn(val_tb, 1);
        s_wrap.Children().Append(sl);
        s_wrap.Children().Append(val_tb);
        ctrl = s_wrap;
        break;
    }
    case OptionKind::Text: {
        TextBox tb;
        tb.Text(winrt::hstring(opt.text_value));
        tb.IsEnabled(opt.enabled);
        tb.FontFamily(ui_font_family());
        tb.FontSize(12.5);
        if (opt.on_text_change) {
            tb.TextChanged([tb, fn = opt.on_text_change](auto const&, auto const&) {
                fn(std::wstring(tb.Text().c_str()));
            });
        }
        ctrl = tb;
        break;
    }
    case OptionKind::Choice: {
        ComboBox cb;
        cb.HorizontalAlignment(HorizontalAlignment::Stretch);
        cb.IsEnabled(opt.enabled);
        cb.FontFamily(ui_font_family());
        cb.FontSize(12.5);
        for (const auto& c : opt.choices) {
            cb.Items().Append(winrt::box_value(winrt::hstring(c)));
        }
        if (!opt.choices.empty()) {
            const int idx = (opt.selected_index >= 0 && opt.selected_index < static_cast<int>(opt.choices.size()))
                ? opt.selected_index : 0;
            cb.SelectedIndex(idx);
        }
        if (opt.on_choice_change) {
            cb.SelectionChanged([cb, fn = opt.on_choice_change](auto const&, auto const&) {
                fn(cb.SelectedIndex());
            });
        }
        ctrl = cb;
        break;
    }
    case OptionKind::RadioGroup: {
        StackPanel rg;
        rg.Orientation(Orientation::Horizontal);
        rg.Spacing(8.0);
        const std::wstring grp_name = ValueAdapter::utf8_to_wide(opt.key.empty() ? "orca_rg" : opt.key);
        for (size_t i = 0; i < opt.choices.size(); ++i) {
            RadioButton rb;
            rb.Content(winrt::box_value(winrt::hstring(opt.choices[i])));
            rb.GroupName(winrt::hstring(grp_name));
            rb.IsChecked(static_cast<int>(i) == opt.selected_index);
            rb.IsEnabled(opt.enabled);
            rb.FontFamily(ui_font_family());
            rb.FontSize(12.0);
            rb.MinWidth(0.0);
            if (opt.on_choice_change) {
                const int idx = static_cast<int>(i);
                rb.Checked([idx, fn = opt.on_choice_change](auto const&, auto const&) {
                    fn(idx);
                });
            }
            rg.Children().Append(rb);
        }
        ctrl = rg;
        break;
    }
    }

    if (ctrl) {
        attach_tooltip(ctrl, opt.tooltip);
        Grid::SetColumn(ctrl.as<winrt::Microsoft::UI::Xaml::FrameworkElement>(), 1);
        row.Children().Append(ctrl);
    }
    return row;
}

} // namespace

UIElement build_option_group_element(const OptionGroupDescriptor& group, bool dark_mode) {
    Expander exp;
    exp.HorizontalAlignment(HorizontalAlignment::Stretch);
    exp.HorizontalContentAlignment(HorizontalAlignment::Stretch);
    exp.IsExpanded(group.is_expanded);
    exp.CornerRadius(CornerRadius{8, 8, 8, 8});
    exp.Background(card_bg(dark_mode));
    exp.BorderBrush(card_border(dark_mode));
    exp.BorderThickness(Thickness{1, 1, 1, 1});
    exp.Margin(Thickness{0, 0, 0, 6});

    StackPanel header;
    header.Orientation(Orientation::Horizontal);
    header.Spacing(8.0);
    if (!group.icon_glyph.empty()) {
        FontIcon icon;
        icon.FontFamily(icon_font_family());
        icon.Glyph(winrt::hstring(group.icon_glyph));
        icon.FontSize(14.0);
        icon.Foreground(SolidColorBrush(Color{0xFF, 0x00, 0x96, 0x88}));
        header.Children().Append(icon);
    }
    TextBlock title;
    title.Text(winrt::hstring(group.title));
    title.FontFamily(ui_font_family());
    title.FontSize(13.0);
    title.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
    title.Foreground(fg_primary(dark_mode));
    header.Children().Append(title);
    exp.Header(header);

    StackPanel body;
    body.Orientation(Orientation::Vertical);
    body.Spacing(4.0);
    body.Padding(Thickness{2, 2, 2, 2});
    for (const auto& opt : group.options) {
        body.Children().Append(build_option_row(opt, dark_mode));
    }
    exp.Content(body);
    return exp;
}

UIElement build_options_panel_element(const std::vector<OptionGroupDescriptor>& groups, bool dark_mode) {
    ScrollViewer scroll;
    scroll.VerticalScrollBarVisibility(winrt::Microsoft::UI::Xaml::Controls::ScrollBarVisibility::Auto);
    scroll.HorizontalScrollBarVisibility(winrt::Microsoft::UI::Xaml::Controls::ScrollBarVisibility::Disabled);

    StackPanel list;
    list.Orientation(Orientation::Vertical);
    list.Spacing(4.0);
    list.Padding(Thickness{4, 4, 4, 8});
    for (const auto& grp : groups) {
        list.Children().Append(build_option_group_element(grp, dark_mode));
    }
    scroll.Content(list);
    return scroll;
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
