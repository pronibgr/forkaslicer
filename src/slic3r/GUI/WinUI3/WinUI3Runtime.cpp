#ifdef ORCA_HAS_WINUI3

#include "WinUI3Runtime.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#include <MddBootstrap.h>

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.XamlTypeInfo.h>

#include <iostream>
#include <map>
#include <mutex>

namespace Slic3r::GUI::WinUI3 {

namespace {

/// Minimal WinUI 3 Application host required for unpackaged XAML Islands so that
/// XamlControlsResources (Fluent Design control templates, Acrylic/Mica brushes, etc.)
/// resolve globally across all DesktopWindowXamlSource islands.
struct OrcaXamlApp : winrt::Microsoft::UI::Xaml::ApplicationT<OrcaXamlApp, winrt::Microsoft::UI::Xaml::Markup::IXamlMetadataProvider> {
    winrt::Microsoft::UI::Xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider m_provider;

    OrcaXamlApp() {
        UnhandledException([](auto const&, winrt::Microsoft::UI::Xaml::UnhandledExceptionEventArgs const& args) {
            std::wcerr << L"[WinUI3 UnhandledException] hr=0x" << std::hex
                       << static_cast<uint32_t>(args.Exception())
                       << L" msg=" << args.Message().c_str() << L"\n";
            args.Handled(true);
        });
        Resources().MergedDictionaries().Append(winrt::Microsoft::UI::Xaml::Controls::XamlControlsResources());
    }

    winrt::Microsoft::UI::Xaml::Markup::IXamlType GetXamlType(winrt::Windows::UI::Xaml::Interop::TypeName const& type) {
        return m_provider.GetXamlType(type);
    }

    winrt::Microsoft::UI::Xaml::Markup::IXamlType GetXamlType(winrt::hstring const& fullName) {
        return m_provider.GetXamlType(fullName);
    }

    winrt::com_array<winrt::Microsoft::UI::Xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions() {
        return m_provider.GetXmlnsDefinitions();
    }
};

struct RuntimeState {
    bool initialized{false};
    bool bootstrap_ok{false};
    bool dark_mode{false};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueController dq_controller{nullptr};
    winrt::Microsoft::UI::Xaml::Application app{nullptr};
    winrt::Microsoft::UI::Xaml::Hosting::WindowsXamlManager xaml_manager{nullptr};
    uint64_t next_token{1};
    std::map<uint64_t, std::function<void(bool)>> theme_listeners;
};

RuntimeState& state() {
    static RuntimeState s;
    return s;
}

winrt::Windows::UI::Color make_color(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return winrt::Windows::UI::Color{a, r, g, b};
}

} // namespace

bool Runtime::initialize() {
    auto& s = state();
    if (s.initialized)
        return true;

    // 1. Initialize Windows App SDK 1.8 dynamic dependency for unpackaged desktop exe.
    //    Use OnNoMatch_None so OrcaSlicer gracefully falls back to wxWidgets if the
    //    runtime package is not installed on the target machine.
    const UINT32 major_minor = 0x00010008; // Windows App SDK 1.8
    PACKAGE_VERSION min_version{};
    HRESULT hr = ::MddBootstrapInitialize2(
        major_minor,
        L"",
        min_version,
        MddBootstrapInitializeOptions_OnPackageIdentity_NOOP);
    if (FAILED(hr)) {
        return false;
    }
    s.bootstrap_ok = true;

    // 2. Ensure single-threaded apartment for WinUI 3 XAML Islands (compatible with wxWidgets UI thread).
    try {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
    } catch (const winrt::hresult_error& e) {
        // RPC_E_CHANGED_MODE is acceptable if COM was already initialized as STA/MTA by wxWidgets.
        if (e.code() != RPC_E_CHANGED_MODE) {
            ::MddBootstrapShutdown();
            s.bootstrap_ok = false;
            return false;
        }
    }

    try {
        // 3. Create DispatcherQueue on the UI thread (required for DesktopWindowXamlSource).
        if (!winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread()) {
            s.dq_controller = winrt::Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        }

        // 4. Initialize XAML framework on the current thread first so Application has thread affinity.
        s.xaml_manager = winrt::Microsoft::UI::Xaml::Hosting::WindowsXamlManager::InitializeForCurrentThread();
        if (!s.xaml_manager) {
            shutdown();
            return false;
        }

        // 5. Merge XamlControlsResources so every Fluent control template (Expander, NumberBox,
        //    InfoBar, etc.) and Acrylic/Mica brush resolves across all XAML Islands.
        if (!s.app) {
            try {
                if (auto current = winrt::Microsoft::UI::Xaml::Application::Current()) {
                    current.Resources().MergedDictionaries().Append(
                        winrt::Microsoft::UI::Xaml::Controls::XamlControlsResources());
                    s.app = current;
                } else {
                    s.app = winrt::make<OrcaXamlApp>();
                }
            } catch (const winrt::hresult_error& e) {
                std::wcerr << L"[WinUI3] XamlControlsResources init note: hr=0x" << std::hex
                           << static_cast<uint32_t>(e.code()) << L" " << e.message().c_str() << L"\n";
            }
        }

        s.initialized = true;
        apply_theme(s.dark_mode);
        return true;
    } catch (...) {
        shutdown();
        return false;
    }
}

void Runtime::shutdown() {
    auto& s = state();
    s.theme_listeners.clear();

    // Note: do not call s.app.Exit() inside an unpackaged host shutdown; simply release the reference.
    s.app = nullptr;

    try {
        if (s.xaml_manager) {
            s.xaml_manager.Close();
            s.xaml_manager = nullptr;
        }
    } catch (...) {
    }

    try {
        if (s.dq_controller) {
            // ShutdownQueue must run before process exit so DispatcherQueue drains cleanly.
            s.dq_controller.ShutdownQueue();
            s.dq_controller = nullptr;
        }
    } catch (...) {
    }

    if (s.bootstrap_ok) {
        ::MddBootstrapShutdown();
        s.bootstrap_ok = false;
    }

    s.initialized = false;
}

bool Runtime::is_available() {
    return state().initialized && state().xaml_manager != nullptr;
}

void Runtime::apply_theme(bool dark_mode) {
    auto& s = state();
    s.dark_mode = dark_mode;

    if (!s.initialized)
        return;

    // Seed OrcaSlicer brand accent color (#009688 teal) into XAML Application resources if present.
    try {
        if (auto app = winrt::Microsoft::UI::Xaml::Application::Current()) {
            auto res = app.Resources();
            if (res) {
                const auto accent       = make_color(0xFF, 0x00, 0x96, 0x88);
                const auto accent_light = make_color(0xFF, 0x26, 0xA6, 0x9A);
                const auto accent_dark  = make_color(0xFF, 0x00, 0x79, 0x6B);
                res.Insert(winrt::box_value(L"OrcaAccentColor"), winrt::box_value(accent));
                res.Insert(winrt::box_value(L"OrcaAccentBrush"),
                           winrt::Microsoft::UI::Xaml::Media::SolidColorBrush(accent));
                res.Insert(winrt::box_value(L"OrcaAccentLightBrush"),
                           winrt::Microsoft::UI::Xaml::Media::SolidColorBrush(accent_light));
                res.Insert(winrt::box_value(L"OrcaAccentDarkBrush"),
                           winrt::Microsoft::UI::Xaml::Media::SolidColorBrush(accent_dark));
            }
        }
    } catch (...) {
        // Standalone XAML Islands may not have an Application::Current() instance;
        // per-host RequestedTheme and control-level brushes handle styling in that case.
    }

    // Notify all mounted WinUI3Host instances so they flip RequestedTheme synchronously.
    auto listeners = s.theme_listeners;
    for (const auto& [_, cb] : listeners) {
        if (cb)
            cb(dark_mode);
    }
}

bool Runtime::is_dark_mode() {
    return state().dark_mode;
}

winrt::Microsoft::UI::Xaml::ElementTheme Runtime::current_element_theme() {
    return state().dark_mode
        ? winrt::Microsoft::UI::Xaml::ElementTheme::Dark
        : winrt::Microsoft::UI::Xaml::ElementTheme::Light;
}

uint64_t Runtime::register_theme_listener(std::function<void(bool dark_mode)> callback) {
    auto& s = state();
    const uint64_t token = s.next_token++;
    s.theme_listeners.emplace(token, std::move(callback));
    return token;
}

void Runtime::unregister_theme_listener(uint64_t token) {
    state().theme_listeners.erase(token);
}

bool Runtime::enqueue(std::function<void()> task) {
    if (!state().initialized || !task)
        return false;
    try {
        auto dq = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        if (!dq)
            return false;
        return dq.TryEnqueue(winrt::Microsoft::UI::Dispatching::DispatcherQueueHandler([fn = std::move(task)]() {
            fn();
        }));
    } catch (...) {
        return false;
    }
}

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
