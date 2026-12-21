#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace rendercore {

#if defined(__ANDROID__)
inline constexpr bool kGlesCapabilityProbeSupported = true;
inline constexpr char kGlesCapabilityStatusText[] =
    "GL: esperando contexto GLES activo";
#else
inline constexpr bool kGlesCapabilityProbeSupported = false;
inline constexpr char kGlesCapabilityStatusText[] =
    "GL: diagnóstico GLES solo en Android";
#endif

struct GlesCapabilities {
    bool ready = false;
    std::string vendor;
    std::string renderer;
    std::string version;
    std::string shadingLanguageVersion;
    std::int32_t maxTextureSize = 0;
    std::int32_t maxFragmentTextureUnits = 0;
    std::int32_t maxCombinedTextureUnits = 0;
    std::int32_t maxVertexAttributes = 0;
    std::int32_t maxVaryingVectors = 0;
    std::int32_t fragmentHighFloatPrecision = 0;
    std::int32_t fragmentHighFloatRangeMin = 0;
    std::int32_t fragmentHighFloatRangeMax = 0;
    bool hasUintElementIndices = false;
    bool hasVertexArrayObject = false;
    bool hasStandardDerivatives = false;
    bool hasDisjointTimerQuery = false;
};

// Exact space-delimited extension matching; substrings are not valid matches.
inline bool hasExtensionToken(
    std::string_view extensionList,
    std::string_view extension
) noexcept {
    if (extension.empty() || extension.find(' ') != std::string_view::npos) {
        return false;
    }

    std::size_t position = 0;
    while (position < extensionList.size()) {
        while (position < extensionList.size() && extensionList[position] == ' ') {
            ++position;
        }
        auto end = extensionList.find(' ', position);
        if (end == std::string_view::npos) {
            end = extensionList.size();
        }
        if (end > position && extensionList.substr(position, end - position) == extension) {
            return true;
        }
        position = end < extensionList.size() ? end + 1 : extensionList.size();
    }
    return false;
}

// Call only on the active GL render thread while a GLES context is current.
// This performs read-only capability queries and does not change GL state.
GlesCapabilities queryCurrentGlesCapabilities();

} // namespace rendercore
