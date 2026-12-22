#pragma once

#ifdef ORCA_HAS_WINUI3

#include <cmath>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace Slic3r::GUI::WinUI3::ValueAdapter {

/// Strips wxWidgets mnemonic '&' markers while preserving literal '&&'.
inline std::wstring strip_mnemonic_w(const std::wstring& text) {
    std::wstring out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'&') {
            if (i + 1 < text.size() && text[i + 1] == L'&') {
                out.push_back(L'&');
                ++i;
            }
            continue;
        }
        out.push_back(text[i]);
    }
    return out;
}

/// Clamps a double value to [min_val, max_val] and rejects NaN/Inf.
inline double clamp_number(double value, double min_val, double max_val, double fallback = 0.0) {
    if (!std::isfinite(value))
        return fallback;
    if (min_val <= max_val) {
        if (value < min_val) return min_val;
        if (value > max_val) return max_val;
    }
    return value;
}

/// Parses a user-entered numeric string accepting both '.' and ',' decimal separators.
inline std::optional<double> parse_number(const std::wstring& input) {
    std::string ascii;
    ascii.reserve(input.size());
    for (wchar_t ch : input) {
        if (ch == L' ' || ch == L'\t')
            continue;
        if (ch == L',') {
            ascii.push_back('.');
            continue;
        }
        if (ch > 127)
            return std::nullopt;
        ascii.push_back(static_cast<char>(ch));
    }
    if (ascii.empty())
        return std::nullopt;

    char* end = nullptr;
    const double val = std::strtod(ascii.c_str(), &end);
    if (end != ascii.c_str() + ascii.size() || !std::isfinite(val))
        return std::nullopt;
    return val;
}

/// Formats a numeric value cleanly without trailing zeros (e.g., 0.2000 -> "0.2").
inline std::wstring format_number(double value, int max_decimals = 3) {
    if (!std::isfinite(value))
        return L"0";
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(max_decimals) << value;
    std::wstring s = oss.str();
    if (s.find(L'.') != std::wstring::npos) {
        while (!s.empty() && s.back() == L'0')
            s.pop_back();
        if (!s.empty() && s.back() == L'.')
            s.pop_back();
    }
    if (s == L"-0")
        return L"0";
    return s;
}

/// Validates a numeric range descriptor.
inline bool is_in_range(double value, double min_val, double max_val) {
    return std::isfinite(value) && value >= min_val && value <= max_val;
}

/// Converts UTF-8 std::string to UTF-16 std::wstring without external deps.
inline std::wstring utf8_to_wide(const std::string& utf8) {
    std::wstring out;
    out.reserve(utf8.size());
    size_t i = 0;
    while (i < utf8.size()) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        if (c < 0x80) {
            out.push_back(static_cast<wchar_t>(c));
            ++i;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) {
            uint32_t cp = ((c & 0x1F) << 6) | (static_cast<unsigned char>(utf8[i + 1]) & 0x3F);
            out.push_back(static_cast<wchar_t>(cp));
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < utf8.size()) {
            uint32_t cp = ((c & 0x0F) << 12) |
                          ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 6) |
                          (static_cast<unsigned char>(utf8[i + 2]) & 0x3F);
            out.push_back(static_cast<wchar_t>(cp));
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < utf8.size()) {
            uint32_t cp = ((c & 0x07) << 18) |
                          ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 12) |
                          ((static_cast<unsigned char>(utf8[i + 2]) & 0x3F) << 6) |
                          (static_cast<unsigned char>(utf8[i + 3]) & 0x3F);
            cp -= 0x10000;
            out.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
            out.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
            i += 4;
        } else {
            out.push_back(L'?');
            ++i;
        }
    }
    return out;
}

} // namespace Slic3r::GUI::WinUI3::ValueAdapter

#endif // ORCA_HAS_WINUI3
