// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Direct3D: puts the corners in their place on the screen and gives them to renderer.cpp.
#include <algorithm>
#include <d3d.h>
#include <math.h>

#include "port.h"
#include "renderer.h"
#include "surface.h"

const GUID IID_IDirect3D2 = {0x6aae1ec1, 0x662a, 0x11d0, {0x88, 0x9d, 0x00, 0xaa, 0x00, 0xbb, 0xb7, 0x6a}};
const GUID IID_IDirect3DTexture2 = {0x93281502, 0x8cf8, 0x11d0, {0x89, 0xab, 0x00, 0xa0, 0xc9, 0x05, 0x41, 0x29}};
const GUID IID_IDirect3DHALDevice = {0x84e63de0, 0x46aa, 0x11cf, {0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e}};
const GUID IID_IDirect3DRampDevice = {0xf2086b20, 0x259f, 0x11cf, {0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56}};
const GUID IID_IDirect3DRGBDevice = {0xa4665c60, 0x2673, 0x11cf, {0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56}};

PortView g_portView = {0, 0, 640, 480, 0, 0, 640, 480};
PortHudPlace g_portHudPlace = {0, 0, false, false};

// From the picture of the game to the part of the world that is shown.
static void ShowPart(RenderVertex& vertex, const PortHudPlace& place)
{
    const PortView& view = g_portView;
    if (place.m_isWhole)
        return;
    float left = -view.m_left;
    float top = -view.m_top;
    if (place.m_isHud)
    {
        left += place.m_x < 0.0f ? -place.m_x * view.m_hudLeft : place.m_x * (view.m_hudRight - 640.0f);
        top += place.m_y < 0.0f ? -place.m_y * view.m_hudTop : place.m_y * (view.m_hudBottom - 480.0f);
    }
    vertex.m_x = ((vertex.m_x + vertex.m_w) * 640.0f + 2.0f * left * vertex.m_w) / view.m_width - vertex.m_w;
    vertex.m_y = vertex.m_w - ((vertex.m_w - vertex.m_y) * 480.0f + 2.0f * top * vertex.m_w) / view.m_height;
}

Texture::Texture(Surface* surface) : SideOf(surface), m_surface(surface)
{
}

HRESULT Texture::GetHandle(IDirect3DDevice2*, D3DTEXTUREHANDLE* handle)
{
    *handle = (D3DTEXTUREHANDLE) (uintptr_t) m_surface;
    return D3D_OK;
}

HRESULT Texture::Load(IDirect3DTexture2* source)
{
    return m_surface->CopyFrom(*static_cast<Texture*>(source)->m_surface) ? D3D_OK : D3DERR_TEXTURE_LOAD_FAILED;
}

static void Describe(D3DDEVICEDESC& hardware)
{
    const DWORD blends = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR |
        D3DPBLENDCAPS_SRCALPHA | D3DPBLENDCAPS_INVSRCALPHA | D3DPBLENDCAPS_DESTALPHA | D3DPBLENDCAPS_INVDESTALPHA |
        D3DPBLENDCAPS_DESTCOLOR | D3DPBLENDCAPS_INVDESTCOLOR | D3DPBLENDCAPS_SRCALPHASAT |
        D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA;
    hardware = {};
    hardware.dwSize = sizeof(hardware);
    hardware.dwFlags = D3DDD_COLORMODEL | D3DDD_DEVCAPS | D3DDD_LIGHTINGCAPS | D3DDD_BCLIPPING |
        D3DDD_DEVICERENDERBITDEPTH | D3DDD_DEVICEZBUFFERBITDEPTH;
    hardware.dcmColorModel = D3DCOLOR_RGB;
    hardware.dwDevCaps = D3DDEVCAPS_TEXTUREVIDEOMEMORY;
    hardware.bClipping = TRUE;
    hardware.dlcLightingCaps.dwSize = sizeof(hardware.dlcLightingCaps);
    hardware.dlcLightingCaps.dwCaps =
        D3DLIGHTCAPS_POINT | D3DLIGHTCAPS_SPOT | D3DLIGHTCAPS_DIRECTIONAL | D3DLIGHTCAPS_PARALLELPOINT;
    hardware.dlcLightingCaps.dwNumLights = 8;
    hardware.dpcTriCaps.dwSize = sizeof(hardware.dpcTriCaps);
    hardware.dpcTriCaps.dwSrcBlendCaps = blends;
    hardware.dpcTriCaps.dwDestBlendCaps = blends & ~(D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA);
    hardware.dwDeviceRenderBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    hardware.dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24;
    hardware.dwMinTextureWidth = hardware.dwMinTextureHeight = 1;
    hardware.dwMaxTextureWidth = hardware.dwMaxTextureHeight = 4096;
}

class Material : public Object<IDirect3DMaterial2>
{
public:
    HRESULT GetHandle(IDirect3DDevice2*, D3DMATERIALHANDLE* handle) override
    {
        *handle = (D3DMATERIALHANDLE) (uintptr_t) this;
        return D3D_OK;
    }
    HRESULT SetMaterial(D3DMATERIAL* material) override
    {
        m_data = *material;
        return D3D_OK;
    }

    D3DMATERIAL m_data = {};
};

static BYTE ToByte(float value)
{
    return value <= 0.0f ? 0 : value >= 1.0f ? 255 : (BYTE) (value * 255.0f + 0.5f);
}

static DWORD ToColor(const D3DCOLORVALUE& color, float alpha)
{
    return RGBA_MAKE(ToByte(color.r), ToByte(color.g), ToByte(color.b), ToByte(alpha));
}

class Device;

class Viewport : public Object<IDirect3DViewport2>
{
public:
    HRESULT Clear(DWORD, D3DRECT*, DWORD planes) override;
    HRESULT SetBackground(D3DMATERIALHANDLE material) override
    {
        m_background = (Material*) (uintptr_t) material;
        return D3D_OK;
    }
    HRESULT SetViewport2(D3DVIEWPORT2* data) override
    {
        m_data = *data;
        return D3D_OK;
    }

    Device* m_device = NULL;
    D3DVIEWPORT2 m_data = {};

private:
    Material* m_background = NULL;
};

static D3DMATRIX Multiply(const D3DMATRIX& a, const D3DMATRIX& b)
{
    D3DMATRIX result;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++)
            result(row, column) = a(row, 0) * b(0, column) + a(row, 1) * b(1, column) + a(row, 2) * b(2, column) +
                a(row, 3) * b(3, column);
    return result;
}

static float ToFloat(DWORD bits)
{
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

class Device : public Object<IDirect3DDevice2>
{
public:
    // The states that Direct3D starts with, as far as the game uses them.
    explicit Device(Surface* screen) : m_screen(screen)
    {
        m_screen->AddRef();
        m_states[D3DRENDERSTATE_TEXTUREPERSPECTIVE] = TRUE;
        m_states[D3DRENDERSTATE_ZENABLE] = TRUE;
        m_states[D3DRENDERSTATE_FILLMODE] = D3DFILL_SOLID;
        m_states[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD;
        m_states[D3DRENDERSTATE_ZWRITEENABLE] = TRUE;
        m_states[D3DRENDERSTATE_TEXTUREMAG] = D3DFILTER_NEAREST;
        m_states[D3DRENDERSTATE_TEXTUREMIN] = D3DFILTER_NEAREST;
        m_states[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_ONE;
        m_states[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_ZERO;
        m_states[D3DRENDERSTATE_TEXTUREMAPBLEND] = D3DTBLEND_MODULATE;
        for (D3DMATRIX& matrix : m_matrices)
            for (int i = 0; i < 16; i++)
                matrix(i / 4, i % 4) = i % 5 ? 0.0f : 1.0f;
    }
    ~Device() override
    {
        if (m_viewport)
            m_viewport->Release();
        m_screen->Release();
    }

    HRESULT AddViewport(IDirect3DViewport2* viewport) override
    {
        static_cast<Viewport*>(viewport)->m_device = this;
        return D3D_OK;
    }
    HRESULT BeginScene() override { return D3D_OK; }
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE primitive, D3DVERTEXTYPE type, LPVOID vertices, DWORD vertexCount,
                                 WORD* indices, DWORD indexCount, DWORD) override
    {
        for (DWORD i = 0; i < indexCount; i++)
            if (indices[i] >= vertexCount)
                return DDERR_INVALIDPARAMS;
        return Draw(primitive, type, vertices, vertexCount, indices, indexCount);
    }
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE primitive, D3DVERTEXTYPE type, LPVOID vertices, DWORD count, DWORD) override
    {
        return Draw(primitive, type, vertices, count, NULL, count);
    }
    HRESULT EndScene() override { return D3D_OK; }

    // The game can use all of these. They come in the order of the recordings of the original, so that it makes the
    // same choices.
    HRESULT EnumTextureFormats(LPD3DENUMTEXTUREFORMATSCALLBACK callback, LPVOID context) override
    {
        static const DWORD formats[][5] = {
            {16, 0x7c00, 0x03e0, 0x001f, 0},          {16, 0x7c00, 0x03e0, 0x001f, 0x8000},
            {16, 0x0f00, 0x00f0, 0x000f, 0xf000},     {16, 0xf800, 0x07e0, 0x001f, 0},
            {32, 0xff0000, 0x00ff00, 0x0000ff, 0},    {32, 0xff0000, 0x00ff00, 0x0000ff, 0xff000000},
        };
        for (const DWORD* format : formats)
        {
            DDSURFACEDESC description = {};
            description.dwSize = sizeof(description);
            description.dwFlags = DDSD_CAPS | DDSD_PIXELFORMAT;
            description.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
            DDPIXELFORMAT& pixel = description.ddpfPixelFormat;
            pixel.dwSize = sizeof(pixel);
            pixel.dwFlags = DDPF_RGB | (format[4] ? DDPF_ALPHAPIXELS : 0);
            pixel.dwRGBBitCount = format[0];
            pixel.dwRBitMask = format[1];
            pixel.dwGBitMask = format[2];
            pixel.dwBBitMask = format[3];
            pixel.dwRGBAlphaBitMask = format[4];
            if (callback(&description, context) != D3DENUMRET_OK)
                break;
        }
        return D3D_OK;
    }
    HRESULT GetCaps(D3DDEVICEDESC* hardware, D3DDEVICEDESC* software) override
    {
        Describe(*hardware);
        *software = {};
        software->dwSize = sizeof(*software);
        return D3D_OK;
    }
    HRESULT GetRenderState(D3DRENDERSTATETYPE state, DWORD* value) override
    {
        if ((unsigned) state >= STATE_COUNT)
            return DDERR_INVALIDPARAMS;
        *value = m_states[state];
        return D3D_OK;
    }
    HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value) override
    {
        if ((unsigned) state >= STATE_COUNT)
            return DDERR_INVALIDPARAMS;
        m_states[state] = value;
        return D3D_OK;
    }
    HRESULT SetCurrentViewport(IDirect3DViewport2* viewport) override
    {
        viewport->AddRef();
        if (m_viewport)
            m_viewport->Release();
        m_viewport = static_cast<Viewport*>(viewport);
        m_viewport->m_device = this;
        return D3D_OK;
    }
    HRESULT SetLightState(D3DLIGHTSTATETYPE state, DWORD value) override
    {
        if ((unsigned) state >= LIGHT_STATE_COUNT)
            return DDERR_INVALIDPARAMS;
        m_lightStates[state] = value;
        return D3D_OK;
    }
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE kind, D3DMATRIX* matrix) override
    {
        if (kind < D3DTRANSFORMSTATE_WORLD || kind > D3DTRANSFORMSTATE_PROJECTION)
            return DDERR_INVALIDPARAMS;
        m_matrices[kind - 1] = *matrix;
        m_isMatrixOld = true;
        return D3D_OK;
    }

    Surface* GetScreen() { return m_screen; }

private:
    RenderVertex Place(float x, float y, float z) const;
    RenderVertex PlaceOnScreen(const D3DTLVERTEX& vertex, const DDSURFACEDESC& screen) const;
    void Finish(RenderVertex& vertex) const;
    DWORD AddFog(DWORD specular, float distance) const;
    void MakeVertices(D3DVERTEXTYPE type, const void* vertices, DWORD first, DWORD count);
    RenderState GetState(D3DPRIMITIVETYPE primitive) const;
    HRESULT Draw(D3DPRIMITIVETYPE primitive, D3DVERTEXTYPE type, const void* vertices, DWORD vertexCount,
                 const WORD* indices, DWORD count);

    static const unsigned STATE_COUNT = 128;
    static const unsigned LIGHT_STATE_COUNT = 9;
    Surface* m_screen;
    Viewport* m_viewport = NULL;
    DWORD m_states[STATE_COUNT] = {};
    DWORD m_lightStates[LIGHT_STATE_COUNT] = {};
    D3DMATRIX m_matrices[3]; // world, view and projection
    D3DMATRIX m_worldView;
    D3DMATRIX m_toScreen;    // all three
    bool m_isMatrixOld = true;
    std::vector<RenderVertex> m_placed;  // the corners of one call
    std::vector<RenderVertex> m_corners; // the same, three for every triangle
};

// The game always clears the whole screen.
HRESULT Viewport::Clear(DWORD, D3DRECT*, DWORD planes)
{
    if (!m_device)
        return DDERR_INVALIDPARAMS;
    DWORD color = m_background ? ToColor(m_background->m_data.diffuse, 1.0f) : 0;
    PortClear(m_device->GetScreen()->GetTargetToDraw(), planes & D3DCLEAR_TARGET, color, planes & D3DCLEAR_ZBUFFER);
    return D3D_OK;
}

// From -1 to 1 in the viewport to -1 to 1 on the screen. In this Direct3D a whole number is the middle of a pixel, on
// today's cards its corner. That makes half a pixel.
void Device::Finish(RenderVertex& vertex) const
{
    const D3DVIEWPORT2& viewport = m_viewport->m_data;
    DDSURFACEDESC screen;
    m_screen->GetSurfaceDesc(&screen);
    float left = viewport.dwX + 0.5f;
    float top = viewport.dwY + 0.5f;
    vertex.m_x = ((vertex.m_x + vertex.m_w) * viewport.dwWidth + 2.0f * left * vertex.m_w) / screen.dwWidth - vertex.m_w;
    vertex.m_y = vertex.m_w - ((vertex.m_w - vertex.m_y) * viewport.dwHeight + 2.0f * top * vertex.m_w) / screen.dwHeight;
    // How much nearer a picture on the road is than the road.
    vertex.m_z -= m_states[D3DRENDERSTATE_ZBIAS] * 0.00005f * vertex.m_w;
}

RenderVertex Device::Place(float x, float y, float z) const
{
    const D3DMATRIX& matrix = m_toScreen;
    const D3DVIEWPORT2& viewport = m_viewport->m_data;
    RenderVertex result;
    float w = x * matrix(0, 3) + y * matrix(1, 3) + z * matrix(2, 3) + matrix(3, 3);
    float placedX = x * matrix(0, 0) + y * matrix(1, 0) + z * matrix(2, 0) + matrix(3, 0);
    float placedY = x * matrix(0, 1) + y * matrix(1, 1) + z * matrix(2, 1) + matrix(3, 1);
    float placedZ = x * matrix(0, 2) + y * matrix(1, 2) + z * matrix(2, 2) + matrix(3, 2);
    result.m_x = 2.0f * (placedX - viewport.dvClipX * w) / viewport.dvClipWidth - w;
    result.m_y = w - 2.0f * (viewport.dvClipY * w - placedY) / viewport.dvClipHeight;
    result.m_z = (placedZ - viewport.dvMinZ * w) / (viewport.dvMaxZ - viewport.dvMinZ);
    result.m_w = w;
    Finish(result);
    ShowPart(result, g_portHudPlace);
    return result;
}

RenderVertex Device::PlaceOnScreen(const D3DTLVERTEX& vertex, const DDSURFACEDESC& screen) const
{
    RenderVertex result;
    float w = vertex.rhw > 0.0f ? 1.0f / vertex.rhw : 1.0f;
    float depth = fminf(fmaxf(vertex.sz, 0.0f), 1.0f);
    result.m_x = (2.0f * (vertex.sx + 0.5f) / screen.dwWidth - 1.0f) * w;
    result.m_y = (1.0f - 2.0f * (vertex.sy + 0.5f) / screen.dwHeight) * w;
    result.m_z = depth * w;
    result.m_w = w;
    // Only the map comes this way.
    ShowPart(result, {-1.0f, 1.0f, true, false});
    return result;
}

// How clear a corner is goes in the alpha of its specular color, as Direct3D does it.
DWORD Device::AddFog(DWORD specular, float distance) const
{
    if (!m_states[D3DRENDERSTATE_FOGENABLE])
        return specular | 0xff000000;
    float density = ToFloat(m_lightStates[D3DLIGHTSTATE_FOGDENSITY]);
    float start = ToFloat(m_lightStates[D3DLIGHTSTATE_FOGSTART]);
    float end = ToFloat(m_lightStates[D3DLIGHTSTATE_FOGEND]);
    float clear;
    switch (m_lightStates[D3DLIGHTSTATE_FOGMODE])
    {
    case 1:
        clear = expf(-distance * density);
        break;
    case 2:
        clear = expf(-distance * density * distance * density);
        break;
    case 3:
        clear = end > start ? (end - distance) / (end - start) : 1.0f;
        break;
    default:
        return specular;
    }
    return RGBA_SETALPHA(specular, ToByte(clear));
}

void Device::MakeVertices(D3DVERTEXTYPE type, const void* vertices, DWORD first, DWORD count)
{
    if (m_isMatrixOld)
    {
        m_worldView = Multiply(m_matrices[0], m_matrices[1]);
        m_toScreen = Multiply(m_worldView, m_matrices[2]);
        m_isMatrixOld = false;
    }
    if (m_placed.size() < count)
        m_placed.resize(count);
    // The game has no lamps, so what Direct3D has to light gets only the light of its material.
    DWORD light = 0xffffffff;
    if (Material* material = (Material*) (uintptr_t) m_lightStates[D3DLIGHTSTATE_MATERIAL])
        light = ToColor(material->m_data.emissive, material->m_data.diffuse.a);
    DDSURFACEDESC screen;
    m_screen->GetSurfaceDesc(&screen);
    for (DWORD i = first; i < count; i++)
    {
        RenderVertex& placed = m_placed[i];
        if (type == D3DVT_TLVERTEX)
        {
            const D3DTLVERTEX& vertex = ((const D3DTLVERTEX*) vertices)[i];
            placed = PlaceOnScreen(vertex, screen);
            placed.m_color = vertex.color;
            placed.m_specular = m_states[D3DRENDERSTATE_FOGENABLE] ? vertex.specular : vertex.specular | 0xff000000;
            placed.m_u = vertex.tu;
            placed.m_v = vertex.tv;
            continue;
        }
        // The two others have the place and the texture at the same offsets.
        const D3DLVERTEX& vertex = ((const D3DLVERTEX*) vertices)[i];
        float distance = vertex.x * m_worldView(0, 2) + vertex.y * m_worldView(1, 2) + vertex.z * m_worldView(2, 2) +
            m_worldView(3, 2);
        placed = Place(vertex.x, vertex.y, vertex.z);
        placed.m_color = type == D3DVT_LVERTEX ? vertex.color : light;
        placed.m_specular = AddFog(type == D3DVT_LVERTEX ? vertex.specular : 0, distance);
        placed.m_u = vertex.tu;
        placed.m_v = vertex.tv;
    }
}

RenderState Device::GetState(D3DPRIMITIVETYPE primitive) const
{
    RenderState state;
    memset(&state, 0, sizeof(state)); // also what is between the members: the renderer compares whole states
    switch (m_states[D3DRENDERSTATE_TEXTUREMAPBLEND])
    {
    case D3DTBLEND_DECAL:
    case D3DTBLEND_COPY:
        state.m_mode = RENDER_TEXTURE;
        break;
    default:
        state.m_mode = RENDER_TEXTURE_TIMES_COLOR;
        break;
    }
    state.m_isLines = primitive == D3DPT_LINELIST;
    state.m_isWireframe = m_states[D3DRENDERSTATE_FILLMODE] == D3DFILL_WIREFRAME;
    state.m_isBlended = m_states[D3DRENDERSTATE_ALPHABLENDENABLE];
    if (state.m_isBlended)
    {
        state.m_sourceBlend = m_states[D3DRENDERSTATE_SRCBLEND];
        state.m_destinationBlend = m_states[D3DRENDERSTATE_DESTBLEND];
    }
    state.m_testsDepth = m_states[D3DRENDERSTATE_ZENABLE];
    state.m_writesDepth = m_states[D3DRENDERSTATE_ZWRITEENABLE];
    state.m_isSmooth = m_states[D3DRENDERSTATE_TEXTUREMAG] == D3DFILTER_LINEAR;
    state.m_skipsKey = m_states[D3DRENDERSTATE_COLORKEYENABLE];
    state.m_hasFog = m_states[D3DRENDERSTATE_FOGENABLE];
    if (state.m_hasFog)
        state.m_fogColor = m_states[D3DRENDERSTATE_FOGCOLOR];
    return state;
}

HRESULT Device::Draw(D3DPRIMITIVETYPE primitive, D3DVERTEXTYPE type, const void* vertices, DWORD vertexCount,
                     const WORD* indices, DWORD count)
{
    if (!PortHasRenderer())
        return D3D_OK;
    if (!m_viewport)
        return DDERR_INVALIDPARAMS;
    // A mesh gives all its corners with every part of it that has another texture.
    DWORD first = 0;
    if (indices && count)
    {
        auto used = std::minmax_element(indices, indices + count);
        first = *used.first;
        vertexCount = std::min<DWORD>(vertexCount, *used.second + 1);
    }
    MakeVertices(type, vertices, first, vertexCount);
    auto add = [&](DWORD index)
    {
        m_corners.push_back(m_placed[indices ? indices[index] : index]);
    };
    m_corners.clear();
    switch (primitive)
    {
    case D3DPT_LINELIST:
        for (DWORD i = 0; i < count / 2 * 2; i++)
            add(i);
        break;
    case D3DPT_TRIANGLELIST:
        for (DWORD i = 0; i < count / 3 * 3; i++)
            add(i);
        break;
    case D3DPT_TRIANGLESTRIP:
        // Every second triangle goes round the other way.
        for (DWORD i = 0; i + 2 < count; i++)
        {
            add(i);
            add(i + 1 + i % 2);
            add(i + 2 - i % 2);
        }
        break;
    case D3DPT_TRIANGLEFAN:
        for (DWORD i = 1; i + 1 < count; i++)
        {
            add(0);
            add(i);
            add(i + 1);
        }
        break;
    }
    if (m_states[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT && primitive != D3DPT_LINELIST)
        for (size_t i = 0; i + 2 < m_corners.size(); i += 3)
            m_corners[i + 1].m_color = m_corners[i + 2].m_color = m_corners[i].m_color;
    Surface* picture = (Surface*) (uintptr_t) m_states[D3DRENDERSTATE_TEXTUREHANDLE];
    RenderTexture* texture = picture ? picture->GetRenderTexture() : NULL;
    PortDraw(m_screen->GetTargetToDraw(), texture, GetState(primitive), m_corners.data(), m_corners.size());
    return D3D_OK;
}

class Direct3D : public Object<IDirect3D2>
{
public:
    HRESULT CreateDevice(const GUID&, IDirectDrawSurface* screen, IDirect3DDevice2** device) override
    {
        *device = new Device(static_cast<Surface*>(screen));
        return D3D_OK;
    }
    HRESULT CreateMaterial(IDirect3DMaterial2** material, IUnknown*) override
    {
        *material = new Material;
        return D3D_OK;
    }
    HRESULT CreateViewport(IDirect3DViewport2** viewport, IUnknown*) override
    {
        *viewport = new Viewport;
        return D3D_OK;
    }
    HRESULT EnumDevices(LPD3DENUMDEVICESCALLBACK callback, LPVOID context) override
    {
        GUID guid = IID_IDirect3DHALDevice;
        char description[] = "The port";
        char name[] = "Direct3D HAL";
        D3DDEVICEDESC hardware;
        D3DDEVICEDESC software = {};
        Describe(hardware);
        software.dwSize = sizeof(software);
        callback(&guid, description, name, &hardware, &software, context);
        return D3D_OK;
    }
};

IDirect3D2* PortCreateDirect3D()
{
    return new Direct3D;
}
