// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Copyright (C) 2027 NostalgiaRealm
// Additional attribution term under GPL section 7(b): see NOTICE.md
// platform/renderer.h with WebGL 2. The game keeps its own size for a screen; what is really drawn can be larger or
// smaller (PortSetPicture), so that text and places stay right at every resolution.
#include "../platform/renderer.h"

#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <emscripten/html5.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>

#include "picture.h"

static const char g_vertexCode[] = R"(#version 300 es
layout(location = 0) in vec4 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec4 a_specular;
layout(location = 3) in vec2 a_texCoord;
centroid out vec4 v_color;
centroid out vec4 v_specular;
centroid out vec2 v_texCoord;
void main()
{
    // The first row of a picture is its top, and WebGL measures the depth from -1.
    gl_Position = vec4(a_position.x, -a_position.y, 2.0 * a_position.z - a_position.w, a_position.w);
    v_color = a_color.bgra;
    v_specular = a_specular.bgra;
    v_texCoord = a_texCoord;
}
)";

// As platform/shaders/face.frag.
static const char g_fragmentCode[] = R"(#version 300 es
precision highp float;
uniform sampler2D u_texture;
uniform vec4 u_fogColor;
uniform vec4 u_mix; // the mode, whether the texture has alpha, its least alpha, whether there is fog
centroid in vec4 v_color;
centroid in vec4 v_specular;
centroid in vec2 v_texCoord;
out vec4 o_color;
void main()
{
    vec4 color = v_color;
    vec4 texel = texture(u_texture, v_texCoord);
    if (u_mix.x > 0.0) {
        if (texel.a < u_mix.z) {
            discard;
        }
        color = u_mix.x > 1.5 ? vec4(texel.rgb * color.rgb, u_mix.y > 0.0 ? texel.a : color.a)
                              : vec4(texel.rgb, u_mix.y > 0.0 ? texel.a : 1.0);
    }
    color.rgb += v_specular.rgb;
    if (u_mix.w > 0.0) {
        color.rgb = mix(u_fogColor.rgb, color.rgb, v_specular.a);
    }
    o_color = color;
}
)";

// The mean of the samples that fall in one pixel of the page.
static const char g_showVertexCode[] = R"(#version 300 es
uniform vec4 u_part; // of the picture: left, top, width, height
uniform float u_up;
out vec2 v_at;
void main()
{
    vec2 corner = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);
    vec2 at = vec2(corner.x * 0.5 + 0.5, 0.5 + u_up * corner.y * 0.5);
    v_at = u_part.xy + at * u_part.zw;
    gl_Position = vec4(corner, 0.0, 1.0);
}
)";
static const char g_showFragmentCode[] = R"(#version 300 es
precision highp float;
uniform sampler2D u_picture;
uniform vec2 u_step;
uniform int u_count;
in vec2 v_at;
out vec4 o_color;
void main()
{
    vec3 sum = vec3(0.0);
    float middle = float(u_count - 1) * 0.5;
    for (int y = 0; y < u_count; y++) {
        for (int x = 0; x < u_count; x++) {
            sum += texture(u_picture, v_at + (vec2(x, y) - middle) * u_step).rgb;
        }
    }
    o_color = vec4(sum / float(u_count * u_count), 1.0);
}
)";

struct RenderTarget
{
    int m_width, m_height;         // what the game thinks
    int m_realWidth, m_realHeight; // what it is
    int m_samples;
    GLuint m_color, m_frame;       // the picture as a texture
    GLuint m_sampleColor, m_depth, m_drawFrame;
    bool m_isFresh;
    bool m_isResolved;
};

struct RenderTexture
{
    GLuint m_texture;
    bool m_hasAlpha;
    bool m_hasKey;
    bool m_isSmooth;
};

static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE g_context;
static GLuint g_program, g_showProgram, g_vertexArray, g_emptyArray, g_vertexBuffer;
static GLint g_fogColor, g_mix, g_part, g_up, g_step, g_count;
static RenderTexture* g_white;
static PictureSize g_size = {1.0f, 1.0f, 640, 480, 0};
static float g_mostAnisotropy = 1.0f;
static PictureCounts g_counts;

// What was drawn with the same state goes to the card together.
static std::vector<RenderVertex>& g_vertices = *new std::vector<RenderVertex>;
static RenderTarget* g_target;
static RenderTexture* g_texture;
static RenderState g_state;

static GLuint Compile(const char* vertexCode, const char* fragmentCode)
{
    GLuint program = glCreateProgram();
    const char* codes[] = {vertexCode, fragmentCode};
    for (int i = 0; i < 2; i++)
    {
        GLuint shader = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        glShaderSource(shader, 1, &codes[i], NULL);
        glCompileShader(shader);
        GLint isGood;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &isGood);
        if (!isGood)
        {
            char text[512];
            glGetShaderInfoLog(shader, sizeof(text), NULL, text);
            fprintf(stderr, "ERROR: shader: %s\n", text);
        }
        glAttachShader(program, shader);
    }
    glLinkProgram(program);
    GLint isGood;
    glGetProgramiv(program, GL_LINK_STATUS, &isGood);
    return isGood ? program : 0;
}

bool PortStartRenderer(SDL_Window*)
{
    EmscriptenWebGLContextAttributes attributes;
    emscripten_webgl_init_context_attributes(&attributes);
    attributes.majorVersion = 2;
    attributes.alpha = attributes.depth = attributes.antialias = false;
    attributes.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
    g_context = emscripten_webgl_create_context("#canvas", &attributes);
    if (g_context <= 0 || emscripten_webgl_make_context_current(g_context) != EMSCRIPTEN_RESULT_SUCCESS)
        return false;
    g_program = Compile(g_vertexCode, g_fragmentCode);
    g_showProgram = Compile(g_showVertexCode, g_showFragmentCode);
    if (!g_program || !g_showProgram)
        return false;
    g_fogColor = glGetUniformLocation(g_program, "u_fogColor");
    g_mix = glGetUniformLocation(g_program, "u_mix");
    g_part = glGetUniformLocation(g_showProgram, "u_part");
    g_up = glGetUniformLocation(g_showProgram, "u_up");
    g_step = glGetUniformLocation(g_showProgram, "u_step");
    g_count = glGetUniformLocation(g_showProgram, "u_count");
    glGenVertexArrays(1, &g_emptyArray);
    glGenVertexArrays(1, &g_vertexArray);
    glBindVertexArray(g_vertexArray);
    glGenBuffers(1, &g_vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, g_vertexBuffer);
    for (int i = 0; i < 4; i++)
        glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void*) 0);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(RenderVertex), (void*) offsetof(RenderVertex, m_color));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(RenderVertex),
                          (void*) offsetof(RenderVertex, m_specular));
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void*) offsetof(RenderVertex, m_u));
    if (emscripten_webgl_enable_extension(g_context, "EXT_texture_filter_anisotropic"))
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &g_mostAnisotropy);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const uint8_t white[4] = {255, 255, 255, 255};
    g_white = PortCreateTexture(1, 1, white, false, false);
    return true;
}

static void Flush();

void PortStopRenderer()
{
    Flush();
    emscripten_webgl_destroy_context(g_context);
    g_context = 0;
}

bool PortHasRenderer()
{
    return g_context > 0;
}

// The browser takes milliseconds to answer, and every picture asks.
int PortGetMostSamples()
{
    static GLint count = -1;
    if (g_context <= 0)
        return 0;
    if (count < 0)
        glGetInternalformativ(GL_RENDERBUFFER, GL_RGBA8, GL_SAMPLES, 1, &count);
    return count;
}

int PortGetLargestPicture()
{
    GLint texture = 0, buffer = 0;
    if (g_context > 0)
    {
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &texture);
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &buffer);
    }
    return std::min(texture, buffer);
}

void PortSetPicture(const PictureSize& size)
{
    g_size = size;
}

PictureCounts PortTakeCounts()
{
    PictureCounts counts = g_counts;
    g_counts = {};
    return counts;
}

static void FreeBuffers(RenderTarget* target)
{
    glDeleteFramebuffers(1, &target->m_frame);
    glDeleteFramebuffers(1, &target->m_drawFrame);
    glDeleteTextures(1, &target->m_color);
    glDeleteRenderbuffers(1, &target->m_sampleColor);
    glDeleteRenderbuffers(1, &target->m_depth);
    target->m_frame = target->m_drawFrame = target->m_color = target->m_sampleColor = target->m_depth = 0;
}

static void MakeBuffers(RenderTarget* target)
{
    target->m_realWidth = std::max(1, (int) lroundf(target->m_width * g_size.m_scaleX));
    target->m_realHeight = std::max(1, (int) lroundf(target->m_height * g_size.m_scaleY));
    target->m_samples = std::min(g_size.m_samples, PortGetMostSamples());
    target->m_isFresh = target->m_isResolved = true;
    glGenTextures(1, &target->m_color);
    glBindTexture(GL_TEXTURE_2D, target->m_color);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, target->m_realWidth, target->m_realHeight);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &target->m_frame);
    glBindFramebuffer(GL_FRAMEBUFFER, target->m_frame);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target->m_color, 0);
    glGenRenderbuffers(1, &target->m_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, target->m_depth);
    if (target->m_samples > 1)
    {
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, target->m_samples, GL_DEPTH_COMPONENT32F, target->m_realWidth,
                                         target->m_realHeight);
        glGenRenderbuffers(1, &target->m_sampleColor);
        glBindRenderbuffer(GL_RENDERBUFFER, target->m_sampleColor);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, target->m_samples, GL_RGBA8, target->m_realWidth,
                                         target->m_realHeight);
        glGenFramebuffers(1, &target->m_drawFrame);
        glBindFramebuffer(GL_FRAMEBUFFER, target->m_drawFrame);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target->m_sampleColor);
    }
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT32F, target->m_realWidth, target->m_realHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target->m_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        fprintf(stderr, "ERROR: no room for a picture of %d by %d, %d samples\n", target->m_realWidth,
                target->m_realHeight, target->m_samples);
}

RenderTarget* PortCreateTarget(int width, int height)
{
    if (!PortHasRenderer())
        return NULL;
    RenderTarget* target = new RenderTarget();
    target->m_width = width;
    target->m_height = height;
    MakeBuffers(target);
    return target;
}

static void Resolve(RenderTarget* target)
{
    if (target->m_isResolved)
        return;
    target->m_isResolved = true;
    if (!target->m_drawFrame)
        return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target->m_drawFrame);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target->m_frame);
    glBlitFramebuffer(0, 0, target->m_realWidth, target->m_realHeight, 0, 0, target->m_realWidth, target->m_realHeight,
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

// Draws (a part of) a picture on the bound frame, smoothly.
static void DrawPicture(GLuint texture, float realWidth, float realHeight, const float part[4], int left, int top,
                        int width, int height, bool isUpsideDown)
{
    glUseProgram(g_showProgram);
    glBindVertexArray(g_emptyArray);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(true, true, true, true);
    glViewport(left, top, width, height);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform4fv(g_part, 1, part);
    glUniform1f(g_up, isUpsideDown ? -1.0f : 1.0f);
    float perX = part[2] * realWidth / width, perY = part[3] * realHeight / height;
    int count = std::clamp((int) ceilf(std::max(perX, perY) / 2.0f), 1, 4);
    glUniform1i(g_count, count);
    glUniform2f(g_step, perX / count / realWidth, perY / count / realHeight);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(g_vertexArray);
}

// The picture as the page wants it now. What was on it stays.
static void UpdateSize(RenderTarget* target)
{
    int width = std::max(1, (int) lroundf(target->m_width * g_size.m_scaleX));
    int height = std::max(1, (int) lroundf(target->m_height * g_size.m_scaleY));
    if (width == target->m_realWidth && height == target->m_realHeight &&
        target->m_samples == std::min(g_size.m_samples, PortGetMostSamples()))
        return;
    Resolve(target);
    RenderTarget old = *target;
    target->m_frame = target->m_drawFrame = target->m_color = target->m_sampleColor = target->m_depth = 0;
    MakeBuffers(target);
    if (!old.m_isFresh)
    {
        const float all[4] = {0, 0, 1, 1};
        glBindFramebuffer(GL_FRAMEBUFFER, target->m_drawFrame ? target->m_drawFrame : target->m_frame);
        glDepthMask(true);
        glClearDepthf(1.0f);
        glClear(GL_DEPTH_BUFFER_BIT);
        DrawPicture(old.m_color, old.m_realWidth, old.m_realHeight, all, 0, 0, width, height, false);
        target->m_isFresh = false;
        target->m_isResolved = false;
    }
    FreeBuffers(&old);
}

static void Bind(RenderTarget* target)
{
    UpdateSize(target);
    glBindFramebuffer(GL_FRAMEBUFFER, target->m_drawFrame ? target->m_drawFrame : target->m_frame);
    target->m_isResolved = false;
    if (target->m_isFresh)
    {
        target->m_isFresh = false;
        glColorMask(true, true, true, true);
        glDepthMask(true);
        glClearColor(0, 0, 0, 1);
        glClearDepthf(1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
}

void PortDeleteTarget(RenderTarget* target)
{
    if (!target || !PortHasRenderer())
        return;
    Flush();
    FreeBuffers(target);
    delete target;
}

void PortDeleteTexture(RenderTexture* texture)
{
    if (!texture || !PortHasRenderer())
        return;
    if (texture == g_texture)
        Flush();
    glDeleteTextures(1, &texture->m_texture);
    delete texture;
}

static void SetFilter(RenderTexture* texture, bool isSmooth)
{
    texture->m_isSmooth = isSmooth;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isSmooth ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, isSmooth ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
    if (g_mostAnisotropy > 1.0f)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, isSmooth ? std::min(16.0f, g_mostAnisotropy) : 1.0f);
}

RenderTexture* PortCreateTexture(int width, int height, const uint8_t* pixels, bool hasAlpha, bool hasKey)
{
    if (!PortHasRenderer())
        return NULL;
    Flush();
    RenderTexture* texture = new RenderTexture{0, hasAlpha, hasKey, false};
    glGenTextures(1, &texture->m_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    SetFilter(texture, false);
    g_counts.m_textures++;
    return texture;
}

void PortClear(RenderTarget* target, bool clearsColor, uint32_t color, bool clearsDepth)
{
    if (!target || (!clearsColor && !clearsDepth))
        return;
    Flush();
    Bind(target);
    glColorMask(true, true, true, true);
    glDepthMask(true);
    glClearColor((color >> 16 & 0xff) / 255.0f, (color >> 8 & 0xff) / 255.0f, (color & 0xff) / 255.0f, 1.0f);
    glClearDepthf(1.0f);
    glClear((clearsColor ? GL_COLOR_BUFFER_BIT : 0) | (clearsDepth ? GL_DEPTH_BUFFER_BIT : 0));
}

void PortDraw(RenderTarget* target, RenderTexture* texture, const RenderState& state, const RenderVertex* vertices,
              int count)
{
    if (!target || !count)
        return;
    if (!g_vertices.empty() && (g_target != target || g_texture != texture || memcmp(&g_state, &state, sizeof(state))))
        Flush();
    g_target = target;
    g_texture = texture;
    memcpy(&g_state, &state, sizeof(state));
    g_vertices.insert(g_vertices.end(), vertices, vertices + count);
}

static GLenum GetBlendFactor(int blend)
{
    static const GLenum factors[] = {GL_ONE, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA,
                                     GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR,
                                     GL_ONE_MINUS_DST_COLOR};
    return blend >= 0 && blend < (int) (sizeof(factors) / sizeof(*factors)) ? factors[blend] : GL_ONE;
}

static void Flush()
{
    if (g_vertices.empty())
        return;
    const RenderState& state = g_state;
    Bind(g_target);
    glUseProgram(g_program);
    glBindVertexArray(g_vertexArray);
    glViewport(0, 0, g_target->m_realWidth, g_target->m_realHeight);
    glColorMask(true, true, true, false); // the screen itself has no alpha
    if (state.m_isBlended)
    {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GetBlendFactor(state.m_sourceBlend), GetBlendFactor(state.m_destinationBlend), GL_ZERO,
                            GL_ONE);
    }
    else
        glDisable(GL_BLEND);
    if (state.m_testsDepth)
    {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
    }
    else
        glDisable(GL_DEPTH_TEST);
    glDepthMask(state.m_testsDepth && state.m_writesDepth);
    if (state.m_isLines)
        glDisable(GL_CULL_FACE);
    else
    {
        // The clockwise ones are in front, and the picture is upside down.
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
    }
    RenderTexture* texture = g_texture ? g_texture : g_white;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->m_texture);
    if (texture->m_isSmooth != state.m_isSmooth)
        SetFilter(texture, state.m_isSmooth);
    glUniform4f(g_fogColor, (state.m_fogColor >> 16 & 0xff) / 255.0f, (state.m_fogColor >> 8 & 0xff) / 255.0f,
                (state.m_fogColor & 0xff) / 255.0f, 1.0f);
    float least = state.m_skipsKey && texture->m_hasKey ? (texture->m_hasAlpha ? 0.002f : 0.5f) : 0.0f;
    glUniform4f(g_mix, g_texture ? state.m_mode : RENDER_PLAIN, texture->m_hasAlpha, least, state.m_hasFog);
    glBindBuffer(GL_ARRAY_BUFFER, g_vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, g_vertices.size() * sizeof(RenderVertex), g_vertices.data(), GL_STREAM_DRAW);
    glDrawArrays(state.m_isLines ? GL_LINES : GL_TRIANGLES, 0, g_vertices.size());
    g_counts.m_draws++;
    g_counts.m_corners += g_vertices.size();
    g_vertices.clear();
}

void PortCopyTarget(RenderTarget* from, const RenderArea& part, RenderTarget* to, const RenderArea& place)
{
    if (!from || !to)
        return;
    Flush();
    Bind(from);
    Resolve(from);
    Bind(to);
    const float share[4] = {(float) part.m_left / from->m_width, (float) part.m_top / from->m_height,
                            (float) part.m_width / from->m_width, (float) part.m_height / from->m_height};
    float x = (float) to->m_realWidth / to->m_width, y = (float) to->m_realHeight / to->m_height;
    int left = lroundf(place.m_left * x), top = lroundf(place.m_top * y);
    int right = lroundf((place.m_left + place.m_width) * x), bottom = lroundf((place.m_top + place.m_height) * y);
    DrawPicture(from->m_color, from->m_realWidth, from->m_realHeight, share, left, top, right - left, bottom - top, false);
}

// A picture with the size that the game thinks it has.
static GLuint g_plain, g_plainFrame;
static int g_plainWidth, g_plainHeight;

static void BindPlain(int width, int height)
{
    if (!g_plain)
    {
        glGenTextures(1, &g_plain);
        glGenFramebuffers(1, &g_plainFrame);
    }
    glBindTexture(GL_TEXTURE_2D, g_plain);
    if (g_plainWidth != width || g_plainHeight != height)
    {
        g_plainWidth = width;
        g_plainHeight = height;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, g_plainFrame);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_plain, 0);
    }
}

bool PortReadTarget(RenderTarget* target, uint8_t* pixels)
{
    if (!target)
        return false;
    Flush();
    Bind(target);
    Resolve(target);
    BindPlain(target->m_width, target->m_height);
    glBindFramebuffer(GL_FRAMEBUFFER, g_plainFrame);
    const float all[4] = {0, 0, 1, 1};
    DrawPicture(target->m_color, target->m_realWidth, target->m_realHeight, all, 0, 0, target->m_width,
                target->m_height, false);
    glReadPixels(0, 0, target->m_width, target->m_height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    g_counts.m_reads++;
    return true;
}

void PortWriteTarget(RenderTarget* target, const uint8_t* pixels)
{
    if (!target)
        return;
    Flush();
    BindPlain(target->m_width, target->m_height);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, target->m_width, target->m_height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    Bind(target);
    const float all[4] = {0, 0, 1, 1};
    DrawPicture(g_plain, target->m_width, target->m_height, all, 0, 0, target->m_realWidth, target->m_realHeight, false);
    g_counts.m_writes++;
}

void PortShowTarget(RenderTarget* target)
{
    if (!target)
        return;
    Flush();
    Bind(target);
    Resolve(target);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    int width = g_size.m_pageWidth, height = g_size.m_pageHeight;
    glViewport(0, 0, width, height);
    glColorMask(true, true, true, true);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    const float all[4] = {0, 0, 1, 1};
    // The pixels of the game can be wider than high: what counts is the shape of the picture as it is drawn.
    float shape = (float) target->m_realWidth / target->m_realHeight;
    int fitWidth = std::min(width, (int) lroundf(height * shape)), fitHeight = std::min(height, (int) lroundf(width / shape));
    DrawPicture(target->m_color, target->m_realWidth, target->m_realHeight, all, (width - fitWidth) / 2,
                (height - fitHeight) / 2, fitWidth, fitHeight, true);
    g_counts.m_shown++;
}
