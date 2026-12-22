#pragma once

#include <cstdint>
#include <string_view>

namespace rendercore {

struct GpuComputeGate {
    bool supported = false;
    unsigned int major = 0;
    unsigned int minor = 0;
};

inline GpuComputeGate evaluateGpuComputeSupport(
    std::string_view version,
    bool isAndroid,
    bool isWindows,
    bool hasAllRequiredEntryPoints,
    bool useVao,
    bool triangleStrip
) noexcept {
    GpuComputeGate result{};
    if ((!isAndroid && !isWindows) || !hasAllRequiredEntryPoints
        || useVao || triangleStrip) {
        return result;
    }

    auto const marker = version.find("OpenGL ES ");
    std::size_t position = marker == std::string_view::npos ? 0 : marker + 10;
    if (position >= version.size() || version[position] < '0' || version[position] > '9') {
        return result;
    }
    result.major = static_cast<unsigned int>(version[position++] - '0');
    if (position >= version.size() || version[position++] != '.') return {};
    if (position >= version.size() || version[position] < '0' || version[position] > '9') return {};
    result.minor = static_cast<unsigned int>(version[position] - '0');

    auto const enough = isAndroid
        ? (result.major > 3 || (result.major == 3 && result.minor >= 1))
        : (result.major > 4 || (result.major == 4 && result.minor >= 3));
    result.supported = enough;
    return result;
}

} // namespace rendercore
