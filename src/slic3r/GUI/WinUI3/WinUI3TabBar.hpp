#pragma once

#ifdef ORCA_HAS_WINUI3

#include "WinUI3Host.hpp"

#include <wx/string.h>
#include <functional>

namespace Slic3r::GUI::WinUI3 {

/// Native WinUI 3 XAML Island surface for OrcaSlicer's top-level navigation tabs
/// (TabButtonsListCtrl). Emits selection callbacks that forward directly to the
/// existing wxCUSTOMEVT_TABBOOK_SEL_CHANGED event pipeline.
class TabBar : public Host {
public:
    explicit TabBar(wxWindow* parent, std::function<void(int index)> on_select);
    ~TabBar() override;

    void insert_page(size_t index, const wxString& text, bool selected = false);
    void remove_page(size_t index);
    void set_selection(int index);
    void set_page_text(size_t index, const wxString& text);
    void show_new_tag(size_t index, bool show);
    void set_footer_text(const wxString& text);
    void apply_theme(bool dark_mode);

private:
    void build_ui();
    void rebuild_items();

    std::function<void(int)> m_on_select;
    struct UiImpl;
    UiImpl* m_ui{nullptr};
};

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
