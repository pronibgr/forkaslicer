#ifdef ORCA_HAS_WINUI3

#include "WinUI3TopBar.hpp"
#include "WinUI3Controls.hpp"
#include "WinUI3Runtime.hpp"

#include <wx/frame.h>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace Slic3r::GUI::WinUI3 {

using winrt::Microsoft::UI::Xaml::CornerRadius;
using winrt::Microsoft::UI::Xaml::GridLength;
using winrt::Microsoft::UI::Xaml::GridUnitType;
using winrt::Microsoft::UI::Xaml::HorizontalAlignment;
using winrt::Microsoft::UI::Xaml::Thickness;
using winrt::Microsoft::UI::Xaml::VerticalAlignment;
using winrt::Microsoft::UI::Xaml::Visibility;
using winrt::Microsoft::UI::Xaml::Controls::Border;
using winrt::Microsoft::UI::Xaml::Controls::Button;
using winrt::Microsoft::UI::Xaml::Controls::ColumnDefinition;
using winrt::Microsoft::UI::Xaml::Controls::DropDownButton;
using winrt::Microsoft::UI::Xaml::Controls::FontIcon;
using winrt::Microsoft::UI::Xaml::Controls::Grid;
using winrt::Microsoft::UI::Xaml::Controls::Orientation;
using winrt::Microsoft::UI::Xaml::Controls::StackPanel;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;

struct TopBar::UiImpl {
    Border root{nullptr};
    Button undo_btn{nullptr};
    Button redo_btn{nullptr};
    DropDownButton calib_btn{nullptr};
    TextBlock title_text{nullptr};
    FontIcon max_icon{nullptr};
    bool is_maximized{false};
};

TopBar::TopBar(wxWindow* parent, wxFrame* target_frame, Callbacks callbacks)
    : Host(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize)
    , m_target_frame(target_frame)
    , m_callbacks(std::move(callbacks))
    , m_ui(new UiImpl())
{
    if (is_island_ready()) {
        build_ui();
    }
}

TopBar::~TopBar() {
    delete m_ui;
    m_ui = nullptr;
}

void TopBar::build_ui() {
    const bool dark = Runtime::is_dark_mode();

    Border root;
    root.Background(Theme::surface_bg_brush(dark));
    root.BorderBrush(Theme::border_brush(dark));
    root.BorderThickness(Thickness{0, 0, 0, 1});

    Grid layout;
    ColumnDefinition col_left;
    col_left.Width(GridLength{1.0, GridUnitType::Auto});
    ColumnDefinition col_center;
    col_center.Width(GridLength{1.0, GridUnitType::Star});
    ColumnDefinition col_right;
    col_right.Width(GridLength{1.0, GridUnitType::Auto});
    layout.ColumnDefinitions().Append(col_left);
    layout.ColumnDefinitions().Append(col_center);
    layout.ColumnDefinitions().Append(col_right);

    // Left toolbar strip (File menu, Open, Save, Undo, Redo, Calibration)
    StackPanel left_panel;
    left_panel.Orientation(Orientation::Horizontal);
    left_panel.Spacing(2.0);
    left_panel.Margin(Thickness{6, 0, 6, 0});
    left_panel.VerticalAlignment(VerticalAlignment::Center);

    auto file_btn = make_wx_menu_dropdown(
        wxString::FromUTF8("File"), L"\xE700", m_callbacks.get_file_menu, m_target_frame);
    left_panel.Children().Append(file_btn);

    auto top_menu_btn = make_wx_menu_dropdown(
        wxString(), L"\xE712", m_callbacks.get_top_menu, m_target_frame);
    left_panel.Children().Append(top_menu_btn);

    left_panel.Children().Append(make_toolbar_button(
        L"\xE8E5", wxString::FromUTF8("Open Project"), m_callbacks.on_open_project));
    left_panel.Children().Append(make_toolbar_button(
        L"\xE74E", wxString::FromUTF8("Save Project"), m_callbacks.on_save_project));

    m_ui->undo_btn = make_toolbar_button(
        L"\xE7A7", wxString::FromUTF8("Undo"), m_callbacks.on_undo);
    left_panel.Children().Append(m_ui->undo_btn);

    m_ui->redo_btn = make_toolbar_button(
        L"\xE7A6", wxString::FromUTF8("Redo"), m_callbacks.on_redo);
    left_panel.Children().Append(m_ui->redo_btn);

    m_ui->calib_btn = make_wx_menu_dropdown(
        wxString::FromUTF8("Calibration"), L"\xE9D9", m_callbacks.get_calib_menu, m_target_frame);
    left_panel.Children().Append(m_ui->calib_btn);

    Grid::SetColumn(left_panel, 0);
    layout.Children().Append(left_panel);

    // Center title
    m_ui->title_text = make_text(wxString::FromUTF8("OrcaSlicer"), 12.5, true);
    m_ui->title_text.HorizontalAlignment(HorizontalAlignment::Center);
    m_ui->title_text.Foreground(Theme::text_primary_brush(dark));
    m_ui->title_text.IsHitTestVisible(false);
    Grid::SetColumn(m_ui->title_text, 1);
    layout.Children().Append(m_ui->title_text);

    // Right caption controls (Minimize, Maximize/Restore, Close)
    StackPanel right_panel;
    right_panel.Orientation(Orientation::Horizontal);
    right_panel.VerticalAlignment(VerticalAlignment::Stretch);

    auto min_btn = make_toolbar_button(
        L"\xE921", wxString::FromUTF8("Minimize"), m_callbacks.on_minimize);
    min_btn.MinWidth(44.0);
    min_btn.CornerRadius(CornerRadius{0, 0, 0, 0});
    right_panel.Children().Append(min_btn);

    Button max_btn;
    m_ui->max_icon = make_icon(L"\xE922", 11.0);
    max_btn.Content(m_ui->max_icon);
    max_btn.Background(SolidColorBrush(winrt::Windows::UI::Color{0x00, 0x00, 0x00, 0x00}));
    max_btn.BorderThickness(Thickness{0, 0, 0, 0});
    max_btn.CornerRadius(CornerRadius{0, 0, 0, 0});
    max_btn.MinWidth(44.0);
    max_btn.VerticalAlignment(VerticalAlignment::Stretch);
    set_tooltip(max_btn, wxString::FromUTF8("Maximize"));
    max_btn.Click([this](auto const&, auto const&) {
        if (m_callbacks.on_toggle_maximize)
            m_callbacks.on_toggle_maximize();
    });
    right_panel.Children().Append(max_btn);

    auto close_btn = make_toolbar_button(
        L"\xE8BB", wxString::FromUTF8("Close"), m_callbacks.on_close);
    close_btn.MinWidth(44.0);
    close_btn.CornerRadius(CornerRadius{0, 0, 0, 0});
    right_panel.Children().Append(close_btn);

    Grid::SetColumn(right_panel, 2);
    layout.Children().Append(right_panel);

    root.Child(layout);
    m_ui->root = root;
    set_content(root);
}

void TopBar::set_title(const wxString& title) {
    if (!m_ui || !m_ui->title_text)
        return;
    m_ui->title_text.Text(to_hstring(title));
}

void TopBar::set_undo_redo_enabled(bool undo_enabled, bool redo_enabled) {
    if (!m_ui)
        return;
    if (m_ui->undo_btn)
        m_ui->undo_btn.IsEnabled(undo_enabled);
    if (m_ui->redo_btn)
        m_ui->redo_btn.IsEnabled(redo_enabled);
}

void TopBar::set_calibration_visible(bool visible) {
    if (!m_ui || !m_ui->calib_btn)
        return;
    m_ui->calib_btn.Visibility(visible ? Visibility::Visible : Visibility::Collapsed);
}

void TopBar::set_maximized_state(bool maximized) {
    if (!m_ui || !m_ui->max_icon)
        return;
    m_ui->is_maximized = maximized;
    m_ui->max_icon.Glyph(maximized ? L"\xE923" : L"\xE922");
}

void TopBar::apply_theme(bool dark_mode) {
    if (!m_ui || !m_ui->root)
        return;
    set_theme(dark_mode);
    m_ui->root.Background(Theme::surface_bg_brush(dark_mode));
    m_ui->root.BorderBrush(Theme::border_brush(dark_mode));
    if (m_ui->title_text) {
        m_ui->title_text.Foreground(Theme::text_primary_brush(dark_mode));
    }
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
