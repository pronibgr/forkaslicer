# FindWindowsAppSDK.cmake
# Discovers Microsoft Windows App SDK (WinUI 3) NuGet packages for C++WinRT XAML Islands
# and configures cppwinrt.exe projection generation on Windows.
#
# Optional user hints:
#   -DWINAPPSDK_NUGET_ROOT=<path to directory containing microsoft.windowsappsdk.* packages>
#   -DWINAPPSDK_VERSION=1.8.250907003
#
# Exports:
#   WINAPPSDK_FOUND
#   WINAPPSDK_INCLUDE_DIRS
#   WINAPPSDK_WINMD_FILES
#   WINAPPSDK_BOOTSTRAP_LIB
#   WINAPPSDK_BOOTSTRAP_DLL
#   CPPWINRT_EXE

if(NOT WIN32)
    set(WINAPPSDK_FOUND FALSE)
    return()
endif()

if(NOT DEFINED WINAPPSDK_NUGET_ROOT)
    if(DEFINED ENV{NUGET_PACKAGES})
        set(WINAPPSDK_NUGET_ROOT "$ENV{NUGET_PACKAGES}")
    elseif(DEFINED ENV{USERPROFILE})
        file(TO_CMAKE_PATH "$ENV{USERPROFILE}/.nuget/packages" WINAPPSDK_NUGET_ROOT)
    endif()
endif()

# Locate latest matching package version in the NuGet cache
function(_find_latest_nuget_pkg out_var pkg_name)
    set(${out_var} "" PARENT_SCOPE)
    if(NOT EXISTS "${WINAPPSDK_NUGET_ROOT}/${pkg_name}")
        return()
    endif()
    file(GLOB _versions LIST_DIRECTORIES true "${WINAPPSDK_NUGET_ROOT}/${pkg_name}/*")
    if(NOT _versions)
        return()
    endif()
    list(SORT _versions ORDER DESCENDING)
    list(GET _versions 0 _latest)
    set(${out_var} "${_latest}" PARENT_SCOPE)
endfunction()

_find_latest_nuget_pkg(_was_foundation_dir "microsoft.windowsappsdk.foundation")
_find_latest_nuget_pkg(_was_interactive_dir "microsoft.windowsappsdk.interactiveexperiences")
_find_latest_nuget_pkg(_was_winui_dir "microsoft.windowsappsdk.winui")
_find_latest_nuget_pkg(_was_webview2_dir "microsoft.web.webview2")

# Architecture subdir
if(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
    set(_was_arch "arm64")
    set(_was_rid "win-arm64")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_was_arch "x64")
    set(_was_rid "win-x64")
else()
    set(_was_arch "x86")
    set(_was_rid "win-x86")
endif()

# Locate cppwinrt.exe from the Windows SDK
find_program(CPPWINRT_EXE
    NAMES cppwinrt.exe cppwinrt
    HINTS
        "C:/Program Files (x86)/Windows Kits/10/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/${_was_arch}"
        "C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/${_was_arch}"
        "C:/Program Files (x86)/Windows Kits/10/bin/10.0.22621.0/${_was_arch}"
)

set(WINAPPSDK_FOUND FALSE)
if(_was_foundation_dir AND _was_interactive_dir AND _was_winui_dir AND CPPWINRT_EXE)
    set(WINAPPSDK_INCLUDE_DIRS
        "${_was_foundation_dir}/include"
        "${_was_interactive_dir}/include"
        "${_was_winui_dir}/include"
    )
    set(WINAPPSDK_WINMD_FILES
        "${_was_foundation_dir}/metadata/Microsoft.Windows.ApplicationModel.Resources.winmd"
        "${_was_interactive_dir}/metadata/10.0.18362.0/Microsoft.Foundation.winmd"
        "${_was_interactive_dir}/metadata/10.0.18362.0/Microsoft.Graphics.winmd"
        "${_was_interactive_dir}/metadata/10.0.18362.0/Microsoft.UI.winmd"
        "${_was_winui_dir}/metadata/Microsoft.UI.Text.winmd"
        "${_was_winui_dir}/metadata/Microsoft.UI.Xaml.winmd"
    )
    if(_was_webview2_dir AND EXISTS "${_was_webview2_dir}/lib/Microsoft.Web.WebView2.Core.winmd")
        list(APPEND WINAPPSDK_WINMD_FILES "${_was_webview2_dir}/lib/Microsoft.Web.WebView2.Core.winmd")
    endif()
    set(WINAPPSDK_BOOTSTRAP_LIB "${_was_foundation_dir}/lib/native/${_was_arch}/Microsoft.WindowsAppRuntime.Bootstrap.lib")
    set(WINAPPSDK_BOOTSTRAP_DLL "${_was_foundation_dir}/runtimes/${_was_rid}/native/Microsoft.WindowsAppRuntime.Bootstrap.dll")
    set(WINAPPSDK_APPRUNTIME_LIB "${_was_foundation_dir}/lib/native/${_was_arch}/Microsoft.WindowsAppRuntime.lib")

    # Verify all required files exist
    set(_all_exist TRUE)
    foreach(_f ${WINAPPSDK_WINMD_FILES} "${WINAPPSDK_BOOTSTRAP_LIB}" "${WINAPPSDK_BOOTSTRAP_DLL}")
        if(NOT EXISTS "${_f}")
            message(WARNING "FindWindowsAppSDK: missing required file: ${_f}")
            set(_all_exist FALSE)
        endif()
    endforeach()

    if(_all_exist)
        set(WINAPPSDK_FOUND TRUE)
        message(STATUS "Found Windows App SDK (WinUI 3): ${_was_winui_dir}")
        message(STATUS "  cppwinrt: ${CPPWINRT_EXE}")
    endif()
else()
    message(STATUS "Windows App SDK (WinUI 3) not found in '${WINAPPSDK_NUGET_ROOT}'.")
endif()
