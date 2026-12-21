#include "RenderCapabilities.hpp"

#if defined(__ANDROID__)
#include <GLES2/gl2.h>

namespace rendercore {
namespace {

std::string readGlString(GLenum name) {
    auto const* value = glGetString(name);
    return value ? reinterpret_cast<char const*>(value) : std::string{};
}

std::int32_t readGlLimit(GLenum name) {
    GLint value = 0;
    glGetIntegerv(name, &value);
    return value > 0 ? static_cast<std::int32_t>(value) : 0;
}

} // namespace

GlesCapabilities queryCurrentGlesCapabilities() {
    GlesCapabilities result;
    result.vendor = readGlString(GL_VENDOR);
    result.renderer = readGlString(GL_RENDERER);
    result.version = readGlString(GL_VERSION);
    result.shadingLanguageVersion = readGlString(GL_SHADING_LANGUAGE_VERSION);

    result.maxTextureSize = readGlLimit(GL_MAX_TEXTURE_SIZE);
    result.maxFragmentTextureUnits = readGlLimit(GL_MAX_TEXTURE_IMAGE_UNITS);
    result.maxCombinedTextureUnits = readGlLimit(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
    result.maxVertexAttributes = readGlLimit(GL_MAX_VERTEX_ATTRIBS);
    result.maxVaryingVectors = readGlLimit(GL_MAX_VARYING_VECTORS);

    GLint range[2] = {0, 0};
    GLint precision = 0;
    glGetShaderPrecisionFormat(
        GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, range, &precision
    );
    result.fragmentHighFloatPrecision =
        precision > 0 ? static_cast<std::int32_t>(precision) : 0;
    result.fragmentHighFloatRangeMin = static_cast<std::int32_t>(range[0]);
    result.fragmentHighFloatRangeMax = static_cast<std::int32_t>(range[1]);

    auto const extensions = readGlString(GL_EXTENSIONS);
    result.hasUintElementIndices =
        hasExtensionToken(extensions, "GL_OES_element_index_uint");
    result.hasVertexArrayObject =
        hasExtensionToken(extensions, "GL_OES_vertex_array_object");
    result.hasStandardDerivatives =
        hasExtensionToken(extensions, "GL_OES_standard_derivatives");
    result.hasDisjointTimerQuery =
        hasExtensionToken(extensions, "GL_EXT_disjoint_timer_query");

    result.ready = !result.version.empty()
        && !result.renderer.empty()
        && result.maxTextureSize > 0
        && result.maxFragmentTextureUnits > 0
        && result.maxVertexAttributes > 0;
    return result;
}

} // namespace rendercore

#else

namespace rendercore {

// Desktop targets do not include GLES2 headers or invoke GLES entry points.
GlesCapabilities queryCurrentGlesCapabilities() {
    return {};
}

} // namespace rendercore

#endif
