#pragma once

#ifdef ORCA_HAS_WINUI3

#include "WinUI3Host.hpp"

#include <wx/string.h>
#include <functional>

class wxFrame;
class wxMenu;

namespace Slic3r::GUI::WinUI3 {

/// Native WinUI 3 XAML Island surface replacing the painted BBLTopbar strip.
/// All actions delegate back to the original BBLTopbar / MainFrame handlers and wxMenu objects.
class TopBar : public Host {
public:
    struct Callbacks {
        std::function<void()> on_open_project;
        std::function<void()> on_save_project;
        std::function<void()> on_undo;
        std::function<void()> on_redo;
        std::function<void()> on_minimize;
        std::function<void()> on_toggle_maximize;
        std::function<void()> on_close;
        std::function<wxMenu*()> get_file_menu;
        std::function<wxMenu*()> get_top_menu;
        std::function<wxMenu*()> get_calib_menu;
    };

    TopBar(wxWindow* parent, wxFrame* target_frame, Callbacks callbacks);
    ~TopBar() override;

    void set_title(const wxString& title);
    void set_undo_redo_enabled(bool undo_enabled, bool redo_enabled);
    void set_calibration_visible(bool visible);
    void set_maximized_state(bool maximized);
    void apply_theme(bool dark_mode);

private:
    void build_ui();

    wxFrame* m_target_frame{nullptr};
    Callbacks m_callbacks;

    struct UiImpl;
    UiImpl* m_ui{nullptr};
};

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
