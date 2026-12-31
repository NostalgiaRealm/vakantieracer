// Pictures and texts on the screen. Original file: RED\Game\prog\gfx_main.cpp. The ones from
// 0x0042db10 on lie between it and gfx_pbar.cpp, so for these the file is a guess. The names are
// ours, except draw_2d_display; the program itself calls three others draw_2d_text, draw_2d_item and
// draw_2d_translucent_item.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../dxdraw/clipblit.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/pformat.h"
#include "../dxdraw/sprite.h"
#include "../dxdraw/surface.h"
#include "gfx_main.h"
#include "menuanim.h"
#include "settings.h"

extern DDPIXELFORMAT g_screenFormat; // 0x005907a0

void DrawDashboard();                                 // 0x0042c660
int LoadPcx(int screen, const char* name, int flags); // 0x004944e0

// 0x0048d980
IDirectDrawSurface* LoadTga(const char* name, int* width, int* height, int capabilities, DDPIXELFORMAT* format);

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_main.cpp"

// The places of what is drawn over the race, for 256 colors and for high color.
// GLOBAL: SPEL 0x004f8830
OverlayItem g_overlayItems[2][OVERLAY_ITEM_COUNT] = {
    {
        {-1, 190, 180}, {-1, 206, 164}, {-1, 112, 3}, {22, 266, 144}, // 0
        {20, 204, 189}, {-1, 6, 5}, {-1, 260, 4}, {-1, 283, 133}, // 4
        {-1, 30, 30}, {-1, 46, 4}, {-1, 278, 176}, {-1, 4, 130}, // 8
        {-1, 0, 0}, {-1, 175, 162}, {18, 246, 177}, {43, 0, 0}, // 12
        {-1, 10, 400}, {-1, 100, 100}, {-1, 49, 60}, {-1, 49, 85}, // 16
        {-1, 49, 110}, {-1, 210, 60}, {-1, 199, 85}, {-1, 199, 110}, // 20
        {-1, 49, 140}, {-1, 210, 140}, {-1, 280, 25}, {-1, 160, 100}, // 24
        {-1, 40, 135}, {16, 160, 50}, {-1, 8, 56}, {-1, 8, 69}, // 28
        {-1, 65, 90}, {-1, 65, 90}, {15, 160, 100}, {-1, 160, 67}, // 32
        {-1, 160, 86}, {-1, 160, 100}, {-1, 261, 1}, {-1, 258, 11}, // 36
        {-1, 263, 23}, {-1, 238, 33}, {-1, 278, 33}, {-1, 238, 42}, // 40
        {-1, 278, 42}, {-1, 238, 51}, {-1, 278, 51}, {-1, 274, 68}, // 44
        {-1, 288, 79}, {-1, 290, 91}, {-1, 288, 102}, {8, 233, 6}, // 48
        {10, 235, 139}, {-1, 289, 152}, {20, 266, 163}, {-1, 274, 171}, // 52
        {-1, 254, 180}, {13, 229, 6}, {-1, 254, 25}, {-1, 258, 35}, // 56
        {-1, 272, 49}, {-1, 288, 59}, {7, 23, 20}, {-1, 160, 100}, // 60
        {2, 246, 35}, {-1, 116, 62}, {-1, 116, 74}, {-1, 116, 97}, // 64
        {-1, 184, 116}, {-1, 184, 130}, {-1, 184, 144}, {-1, 184, 168}, // 68
        {5, 23, 20}, {1, 117, 6}, {-1, 160, 6}, {-1, 160, 12}, // 72
        {-1, 160, 40}, {-1, 160, 10}, {-1, 184, 93}, {-1, 184, 107}, // 76
        {-1, 184, 121}, {-1, 184, 145}, {-1, 144, 64}, {-1, 0, 0}, // 80
    },
    {
        {-1, 380, 431}, {-1, 487, 381}, {-1, 221, 6}, {23, 541, 349}, // 0
        {21, 406, 456}, {-1, 11, 9}, {-1, 520, 9}, {-1, 571, 329}, // 4
        {-1, 60, 72}, {-1, 90, 9}, {-1, 557, 421}, {-1, 8, 345}, // 8
        {-1, 0, 0}, {-1, 350, 389}, {19, 489, 425}, {44, 0, 0}, // 12
        {-1, 30, 350}, {-1, 64, 109}, {-1, 74, 120}, {-1, 74, 170}, // 16
        {-1, 74, 220}, {-1, 408, 120}, {-1, 385, 170}, {-1, 385, 220}, // 20
        {-1, 74, 300}, {-1, 408, 300}, {-1, 560, 100}, {-1, 320, 240}, // 24
        {-1, 80, 277}, {17, 320, 120}, {-1, 8, 112}, {-1, 8, 138}, // 28
        {-1, 120, 200}, {-1, 120, 200}, {14, g_screenWidth / 2, g_screenHeight / 2}, {-1, g_screenWidth / 2, 170}, // 32
        {-1, g_screenWidth / 2, 220}, {-1, g_screenWidth / 2, 246}, {-1, 546, 4}, {-1, 502, 24}, // 36
        {-1, 532, 54}, {-1, 484, 75}, {-1, 553, 75}, {-1, 484, 92}, // 40
        {-1, 553, 92}, {-1, 484, 109}, {-1, 553, 109}, {-1, 567, 139}, // 44
        {-1, 571, 159}, {-1, 580, 189}, {-1, 571, 209}, {9, 474, 15}, // 48
        {11, 484, 340}, {-1, 582, 368}, {21, 540, 388}, {-1, 559, 409}, // 52
        {-1, 505, 428}, {12, 485, 15}, {-1, 522, 56}, {-1, 514, 76}, // 56
        {-1, 564, 107}, {-1, 567, 127}, {6, 49, 46}, {-1, 320, 240}, // 60
        {3, 494, 83}, {-1, 256, 159}, {-1, 256, 186}, {-1, 256, 237}, // 64
        {-1, 388, 281}, {-1, 388, 309}, {-1, 388, 337}, {-1, 388, 390}, // 68
        {4, 49, 46}, {0, 235, 15}, {-1, g_screenWidth / 2, 12}, {-1, g_screenWidth / 2, 24}, // 72
        {-1, g_screenWidth / 2, 80}, {-1, g_screenWidth / 2, 20}, {-1, 388, 207}, {-1, 388, 235}, // 76
        {-1, 388, 263}, {-1, 388, 316}, {-1, 294, 157}, {-1, 580, 349}, // 80
    },
};

// Set by SetBlendMask, for DrawTranslucentBox.
// GLOBAL: SPEL 0x0051d2ac
unsigned int g_boxBlueMask;

// GLOBAL: SPEL 0x0051d2b0
unsigned int g_boxRedMask;

// The picture of each stage that is shown while the race is loaded.
// GLOBAL: SPEL 0x0051d2b4
char g_waitScreens[MAX_STAGES][13] = {0};

// GLOBAL: SPEL 0x0051d43c
unsigned int g_boxGreenMask = 0;

// GLOBAL: SPEL 0x0051d440
int g_areBoxMasksSet = 0;

// The same for DrawTranslucentItem.
// GLOBAL: SPEL 0x0051d444
int g_areItemMasksSet = 0;

// GLOBAL: SPEL 0x0051d448
unsigned int g_itemRedMask = 0;

// GLOBAL: SPEL 0x0051d44c
unsigned int g_itemGreenMask = 0;

// GLOBAL: SPEL 0x0051d450
unsigned int g_itemBlueMask = 0;

// FUNCTION: SPEL 0x0042d670
IDirectDrawSurface* GetScreenSurface(int focus)
{
    switch (focus)
    {
    case SCREEN_FRONT:
        return g_frontSurface;
    case SCREEN_BACK:
        return g_backSurface;
    case SCREEN_BUFFER:
        return g_bufferScreen;
    default:
        FatalError("%s (%d) Unknown surface : focus=%d!\n", SOURCE, 239, focus);
        return 0;
    }
}

// FUNCTION: SPEL 0x0042d6b0
void LoadAnims()
{
    if (g_isPaletteMode)
    {
        Log("\tLoading anims for 8 bit mode\n");
        LoadMenuAnims(2);
        StartPaletteMenuAnims();
    }
    else
    {
        Log("\tLoading anims for 16 bit mode\n");
        LoadMenuAnims(2);
        StartMenuAnims();
    }
}

// FUNCTION: SPEL 0x0042d6f0
void FreeAnims()
{
    if (g_isPaletteMode)
    {
        Log("Freeing anims for 8 bit mode\n");
        FreePaletteMenuAnims();
    }
    else
    {
        Log("Freeing anims for 16 bit mode\n");
        FreeMenuAnims();
    }
}

// FUNCTION: SPEL 0x0042d720
void draw_2d_display()
{
    DrawDashboard();
}

// The picture that is shown while the race is loaded. The 0 behind the copied
// name comes one place too late, a bug of the original. The names are shorter, so it does no harm.
// FUNCTION: SPEL 0x0042d730
void DrawWaitScreen(int focus, int stage)
{
    if (stage < 0 || stage >= MAX_STAGES)
        FatalError("%s (%d) Incorrect pcx index: %d", SOURCE, 361, stage);
    if (g_resolution < 0 || g_resolution > 5)
        FatalError("%s (%d) Illegal value for game_info_display:%d", SOURCE, 367, g_resolution);
    if (g_isPaletteMode)
    {
        Log("Loading wait screen for 8-bit mode\n");
        LoadPcx(focus, g_waitScreens[stage], 25);
    }
    else
    {
        char name[64];
        int width, height;
        Log("Loading wait screen for 16-bit mode\n");
        strncpy(name, g_waitScreens[stage], 14);
        name[15] = '\0';
        char* extension = strstr(name, ".");
        if (extension)
            *extension = '\0';
        strcat(name, ".tga");
        IDirectDrawSurface* picture = LoadTga(name, &width, &height, DDSCAPS_SYSTEMMEMORY, &g_screenFormat);
        IDirectDrawSurface* screen = GetScreenSurface(focus);
        CopySurface(picture, screen, 0, 0, width, height, 0, 0, width, height, 0);
        picture->Release();
    }
}

// FUNCTION: SPEL 0x0042d870
int GetFrameImage(const char* source, int line, int animation, int frame)
{
    int image = g_animations[animation].m_frames[frame].m_image;
    if (image < 0 || image > g_imageCount)
        FatalError("%s(%d), (Anim: %d, Frame:%d ) : Illegal index %d\n", source, line, animation, frame, image);
    return image;
}

// An item with the number OVERLAY_ITEM_COUNT gets through the check here and in the next functions, a
// bug of the original.
// FUNCTION: SPEL 0x0042d8c0
void DrawOverlayText(int focus, int item, Font* font, int isCentered, int x, int y, const char* format, ...)
{
    char text[400];
    if (item < 0 || item > OVERLAY_ITEM_COUNT)
        FatalError("%s (%d) (draw_2d_text) illegal info index", SOURCE, 455);
    if (focus <= 0 || focus > 2)
        FatalError("%s (%d) (draw_2d_text) illegal focus", SOURCE, 466);
    int left = g_overlayItems[!g_isPaletteMode][item].m_x + x;
    int top = g_overlayItems[!g_isPaletteMode][item].m_y + y;
    if (g_resolution == 1 && g_isPaletteMode)
        left += 320;
    va_list arguments;
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    SetFont(font);
    if (!isCentered)
    {
        PrintInFont(focus, left, top, text);
    }
    else
    {
        int height = g_font->m_glyphs['A'].m_image->m_height;
        int width = GetTextWidth(text);
        PrintInFont(focus, left - width / 2, top - height / 2, text);
    }
}

// FUNCTION: SPEL 0x0042da10
void DrawOverlayItem(int focus, int item, int frame, int isCentered, int x, int y)
{
    if (item < 0 || item > OVERLAY_ITEM_COUNT)
        FatalError("(draw_2d_item) illegal info index");
    if (focus <= 0 || focus > 2)
        FatalError("(draw_2d_item) illegal focus");
    int animation = g_overlayItems[!g_isPaletteMode][item].m_animation;
    int left = g_overlayItems[!g_isPaletteMode][item].m_x + x;
    int top = g_overlayItems[!g_isPaletteMode][item].m_y + y;
    if (g_resolution == 1 && g_isPaletteMode)
        left += 320;
    if (frame >= g_animations[animation].m_frameCount)
        FatalError("(draw_2d_item) Frame(%d) is not in the anim (%d)", frame, animation);
    int image = g_animations[animation].m_frames[frame].m_image;
    if (isCentered)
        DrawImage(focus, image, left, top, DRAW_CLIPPED);
    else
        DrawImage(focus, image, left, top, DRAW_CLIPPED | DRAW_FROM_CORNER);
}

// Repeats a color's mask for two pixels, without its lowest bit: two colors can then be added.
// FUNCTION: SPEL 0x0042db10
void SetBlendMask(unsigned int* mask, unsigned short bits)
{
    for (unsigned int i = 0; i < 16; i++)
        if (bits & 1 << i)
        {
            unsigned int upperBits = bits & ~(1 << i);
            *mask = upperBits << 16 | upperBits;
            return;
        }
}

// Mixes the box half and half with a color of the palette, two pixels of 16 bits at a time. Nothing
// calls it.
// FUNCTION: SPEL 0x0042db50
void DrawTranslucentBox(int focus, int left, int top, int right, int bottom, int color)
{
    if (!g_isPaletteMode && g_textureCopy && focus != SCREEN_BUFFER)
    {
        CopyScreen(focus, SCREEN_BUFFER, left, top, right, bottom, 0);
        int pitch;
        unsigned int* pixels = (unsigned int*)LockSurface(g_bufferScreen, &pitch);
        pitch >>= 2;
        int width = right - left + 1;
        int height = bottom - top + 1;
        int offset = pitch * top + left / 2;
        if (!g_areBoxMasksSet)
        {
            SetBlendMask(&g_boxRedMask, g_redMask);
            SetBlendMask(&g_boxGreenMask, g_greenMask);
            SetBlendMask(&g_boxBlueMask, g_blueMask);
            g_areBoxMasksSet = 1;
        }
        unsigned int doubled = ConvertColor(color & 0xff, 8);
        doubled = (doubled << 16) + doubled;
        unsigned int red = g_boxRedMask & doubled;
        unsigned int green = g_boxGreenMask & doubled;
        unsigned int blue = g_boxBlueMask & doubled;
        width >>= 1;
        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
                pixels[offset + x] = (((pixels[offset + x] & g_boxBlueMask) + blue) |
                                      ((pixels[offset + x] & g_boxGreenMask) + green) |
                                      ((pixels[offset + x] & g_boxRedMask) + red)) >> 1;
            offset += pitch;
        }
        UnlockSurface(g_bufferScreen, pixels);
        CopyScreen(SCREEN_BUFFER, focus, left, top, right, bottom, 0);
    }
}

// Mixes the picture half and half with what is on the screen. Nothing calls it.
// FUNCTION: SPEL 0x0042dd10
void DrawTranslucentItem(int focus, int item, int frame, int isCentered, int x, int y)
{
    if (!g_isPaletteMode && g_textureCopy && focus != SCREEN_BUFFER)
    {
        if (item < 0 || item > OVERLAY_ITEM_COUNT)
            FatalError("(draw_2d_translucent_item) illegal info index");
        int animation = g_overlayItems[!g_isPaletteMode][item].m_animation;
        RECT rect;
        rect.left = g_overlayItems[!g_isPaletteMode][item].m_x + x;
        rect.top = g_overlayItems[!g_isPaletteMode][item].m_y + y;
        if (frame >= g_animations[animation].m_frameCount)
            FatalError("(draw_2d_translucent_item) Frame(%d) is not in the anim (%d)", frame, animation);
        int image = g_animations[animation].m_frames[frame].m_image;
        int width = g_images[image].m_width;
        int height = g_images[image].m_height;
        if (isCentered)
        {
            rect.left -= width >> 1;
            rect.top -= height >> 1;
        }
        rect.right = rect.left + width;
        rect.bottom = rect.top + height;
        if (rect.left < 0)
            rect.left = 0;
        if (rect.top < 0)
            rect.top = 0;
        if (rect.right >= g_screenWidth)
            rect.right = g_screenWidth;
        if (rect.bottom >= g_screenHeight)
            rect.bottom = g_screenHeight;
        width = rect.right - rect.left;
        height = rect.bottom - rect.top;
        if (width < 0 || height < 0)
            return;
        CopyScreen(focus, SCREEN_BUFFER, rect.left, rect.top, rect.right, rect.bottom, 0);
        int pitch, imagePitch;
        unsigned int* pixels = (unsigned int*)LockSurface(g_bufferScreen, &pitch);
        pitch >>= 2;
        int offset = pitch * rect.top + rect.left / 2;
        unsigned int* imagePixels = (unsigned int*)LockSurface(g_images[image].m_surface, &imagePitch);
        imagePitch >>= 2;
        int imageOffset = 0;
        if (!g_areItemMasksSet)
        {
            SetBlendMask(&g_itemRedMask, g_redMask);
            SetBlendMask(&g_itemGreenMask, g_greenMask);
            SetBlendMask(&g_itemBlueMask, g_blueMask);
            g_areItemMasksSet = 1;
        }
        width >>= 1;
        for (int row = 0; row < height; row++)
        {
            for (int column = 0; column < width; column++)
            {
                unsigned int imagePixel = imagePixels[imageOffset + column];
                unsigned int pixel = pixels[offset + column];
                pixels[offset + column] = (((g_itemBlueMask & pixel) + (g_itemBlueMask & imagePixel)) |
                                           ((g_itemGreenMask & pixel) + (g_itemGreenMask & imagePixel)) |
                                           ((g_itemRedMask & pixel) + (g_itemRedMask & imagePixel))) >> 1;
            }
            offset += pitch;
            imageOffset += imagePitch;
        }
        UnlockSurface(g_bufferScreen, pixels);
        UnlockSurface(g_images[image].m_surface, imagePixels);
        CopyScreen(SCREEN_BUFFER, focus, rect.left, rect.top, rect.right, rect.bottom, 0);
    }
}
