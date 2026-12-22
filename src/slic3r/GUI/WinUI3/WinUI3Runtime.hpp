#pragma once

#ifdef ORCA_HAS_WINUI3

#include <cstdint>
#include <functional>

namespace winrt::Microsoft::UI::Xaml {
    struct UIElement;
    struct ResourceDictionary;
    enum class ElementTheme : int32_t;
}

namespace Slic3r::GUI::WinUI3 {

/// Manages process-wide Windows App SDK bootstrap, single-threaded DispatcherQueue,
/// and WindowsXamlManager lifetime for WinUI 3 XAML Islands inside OrcaSlicer.
class Runtime {
public:
    /// Initializes Windows App SDK dynamic dependency, single-threaded COM/WinRT apartment,
    /// DispatcherQueueController, and WindowsXamlManager on the UI thread.
    /// Returns true if WinUI 3 XAML Islands are ready for use. Safe to call multiple times.
    static bool initialize();

    /// Shuts down WindowsXamlManager, DispatcherQueueController, and the bootstrapper.
    /// Must be called on the UI thread after all WinUI3Host windows are destroyed.
    static void shutdown();

    /// Returns true when WinUI 3 runtime is successfully initialized and active.
    static bool is_available();

    /// Applies the OrcaSlicer Fluent Design theme resources (Light/Dark + Orca teal accent)
    /// to the active Application resources if available.
    static void apply_theme(bool dark_mode);

    /// Returns current dark mode state tracked by the WinUI 3 layer.
    static bool is_dark_mode();

    /// Maps a boolean dark mode flag to WinUI 3 ElementTheme.
    static winrt::Microsoft::UI::Xaml::ElementTheme current_element_theme();

    /// Registers a listener invoked whenever apply_theme() changes the theme.
    /// Returns a subscription token for unregister_theme_listener().
    static uint64_t register_theme_listener(std::function<void(bool dark_mode)> callback);

    /// Removes a previously registered theme change listener.
    static void unregister_theme_listener(uint64_t token);

    /// Posts a callback to run on the WinUI 3 DispatcherQueue (UI thread).
    static bool enqueue(std::function<void()> task);
};

} // namespace Slic3r::GUI::WinUI3

#endif // ORCA_HAS_WINUI3
