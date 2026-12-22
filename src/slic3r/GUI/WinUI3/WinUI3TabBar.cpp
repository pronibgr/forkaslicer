#ifdef ORCA_HAS_WINUI3

#include "WinUI3TabBar.hpp"
#include "WinUI3Controls.hpp"
#include "WinUI3Runtime.hpp"

#include <vector>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace Slic3r::GUI::WinUI3 {

using winrt::Windows::UI::Color;
using winrt::Microsoft::UI::Xaml::CornerRadius;
using winrt::Microsoft::UI::Xaml::HorizontalAlignment;
using winrt::Microsoft::UI::Xaml::Thickness;
using winrt::Microsoft::UI::Xaml::VerticalAlignment;
using winrt::Microsoft::UI::Xaml::Visibility;
using winrt::Microsoft::UI::Xaml::Controls::Border;
using winrt::Microsoft::UI::Xaml::Controls::Orientation;
using winrt::Microsoft::UI::Xaml::Controls::StackPanel;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Controls::Primitives::ToggleButton;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;

struct TabBar::UiImpl {
    struct PageItem {
        wxString text;
        bool show_new{false};
        ToggleButton button{nullptr};
        Border indicator{nullptr};
    };

    Border root{nullptr};
    StackPanel items_panel{nullptr};
    TextBlock footer_text{nullptr};
    std::vector<PageItem> pages;
    int selection{-1};
    bool updating_checks{false};
};

TabBar::TabBar(wxWindow* parent, std::function<void(int index)> on_select)
    : Host(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize)
    , m_on_select(std::move(on_select))
    , m_ui(new UiImpl())
{
    if (is_island_ready()) {
        build_ui();
    }
}

TabBar::~TabBar() {
    delete m_ui;
    m_ui = nullptr;
}

void TabBar::build_ui() {
    const bool dark = Runtime::is_dark_mode();

    Border root;
    root.Background(Theme::surface_alt_bg_brush(dark));
    root.BorderBrush(Theme::border_brush(dark));
    root.BorderThickness(Thickness{0, 0, 1, 0});

    StackPanel outer;
    outer.Orientation(Orientation::Vertical);
    outer.Spacing(4.0);
    outer.Padding(Thickness{6, 8, 6, 8});

    m_ui->items_panel = StackPanel();
    m_ui->items_panel.Orientation(Orientation::Vertical);
    m_ui->items_panel.Spacing(4.0);
    outer.Children().Append(m_ui->items_panel);

    m_ui->footer_text = make_text(wxString(), 11.0, false);
    m_ui->footer_text.Foreground(Theme::text_secondary_brush(dark));
    m_ui->footer_text.Margin(Thickness{6, 12, 6, 0});
    m_ui->footer_text.Visibility(Visibility::Collapsed);
    outer.Children().Append(m_ui->footer_text);

    root.Child(outer);
    m_ui->root = root;
    set_content(root);
}

void TabBar::rebuild_items() {
    if (!m_ui || !m_ui->items_panel)
        return;

    const bool dark = Runtime::is_dark_mode();
    m_ui->items_panel.Children().Clear();

    for (size_t i = 0; i < m_ui->pages.size(); ++i) {
        auto& item = m_ui->pages[i];
        const bool is_sel = (static_cast<int>(i) == m_ui->selection);

        ToggleButton btn;
        btn.HorizontalAlignment(HorizontalAlignment::Stretch);
        btn.HorizontalContentAlignment(HorizontalAlignment::Left);
        btn.CornerRadius(CornerRadius{6, 6, 6, 6});
        btn.BorderThickness(Thickness{0, 0, 0, 0});
        btn.Padding(Thickness{8, 7, 10, 7});
        btn.IsChecked(is_sel);
        btn.Background(is_sel
            ? SolidColorBrush(dark ? Color{0x33, 0xFF, 0xFF, 0xFF} : Color{0x14, 0x00, 0x00, 0x00})
            : SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));

        StackPanel content;
        content.Orientation(Orientation::Horizontal);
        content.Spacing(8.0);

        // Fluent selection pill in OrcaSlicer teal
        Border pill;
        pill.Width(3.0);
        pill.Height(16.0);
        pill.CornerRadius(CornerRadius{2, 2, 2, 2});
        pill.VerticalAlignment(VerticalAlignment::Center);
        pill.Background(is_sel ? Theme::orca_accent_brush() : SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
        content.Children().Append(pill);

        auto label = make_text(item.text, 13.0, is_sel);
        label.Foreground(Theme::text_primary_brush(dark));
        content.Children().Append(label);

        if (item.show_new) {
            Border badge;
            badge.CornerRadius(CornerRadius{4, 4, 4, 4});
            badge.Padding(Thickness{5, 1, 5, 1});
            badge.Background(Theme::orca_accent_brush());
            auto badge_text = make_text(wxString::FromUTF8("NEW"), 9.5, true);
            badge_text.Foreground(SolidColorBrush(Color{0xFF, 0xFF, 0xFF, 0xFF}));
            badge.Child(badge_text);
            content.Children().Append(badge);
        }

        btn.Content(content);

        const int idx = static_cast<int>(i);
        btn.Click([this, idx](auto const&, auto const&) {
            if (m_ui->updating_checks)
                return;
            set_selection(idx);
            if (m_on_select)
                m_on_select(idx);
        });

        item.button = btn;
        item.indicator = pill;
        m_ui->items_panel.Children().Append(btn);
    }
}

void TabBar::insert_page(size_t index, const wxString& text, bool selected) {
    if (!m_ui)
        return;
    if (index > m_ui->pages.size())
        index = m_ui->pages.size();
    UiImpl::PageItem item;
    item.text = text;
    m_ui->pages.insert(m_ui->pages.begin() + static_cast<ptrdiff_t>(index), std::move(item));
    if (selected)
        m_ui->selection = static_cast<int>(index);
    rebuild_items();
}

void TabBar::remove_page(size_t index) {
    if (!m_ui || index >= m_ui->pages.size())
        return;
    m_ui->pages.erase(m_ui->pages.begin() + static_cast<ptrdiff_t>(index));
    if (m_ui->selection >= static_cast<int>(m_ui->pages.size()))
        m_ui->selection = static_cast<int>(m_ui->pages.size()) - 1;
    rebuild_items();
}

void TabBar::set_selection(int index) {
    if (!m_ui)
        return;
    m_ui->selection = index;
    m_ui->updating_checks = true;
    const bool dark = Runtime::is_dark_mode();
    for (size_t i = 0; i < m_ui->pages.size(); ++i) {
        auto& item = m_ui->pages[i];
        const bool is_sel = (static_cast<int>(i) == index);
        if (item.button) {
            item.button.IsChecked(is_sel);
            item.button.Background(is_sel
                ? SolidColorBrush(dark ? Color{0x33, 0xFF, 0xFF, 0xFF} : Color{0x14, 0x00, 0x00, 0x00})
                : SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
        }
        if (item.indicator) {
            item.indicator.Background(is_sel ? Theme::orca_accent_brush() : SolidColorBrush(Color{0x00, 0x00, 0x00, 0x00}));
        }
    }
    m_ui->updating_checks = false;
}

void TabBar::set_page_text(size_t index, const wxString& text) {
    if (!m_ui || index >= m_ui->pages.size())
        return;
    m_ui->pages[index].text = text;
    rebuild_items();
}

void TabBar::show_new_tag(size_t index, bool show) {
    if (!m_ui || index >= m_ui->pages.size())
        return;
    if (m_ui->pages[index].show_new == show)
        return;
    m_ui->pages[index].show_new = show;
    rebuild_items();
}

void TabBar::set_footer_text(const wxString& text) {
    if (!m_ui || !m_ui->footer_text)
        return;
    m_ui->footer_text.Text(to_hstring(text));
    m_ui->footer_text.Visibility(text.IsEmpty() ? Visibility::Collapsed : Visibility::Visible);
}

void TabBar::apply_theme(bool dark_mode) {
    if (!m_ui || !m_ui->root)
        return;
    set_theme(dark_mode);
    m_ui->root.Background(Theme::surface_alt_bg_brush(dark_mode));
    m_ui->root.BorderBrush(Theme::border_brush(dark_mode));
    if (m_ui->footer_text)
        m_ui->footer_text.Foreground(Theme::text_secondary_brush(dark_mode));
    rebuild_items();
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
