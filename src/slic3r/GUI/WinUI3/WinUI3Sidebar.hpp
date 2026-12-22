#pragma once

#ifdef ORCA_HAS_WINUI3

#include "WinUI3OptionsPanel.hpp"

#include <functional>
#include <string>
#include <vector>

namespace winrt::Microsoft::UI::Xaml {
    struct UIElement;
}

namespace Slic3r::GUI::WinUI3 {

/// Plain data model for OrcaSlicer's left Sidebar (Printer / Filament / Process presets +
/// Global/Objects toggle + category tabs + parameter groups + Slice action bar).
struct SidebarModel {
    std::vector<std::wstring> printers;
    int selected_printer{0};

    std::vector<std::wstring> filaments;
    int selected_filament{0};

    std::vector<std::wstring> processes;
    int selected_process{0};

    bool global_mode{true}; // true = Global, false = Objects
    int selected_category{0}; // 0=Quality, 1=Strength, 2=Speed, 3=Support, 4=Others

    std::vector<OptionGroupDescriptor> groups;

    bool is_slicing{false};
    double slice_progress{0.0};
    std::wstring status_message;
};

struct SidebarCallbacks {
    std::function<void(int)> on_printer_changed;
    std::function<void()> on_edit_printer;
    std::function<void(int)> on_filament_changed;
    std::function<void()> on_add_filament;
    std::function<void(int)> on_process_changed;
    std::function<void()> on_save_process;
    std::function<void(bool global)> on_mode_changed;
    std::function<void(int category)> on_category_changed;
    std::function<void(const std::wstring& query)> on_search_changed;
    std::function<void()> on_slice_clicked;
};

/// Builds a complete native WinUI 3 Sidebar surface (usable directly inside WinUI3::Host
/// for ParamsPanel or standalone in integration tests).
winrt::Microsoft::UI::Xaml::UIElement build_sidebar_element(
    const SidebarModel& model,
    const SidebarCallbacks& callbacks,
    bool dark_mode);

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
