#pragma once

#ifdef ORCA_HAS_WINUI3

#include <functional>
#include <string>
#include <vector>

namespace winrt::Microsoft::UI::Xaml {
    struct UIElement;
}

namespace Slic3r::GUI::WinUI3 {

/// Declarative descriptor for a single option row inside a WinUI 3 OptionsPanel.
/// Holds only UI metadata and callbacks pointing back to OrcaSlicer's existing handlers.
enum class OptionKind {
    BoolCheck,
    BoolSwitch,
    Number,
    Slider,
    Text,
    Choice,
    RadioGroup,
};

struct OptionDescriptor {
    std::string key;
    std::wstring label;
    std::wstring tooltip;
    std::wstring unit;
    OptionKind kind{OptionKind::Text};
    bool enabled{true};

    // Initial values
    bool bool_value{false};
    double number_value{0.0};
    double min_value{0.0};
    double max_value{100.0};
    double step_value{0.1};
    std::wstring text_value;
    std::vector<std::wstring> choices;
    int selected_index{0};

    // Callbacks back to original OrcaSlicer handlers
    std::function<void(bool)> on_bool_change;
    std::function<void(double)> on_number_change;
    std::function<void(const std::wstring&)> on_text_change;
    std::function<void(int)> on_choice_change;
};

struct OptionGroupDescriptor {
    std::wstring title;
    std::wstring icon_glyph;
    bool is_expanded{true};
    std::vector<OptionDescriptor> options;
};

/// Builds a native WinUI 3 ScrollViewer containing Expander sections populated with
/// real Fluent controls (CheckBox, ToggleSwitch, NumberBox, Slider, TextBox, ComboBox, RadioButton).
winrt::Microsoft::UI::Xaml::UIElement build_options_panel_element(
    const std::vector<OptionGroupDescriptor>& groups,
    bool dark_mode);

/// Builds a single native WinUI 3 Expander for one parameter group.
winrt::Microsoft::UI::Xaml::UIElement build_option_group_element(
    const OptionGroupDescriptor& group,
    bool dark_mode);

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
