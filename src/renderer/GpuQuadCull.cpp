#include "GpuQuadCull.hpp"
#include "BatchQuadRunFilter.hpp"
#include "GpuComputeGate.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/textures/CCTextureAtlas.h>
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/cocos/shaders/ccGLStateCache.h>
#include <Geode/cocos/include/ccMacros.h>

#if defined(__ANDROID__)
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#elif defined(_WIN32)
#include <windows.h>
#include <gl/GL.h>
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string_view>
#include <vector>

namespace rendercore {
namespace {

// Geode's cocos headers expose these Cocos2d symbols inside cocos2d.
using namespace cocos2d;

#if defined(__ANDROID__) || defined(_WIN32)

constexpr GLenum kGlComputeShader = 0x91B9;
constexpr GLenum kGlShaderStorageBuffer = 0x90D2;
constexpr GLenum kGlShaderStorageBufferBinding = 0x90D3;
constexpr GLenum kGlShaderStorageBarrierBit = 0x00002000;
constexpr GLenum kGlElementArrayBarrierBit = 0x00000002;
constexpr GLenum kGlMajorVersion = 0x821B;
constexpr GLenum kGlMinorVersion = 0x821C;
constexpr GLenum kGlCurrentProgram = 0x8B8D;
constexpr GLenum kGlArrayBufferBinding = 0x8894;
constexpr GLenum kGlElementArrayBufferBinding = 0x8895;
constexpr GLuint kLocalSizeX = 64;
constexpr std::uint32_t kMaxComputeQuads = kCompactAtlasMaxQuads;
constexpr std::size_t kGpuCacheCapacity = 8;
constexpr GLenum kStaticDraw = 0x88E4;
constexpr GLenum kDynamicDraw = 0x88E8;
constexpr GLenum kTriangles = 0x0004;
constexpr GLenum kUnsignedShort = 0x1403;
constexpr GLenum kArrayBuffer = 0x8892;
constexpr GLenum kElementArrayBuffer = 0x8893;

#if defined(_WIN32)
#define RENDER_GL_CALL APIENTRY
#else
#define RENDER_GL_CALL
#endif

using CreateShaderFn = GLuint (RENDER_GL_CALL *)(GLenum);
using ShaderSourceFn = void (RENDER_GL_CALL *)(GLuint, GLsizei, char const* const*, GLint const*);
using CompileShaderFn = void (RENDER_GL_CALL *)(GLuint);
using GetShaderivFn = void (RENDER_GL_CALL *)(GLuint, GLenum, GLint*);
using GetShaderInfoLogFn = void (RENDER_GL_CALL *)(GLuint, GLsizei, GLsizei*, char*);
using DeleteShaderFn = void (RENDER_GL_CALL *)(GLuint);
using CreateProgramFn = GLuint (RENDER_GL_CALL *)();
using AttachShaderFn = void (RENDER_GL_CALL *)(GLuint, GLuint);
using LinkProgramFn = void (RENDER_GL_CALL *)(GLuint);
using GetProgramivFn = void (RENDER_GL_CALL *)(GLuint, GLenum, GLint*);
using GetProgramInfoLogFn = void (RENDER_GL_CALL *)(GLuint, GLsizei, GLsizei*, char*);
using DeleteProgramFn = void (RENDER_GL_CALL *)(GLuint);
using GetUniformLocationFn = GLint (RENDER_GL_CALL *)(GLuint, char const*);
using UseProgramFn = void (RENDER_GL_CALL *)(GLuint);
using UniformMatrix4fvFn = void (RENDER_GL_CALL *)(GLint, GLsizei, GLboolean, GLfloat const*);
using Uniform1uiFn = void (RENDER_GL_CALL *)(GLint, GLuint);
using GenBuffersFn = void (RENDER_GL_CALL *)(GLsizei, GLuint*);
using DeleteBuffersFn = void (RENDER_GL_CALL *)(GLsizei, GLuint const*);
using BindBufferFn = void (RENDER_GL_CALL *)(GLenum, GLuint);
using BufferDataFn = void (RENDER_GL_CALL *)(GLenum, std::ptrdiff_t, void const*, GLenum);
using BindBufferBaseFn = void (RENDER_GL_CALL *)(GLenum, GLuint, GLuint);
using GetIntegeri_vFn = void (RENDER_GL_CALL *)(GLenum, GLuint, GLint*);
using DispatchComputeFn = void (RENDER_GL_CALL *)(GLuint, GLuint, GLuint);
using MemoryBarrierFn = void (RENDER_GL_CALL *)(GLbitfield);

struct GlFunctions {
    CreateShaderFn createShader = nullptr;
    ShaderSourceFn shaderSource = nullptr;
    CompileShaderFn compileShader = nullptr;
    GetShaderivFn getShaderiv = nullptr;
    GetShaderInfoLogFn getShaderInfoLog = nullptr;
    DeleteShaderFn deleteShader = nullptr;
    CreateProgramFn createProgram = nullptr;
    AttachShaderFn attachShader = nullptr;
    LinkProgramFn linkProgram = nullptr;
    GetProgramivFn getProgramiv = nullptr;
    GetProgramInfoLogFn getProgramInfoLog = nullptr;
    DeleteProgramFn deleteProgram = nullptr;
    GetUniformLocationFn getUniformLocation = nullptr;
    UseProgramFn useProgram = nullptr;
    UniformMatrix4fvFn uniformMatrix4fv = nullptr;
    Uniform1uiFn uniform1ui = nullptr;
    GenBuffersFn genBuffers = nullptr;
    DeleteBuffersFn deleteBuffers = nullptr;
    BindBufferFn bindBuffer = nullptr;
    BufferDataFn bufferData = nullptr;
    BindBufferBaseFn bindBufferBase = nullptr;
    GetIntegeri_vFn getIntegeri_v = nullptr;
    DispatchComputeFn dispatchCompute = nullptr;
    MemoryBarrierFn memoryBarrier = nullptr;

    bool complete() const noexcept {
        return createShader && shaderSource && compileShader && getShaderiv
            && deleteShader && createProgram && attachShader && linkProgram
            && getProgramiv && deleteProgram && getUniformLocation && useProgram
            && uniformMatrix4fv && uniform1ui && genBuffers && deleteBuffers
            && bindBuffer && bufferData && bindBufferBase && getIntegeri_v
            && dispatchCompute && memoryBarrier;
    }
};

#if defined(__ANDROID__)
void* resolveGl(char const* name) noexcept {
    return reinterpret_cast<void*>(eglGetProcAddress(name));
}
std::uintptr_t currentContext() noexcept {
    return reinterpret_cast<std::uintptr_t>(eglGetCurrentContext());
}
#else
void* resolveGl(char const* name) noexcept {
    auto address = reinterpret_cast<void*>(wglGetProcAddress(name));
    auto const invalid = address == nullptr
        || address == reinterpret_cast<void*>(1)
        || address == reinterpret_cast<void*>(2)
        || address == reinterpret_cast<void*>(3)
        || address == reinterpret_cast<void*>(-1);
    if (!invalid) return address;
    auto module = GetModuleHandleA("opengl32.dll");
    return module ? reinterpret_cast<void*>(GetProcAddress(module, name)) : nullptr;
}
std::uintptr_t currentContext() noexcept {
    return reinterpret_cast<std::uintptr_t>(wglGetCurrentContext());
}
#endif

template <class T>
T loadFunction(char const* name) noexcept {
    return reinterpret_cast<T>(resolveGl(name));
}

GlFunctions g_gl{};
std::uintptr_t g_context = 0;
GLuint g_computeProgram = 0;
GLint g_mvpLocation = -1;
GLint g_totalLocation = -1;
bool g_functionsLoaded = false;
bool g_shaderFailed = false;
bool g_computeSupportChecked = false;
bool g_computeSupported = false;

struct AtlasGpuBuffers {
    CCTextureAtlas* atlas = nullptr;
    std::uintptr_t quadData = 0;
    std::uintptr_t indexData = 0;
    std::uint32_t totalQuads = 0;
    std::uint32_t capacity = 0;
    GLuint vertexVbo = 0;
    GLuint inputIndices = 0;
    GLuint outputIndices = 0;
};
std::array<AtlasGpuBuffers, kGpuCacheCapacity> g_atlasBuffers{};

void resetForDeadContext() noexcept {
    // The previous GL context is gone. Do not attempt to delete names in the new context.
    g_computeProgram = 0;
    g_mvpLocation = -1;
    g_totalLocation = -1;
    g_shaderFailed = false;
    g_computeSupportChecked = false;
    g_computeSupported = false;
    g_atlasBuffers.fill({});
    g_functionsLoaded = false;
    g_gl = {};
    g_context = 0;
}

bool loadFunctions() noexcept {
    if (g_functionsLoaded) return g_gl.complete();
#define RENDER_LOAD(member, type, symbol) g_gl.member = loadFunction<type>(symbol)
    RENDER_LOAD(createShader, CreateShaderFn, "glCreateShader");
    RENDER_LOAD(shaderSource, ShaderSourceFn, "glShaderSource");
    RENDER_LOAD(compileShader, CompileShaderFn, "glCompileShader");
    RENDER_LOAD(getShaderiv, GetShaderivFn, "glGetShaderiv");
    RENDER_LOAD(getShaderInfoLog, GetShaderInfoLogFn, "glGetShaderInfoLog");
    RENDER_LOAD(deleteShader, DeleteShaderFn, "glDeleteShader");
    RENDER_LOAD(createProgram, CreateProgramFn, "glCreateProgram");
    RENDER_LOAD(attachShader, AttachShaderFn, "glAttachShader");
    RENDER_LOAD(linkProgram, LinkProgramFn, "glLinkProgram");
    RENDER_LOAD(getProgramiv, GetProgramivFn, "glGetProgramiv");
    RENDER_LOAD(getProgramInfoLog, GetProgramInfoLogFn, "glGetProgramInfoLog");
    RENDER_LOAD(deleteProgram, DeleteProgramFn, "glDeleteProgram");
    RENDER_LOAD(getUniformLocation, GetUniformLocationFn, "glGetUniformLocation");
    RENDER_LOAD(useProgram, UseProgramFn, "glUseProgram");
    RENDER_LOAD(uniformMatrix4fv, UniformMatrix4fvFn, "glUniformMatrix4fv");
    RENDER_LOAD(uniform1ui, Uniform1uiFn, "glUniform1ui");
    RENDER_LOAD(genBuffers, GenBuffersFn, "glGenBuffers");
    RENDER_LOAD(deleteBuffers, DeleteBuffersFn, "glDeleteBuffers");
    RENDER_LOAD(bindBuffer, BindBufferFn, "glBindBuffer");
    RENDER_LOAD(bufferData, BufferDataFn, "glBufferData");
    RENDER_LOAD(bindBufferBase, BindBufferBaseFn, "glBindBufferBase");
    RENDER_LOAD(getIntegeri_v, GetIntegeri_vFn, "glGetIntegeri_v");
    RENDER_LOAD(dispatchCompute, DispatchComputeFn, "glDispatchCompute");
    RENDER_LOAD(memoryBarrier, MemoryBarrierFn, "glMemoryBarrier");
#undef RENDER_LOAD
    g_functionsLoaded = true;
    return g_gl.complete();
}

bool runtimeVersionSupportsCompute() noexcept {
    if (g_computeSupportChecked) return g_computeSupported;
    g_computeSupportChecked = true;
    auto const* versionBytes = glGetString(GL_VERSION);
    if (!versionBytes) return false;
    std::string_view version(reinterpret_cast<char const*>(versionBytes));
#if defined(__ANDROID__)
    auto const marker = version.find("OpenGL ES ");
    if (marker == std::string_view::npos) return false;
    auto const gate = evaluateGpuComputeSupport(version, true, false, true,
        CC_TEXTURE_ATLAS_USE_VAO != 0, CC_TEXTURE_ATLAS_USE_TRIANGLE_STRIP != 0);
#else
    auto const gate = evaluateGpuComputeSupport(version, false, true, true,
        CC_TEXTURE_ATLAS_USE_VAO != 0, CC_TEXTURE_ATLAS_USE_TRIANGLE_STRIP != 0);
#endif
    g_computeSupported = gate.supported;
    return g_computeSupported;
}

char const* computeShaderSource() noexcept {
#if defined(__ANDROID__)
    return R"(
#version 310 es
precision highp float;
precision highp int;
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer VertexData { uint vertexWords[]; };
layout(std430, binding = 1) readonly buffer IndexData { uint sourceIndices[]; };
layout(std430, binding = 2) writeonly buffer OutputData { uint outputIndices[]; };
uniform mat4 uMvp;
uniform uint uTotalQuads;
const float kMargin = 0.02;
bool usable(vec4 p) {
    return !(any(isnan(p)) || any(isinf(p)) || p.w <= 1.0e-6);
}
vec4 projectPoint(uint base) {
    vec3 p = vec3(uintBitsToFloat(vertexWords[base]),
                  uintBitsToFloat(vertexWords[base + 1u]),
                  uintBitsToFloat(vertexWords[base + 2u]));
    return uMvp * vec4(p, 1.0);
}
void main() {
    uint q = gl_GlobalInvocationID.x;
    if (q >= uTotalQuads) return;
    uint base = q * 24u;
    vec4 p0 = projectPoint(base);
    vec4 p1 = projectPoint(base + 6u);
    vec4 p2 = projectPoint(base + 12u);
    vec4 p3 = projectPoint(base + 18u);
    bool keep = !(usable(p0) && usable(p1) && usable(p2) && usable(p3));
    if (!keep) {
        vec2 a = p0.xy / p0.w;
        vec2 b = p1.xy / p1.w;
        vec2 c = p2.xy / p2.w;
        vec2 d = p3.xy / p3.w;
        if (any(isnan(a)) || any(isnan(b)) || any(isnan(c)) || any(isnan(d))
            || any(isinf(a)) || any(isinf(b)) || any(isinf(c)) || any(isinf(d))) {
            keep = true;
        } else {
            float minX = min(min(a.x, b.x), min(c.x, d.x));
            float maxX = max(max(a.x, b.x), max(c.x, d.x));
            float minY = min(min(a.y, b.y), min(c.y, d.y));
            float maxY = max(max(a.y, b.y), max(c.y, d.y));
            bool outside = maxX < -1.0 - kMargin || minX > 1.0 + kMargin
                || maxY < -1.0 - kMargin || minY > 1.0 + kMargin;
            vec2 areaA = b - a;
            vec2 areaB = c - a;
            vec2 areaC = c - d;
            vec2 areaD = b - d;
            float area1 = abs(areaA.x * areaB.y - areaA.y * areaB.x);
            float area2 = abs(areaC.x * areaD.y - areaC.y * areaD.x);
            keep = !(outside || (area1 < 1.0e-12 && area2 < 1.0e-12));
        }
    }

    uint slot = q * 3u;
    if (keep) {
        outputIndices[slot] = sourceIndices[slot];
        outputIndices[slot + 1u] = sourceIndices[slot + 1u];
        outputIndices[slot + 2u] = sourceIndices[slot + 2u];
    } else {
        uint firstIndex = sourceIndices[slot] & 0xffffu;
        uint collapsed = firstIndex | (firstIndex << 16u);
        outputIndices[slot] = collapsed;
        outputIndices[slot + 1u] = collapsed;
        outputIndices[slot + 2u] = collapsed;
    }
}
)";
#else
    return R"(
#version 430 core
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer VertexData { uint vertexWords[]; };
layout(std430, binding = 1) readonly buffer IndexData { uint sourceIndices[]; };
layout(std430, binding = 2) writeonly buffer OutputData { uint outputIndices[]; };
uniform mat4 uMvp;
uniform uint uTotalQuads;
const float kMargin = 0.02;
bool usable(vec4 p) {
    return !(any(isnan(p)) || any(isinf(p)) || p.w <= 1.0e-6);
}
vec4 projectPoint(uint base) {
    vec3 p = vec3(uintBitsToFloat(vertexWords[base]),
                  uintBitsToFloat(vertexWords[base + 1u]),
                  uintBitsToFloat(vertexWords[base + 2u]));
    return uMvp * vec4(p, 1.0);
}
void main() {
    uint q = gl_GlobalInvocationID.x;
    if (q >= uTotalQuads) return;
    uint base = q * 24u;
    vec4 p0 = projectPoint(base);
    vec4 p1 = projectPoint(base + 6u);
    vec4 p2 = projectPoint(base + 12u);
    vec4 p3 = projectPoint(base + 18u);
    bool keep = !(usable(p0) && usable(p1) && usable(p2) && usable(p3));
    if (!keep) {
        vec2 a = p0.xy / p0.w;
        vec2 b = p1.xy / p1.w;
        vec2 c = p2.xy / p2.w;
        vec2 d = p3.xy / p3.w;
        if (any(isnan(a)) || any(isnan(b)) || any(isnan(c)) || any(isnan(d))
            || any(isinf(a)) || any(isinf(b)) || any(isinf(c)) || any(isinf(d))) {
            keep = true;
        } else {
            float minX = min(min(a.x, b.x), min(c.x, d.x));
            float maxX = max(max(a.x, b.x), max(c.x, d.x));
            float minY = min(min(a.y, b.y), min(c.y, d.y));
            float maxY = max(max(a.y, b.y), max(c.y, d.y));
            bool outside = maxX < -1.0 - kMargin || minX > 1.0 + kMargin
                || maxY < -1.0 - kMargin || minY > 1.0 + kMargin;
            vec2 areaA = b - a;
            vec2 areaB = c - a;
            vec2 areaC = c - d;
            vec2 areaD = b - d;
            float area1 = abs(areaA.x * areaB.y - areaA.y * areaB.x);
            float area2 = abs(areaC.x * areaD.y - areaC.y * areaD.x);
            keep = !(outside || (area1 < 1.0e-12 && area2 < 1.0e-12));
        }
    }

    uint slot = q * 3u;
    if (keep) {
        outputIndices[slot] = sourceIndices[slot];
        outputIndices[slot + 1u] = sourceIndices[slot + 1u];
        outputIndices[slot + 2u] = sourceIndices[slot + 2u];
    } else {
        uint firstIndex = sourceIndices[slot] & 0xffffu;
        uint collapsed = firstIndex | (firstIndex << 16u);
        outputIndices[slot] = collapsed;
        outputIndices[slot + 1u] = collapsed;
        outputIndices[slot + 2u] = collapsed;
    }
}
)";
#endif
}

bool buildComputeProgram() noexcept {
    if (g_computeProgram) return true;
    if (g_shaderFailed) return false;

    auto const shader = g_gl.createShader(kGlComputeShader);
    if (!shader) {
        g_shaderFailed = true;
        return false;
    }
    auto const* source = computeShaderSource();
    g_gl.shaderSource(shader, 1, &source, nullptr);
    g_gl.compileShader(shader);
    GLint compiled = 0;
    g_gl.getShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        g_gl.deleteShader(shader);
        g_shaderFailed = true;
        return false;
    }

    auto const program = g_gl.createProgram();
    if (!program) {
        g_gl.deleteShader(shader);
        g_shaderFailed = true;
        return false;
    }
    g_gl.attachShader(program, shader);
    g_gl.linkProgram(program);
    g_gl.deleteShader(shader);
    GLint linked = 0;
    g_gl.getProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        g_gl.deleteProgram(program);
        g_shaderFailed = true;
        return false;
    }

    auto const mvp = g_gl.getUniformLocation(program, "uMvp");
    auto const total = g_gl.getUniformLocation(program, "uTotalQuads");
    if (mvp < 0 || total < 0) {
        g_gl.deleteProgram(program);
        g_shaderFailed = true;
        return false;
    }
    g_computeProgram = program;
    g_mvpLocation = mvp;
    g_totalLocation = total;
    return true;
}

AtlasGpuBuffers* buffersForAtlas(CCTextureAtlas* atlas) noexcept {
    auto const address = reinterpret_cast<std::uintptr_t>(atlas);
    auto const index = ((address >> 4u) ^ (address >> 13u) ^ (address >> 21u))
        % kGpuCacheCapacity;
    auto& slot = g_atlasBuffers[index];

    auto const same = slot.atlas == atlas
        && slot.quadData == reinterpret_cast<std::uintptr_t>(atlas->m_pQuads)
        && slot.indexData == reinterpret_cast<std::uintptr_t>(atlas->m_pIndices)
        && slot.totalQuads == atlas->getTotalQuads()
        && slot.capacity == atlas->getCapacity()
        && slot.vertexVbo == atlas->m_pBuffersVBO[0];

    if (same && slot.inputIndices && slot.outputIndices) return &slot;

    if (slot.atlas && g_context == currentContext()) {
        std::array<GLuint, 2> old{{slot.inputIndices, slot.outputIndices}};
        g_gl.deleteBuffers(2, old.data());
    }
    slot = {};
    slot.atlas = atlas;
    slot.quadData = reinterpret_cast<std::uintptr_t>(atlas->m_pQuads);
    slot.indexData = reinterpret_cast<std::uintptr_t>(atlas->m_pIndices);
    slot.totalQuads = atlas->getTotalQuads();
    slot.capacity = atlas->getCapacity();
    slot.vertexVbo = atlas->m_pBuffersVBO[0];

    auto const words = static_cast<std::size_t>(slot.totalQuads) * 3u;
    if (words == 0 || words > std::numeric_limits<std::size_t>::max() / sizeof(std::uint32_t)) {
        slot = {};
        return nullptr;
    }
    std::vector<std::uint32_t> packedIndices;
    try {
        packedIndices.resize(words);
    }
    catch (...) {
        slot = {};
        return nullptr;
    }
    for (std::size_t i = 0; i < words; ++i) {
        auto const first = atlas->m_pIndices[i * 2u];
        auto const second = atlas->m_pIndices[i * 2u + 1u];
        auto const firstVertex = static_cast<std::uint32_t>(first);
        auto const secondVertex = static_cast<std::uint32_t>(second);
        if (firstVertex >= slot.totalQuads * 4u || secondVertex >= slot.totalQuads * 4u) {
            slot = {};
            return nullptr;
        }
        packedIndices[i] = firstVertex | (secondVertex << 16u);
    }

    g_gl.genBuffers(1, &slot.inputIndices);
    g_gl.genBuffers(1, &slot.outputIndices);
    if (!slot.inputIndices || !slot.outputIndices) {
        std::array<GLuint, 2> generated{{slot.inputIndices, slot.outputIndices}};
        g_gl.deleteBuffers(2, generated.data());
        slot = {};
        return nullptr;
    }

    auto const byteCount = static_cast<std::ptrdiff_t>(words * sizeof(std::uint32_t));
    GLint previousGenericSsbo = 0;
    glGetIntegerv(kGlShaderStorageBufferBinding, &previousGenericSsbo);
    g_gl.bindBuffer(kGlShaderStorageBuffer, slot.inputIndices);
    g_gl.bufferData(kGlShaderStorageBuffer, byteCount, packedIndices.data(), kStaticDraw);
    g_gl.bindBuffer(kGlShaderStorageBuffer, slot.outputIndices);
    g_gl.bufferData(kGlShaderStorageBuffer, byteCount, nullptr, kDynamicDraw);
    g_gl.bindBuffer(kGlShaderStorageBuffer, static_cast<GLuint>(previousGenericSsbo));
    if (glGetError() != GL_NO_ERROR) {
        std::array<GLuint, 2> failed{{slot.inputIndices, slot.outputIndices}};
        g_gl.deleteBuffers(2, failed.data());
        slot = {};
        return nullptr;
    }
    return &slot;
}

bool drawWithOutputIndices(
    CCTextureAtlas* atlas,
    GLuint outputIndices,
    CCGLProgram* stockProgram
) noexcept {
    if (!atlas || !outputIndices || !stockProgram || !atlas->getTexture()
        || atlas->getTotalQuads() == 0) {
        return false;
    }

    // The compute program was bound directly. Restore the batch shader before
    // defining attributes and issuing the stock vertex/fragment pipeline draw.
    g_gl.useProgram(stockProgram->getProgram());

    GLint previousArrayBuffer = 0;
    GLint previousElementBuffer = 0;
    glGetIntegerv(kGlArrayBufferBinding, &previousArrayBuffer);
    glGetIntegerv(kGlElementArrayBufferBinding, &previousElementBuffer);

    ccGLBindTexture2D(atlas->getTexture()->getName());
    g_gl.bindBuffer(kArrayBuffer, atlas->m_pBuffersVBO[0]);
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_PosColorTex);
    auto constexpr stride = static_cast<GLsizei>(sizeof(ccV3F_C4B_T2F));
    glVertexAttribPointer(
        kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, vertices))
    );
    glVertexAttribPointer(
        kCCVertexAttrib_Color, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, colors))
    );
    glVertexAttribPointer(
        kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, texCoords))
    );

    g_gl.bindBuffer(kElementArrayBuffer, outputIndices);
    glDrawElements(
        kTriangles,
        static_cast<GLsizei>(atlas->getTotalQuads() * 6u),
        kUnsignedShort,
        nullptr
    );
    g_gl.bindBuffer(kElementArrayBuffer, static_cast<GLuint>(previousElementBuffer));
    g_gl.bindBuffer(kArrayBuffer, static_cast<GLuint>(previousArrayBuffer));

    CC_INCREMENT_GL_DRAWS(1);
    return true;
}

#endif // supported desktop/mobile targets

} // namespace

bool trySubmitGpuQuadCull(
    cocos2d::CCTextureAtlas* atlas,
    cocos2d::CCGLProgram* stockProgram,
    std::array<float, 16> const& mvp,
    std::uintptr_t contextIdentity
) noexcept {
#if defined(__ANDROID__) || defined(_WIN32)
#if !CC_TEXTURE_ATLAS_USE_VAO && !CC_TEXTURE_ATLAS_USE_TRIANGLE_STRIP
    if (!atlas || !stockProgram || !atlas->m_pQuads || !atlas->m_pIndices
        || contextIdentity == 0 || currentContext() != contextIdentity
        || atlas->isDirty() || atlas->getTotalQuads() < 256
        || atlas->getTotalQuads() > kMaxComputeQuads
        || atlas->getTotalQuads() > atlas->getCapacity()
        || atlas->m_pBuffersVBO[0] == 0 || atlas->m_pBuffersVBO[1] == 0) {
        return false;
    }

    if (g_context != 0 && g_context != contextIdentity) {
        resetForDeadContext();
    }
    g_context = contextIdentity;

    if (!loadFunctions() || !runtimeVersionSupportsCompute() || !buildComputeProgram()) {
        return false;
    }

    auto* buffers = buffersForAtlas(atlas);
    if (!buffers) return false;

    GLint previousGenericSsbo = 0;
    std::array<GLint, 3> previousSsboBases{};
    g_gl.getIntegeri_v(kGlShaderStorageBufferBinding, 0, &previousSsboBases[0]);
    g_gl.getIntegeri_v(kGlShaderStorageBufferBinding, 1, &previousSsboBases[1]);
    g_gl.getIntegeri_v(kGlShaderStorageBufferBinding, 2, &previousSsboBases[2]);
    glGetIntegerv(kGlShaderStorageBufferBinding, &previousGenericSsbo);

    g_gl.useProgram(g_computeProgram);
    g_gl.uniformMatrix4fv(g_mvpLocation, 1, GL_FALSE, mvp.data());
    g_gl.uniform1ui(g_totalLocation, atlas->getTotalQuads());
    g_gl.bindBufferBase(kGlShaderStorageBuffer, 0, atlas->m_pBuffersVBO[0]);
    g_gl.bindBufferBase(kGlShaderStorageBuffer, 1, buffers->inputIndices);
    g_gl.bindBufferBase(kGlShaderStorageBuffer, 2, buffers->outputIndices);
    g_gl.dispatchCompute((atlas->getTotalQuads() + kLocalSizeX - 1u) / kLocalSizeX, 1, 1);
    g_gl.memoryBarrier(kGlShaderStorageBarrierBit | kGlElementArrayBarrierBit);
    auto const computeError = glGetError();

    for (GLuint i = 0; i < previousSsboBases.size(); ++i) {
        g_gl.bindBufferBase(kGlShaderStorageBuffer, i, static_cast<GLuint>(previousSsboBases[i]));
    }
    g_gl.bindBuffer(kGlShaderStorageBuffer, static_cast<GLuint>(previousGenericSsbo));

    if (computeError != GL_NO_ERROR) {
        // Never submit the output EBO after a rejected dispatch/barrier. Restore
        // the stock program so the caller's CPU/native fallback stays valid.
        g_gl.useProgram(stockProgram->getProgram());
        return false;
    }
    return drawWithOutputIndices(atlas, buffers->outputIndices, stockProgram);
#else
    (void)atlas;
    (void)stockProgram;
    (void)mvp;
    (void)contextIdentity;
    return false;
#endif // no-VAO / no-triangle-strip build
#else
    (void)atlas;
    (void)stockProgram;
    (void)mvp;
    (void)contextIdentity;
    return false;
#endif // Android / Windows platform
}

void invalidateGpuQuadCullAtlas(cocos2d::CCTextureAtlas* atlas) noexcept {
#if defined(__ANDROID__) || defined(_WIN32)
    if (!atlas || !g_gl.complete() || g_context == 0 || currentContext() != g_context) return;
    auto const address = reinterpret_cast<std::uintptr_t>(atlas);
    auto const index = ((address >> 4u) ^ (address >> 13u) ^ (address >> 21u))
        % kGpuCacheCapacity;
    auto& slot = g_atlasBuffers[index];
    if (slot.atlas != atlas) return;
    std::array<GLuint, 2> old{{slot.inputIndices, slot.outputIndices}};
    g_gl.deleteBuffers(2, old.data());
    slot = {};
#else
    (void)atlas;
#endif
}

void resetGpuQuadCullForCurrentContext(std::uintptr_t contextIdentity) noexcept {
#if defined(__ANDROID__) || defined(_WIN32)
    if (g_context == contextIdentity) return;
    if (g_context != 0 && contextIdentity != 0) {
        resetForDeadContext();
    } else if (contextIdentity == 0) {
        return;
    }
    g_context = contextIdentity;
#else
    (void)contextIdentity;
#endif
}

} // namespace rendercore
