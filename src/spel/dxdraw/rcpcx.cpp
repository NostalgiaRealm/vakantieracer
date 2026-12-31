// Pictures in PCX files. Original file: C:\libraries\dxdraw\Rcpcx.cpp. The names are ours.
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <ddraw.h>

#include "initlib.h"
#include "pal.h"
#include "pformat.h"
#include "rcpcx.h"
#include "surface.h"

#define SOURCE "C:\\libraries\\dxdraw\\Rcpcx.cpp"

const int ERROR_FILE_OPEN = 1000;
const int ERROR_FILE_READ = 1001;

int SeekFile(FILE* file, int offset, int origin); // 0x00493470
FILE* OpenFileForReading(const char* name);        // 0x004935d0
void CloseFile(FILE* file);                        // 0x00493740
void ReadPixelFormat();                            // 0x004972c0
void SetColorParts(DDPIXELFORMAT format);          // 0x00497410

// The number of the color in a picture that is not drawn. That is a guess: ReadPalette keeps the other colors
// different from it.
// GLOBAL: SPEL 0x0050c200
int g_pictureTransparentIndex = 254;

// GLOBAL: SPEL 0x0050c204
int g_changeSameColors = 1;

// The parts of that color on the screen.
// GLOBAL: SPEL 0x00590748
int g_transparentRed = 0;

// GLOBAL: SPEL 0x0059074c
int g_transparentGreen = 0;

// GLOBAL: SPEL 0x00590750
int g_transparentBlue = 0;

// Reads the palette at the end of a PCX file.
// FUNCTION: SPEL 0x00494210
int LoadPalette(const char* path, int isShown)
{
    unsigned char colors[PALETTE_SIZE * 3];
    FILE* file = OpenFileForReading(path);
    if (!file)
        return ERROR_FILE_OPEN;
    SeekFile(file, -PALETTE_SIZE * 3, SEEK_END);
    fread(colors, PALETTE_SIZE * 3, 1, file);
    if (ferror(file))
        FatalError(" %s(%d) : error reading\n", SOURCE, 265);
    for (int i = 0; i < PALETTE_SIZE; i++)
    {
        g_palette[i].peRed = colors[i * 3];
        g_palette[i].peGreen = colors[i * 3 + 1];
        g_palette[i].peBlue = colors[i * 3 + 2];
    }
    if (isShown)
        SetPaletteColors(g_palette, 0, PALETTE_SIZE);
    CloseFile(file);
    return 0;
}

// Does the same for a file that is open, and gives the caller the colors as well. The transparent color becomes the
// one of the screen, and another color that is equal to it gets a little more red.
// FUNCTION: SPEL 0x004942f0
int ReadPalette(FILE* file, unsigned char* colors)
{
    int red;
    int green;
    int blue;
    int i;
    SeekFile(file, -PALETTE_SIZE * 3, SEEK_END);
    fread(colors, PALETTE_SIZE * 3, 1, file);
    if (ferror(file))
        FatalError(" %s(%d) : error reading\n", SOURCE, 292);
    for (i = 0; i < PALETTE_SIZE; i++)
    {
        g_palette[i].peRed = colors[i * 3];
        g_palette[i].peGreen = colors[i * 3 + 1];
        g_palette[i].peBlue = colors[i * 3 + 2];
        if (i == g_pictureTransparentIndex)
        {
            colors[i * 3] = g_transparentRed;
            g_palette[i].peRed = g_transparentRed;
            colors[i * 3 + 1] = g_transparentGreen;
            g_palette[i].peGreen = g_transparentGreen;
            colors[i * 3 + 2] = g_transparentBlue;
            g_palette[i].peBlue = g_transparentBlue;
            red = g_palette[i].peRed;
            green = g_palette[i].peGreen;
            blue = g_palette[i].peBlue;
        }
    }
    if (g_changeSameColors)
    {
        for (i = 0; i < PALETTE_SIZE; i++)
        {
            if (i != g_pictureTransparentIndex && red == g_palette[i].peRed && green == g_palette[i].peGreen &&
                blue == g_palette[i].peBlue)
            {
                g_palette[i].peRed = g_transparentRed + 1;
                colors[i * 3] = g_transparentRed + 1;
            }
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x00494460
int GetPictureSize(const char* name, int* width, int* height)
{
    PictureHeader header;
    FILE* file = OpenFileForReading(name);
    if (!file)
        return ERROR_FILE_OPEN;
    fread(&header, sizeof(header), 1, file);
    *height = header.m_bottom - header.m_top + 1;
    *width = header.m_right - header.m_left + 1;
    CloseFile(file);
    return 0;
}

// A pixel of a screen of 24 bits.
#pragma pack(push, 1)
struct Pixel24
{
    WORD m_low;
    BYTE m_high;
};
#pragma pack(pop)

// A color once, and as often as its count says, for screens of 16 and of 24 bits.
#define WRITE_PIXEL(type, pixel)                                                                                       \
    color = ConvertColor(value, 8);                                                                                    \
    ((type*)pixels)[x++] = pixel;

#define WRITE_PIXELS(type, pixel)                                                                                      \
    color = ConvertColor(value, 8);                                                                                    \
    for (int i = 0; i < count; i++)                                                                                    \
        ((type*)pixels)[x++] = pixel;

// Reads the rows of a picture. A byte with both high bits is a count, and the color follows it.
#define READ_ROWS(lock, unlock, writeSame, writeOne)                                                                   \
    {                                                                                                                  \
        pixels = (BYTE*)lock;                                                                                          \
        for (int y = 0; y < rowCount; y++)                                                                             \
        {                                                                                                              \
            int x = 0;                                                                                                 \
            do                                                                                                         \
            {                                                                                                          \
                BYTE value = fgetc(file);                                                                              \
                if ((value & 0xc0) == 0xc0)                                                                            \
                {                                                                                                      \
                    int count = value & 0x3f;                                                                          \
                    value = fgetc(file);                                                                               \
                    writeSame                                                                                          \
                }                                                                                                      \
                else                                                                                                   \
                {                                                                                                      \
                    writeOne                                                                                           \
                }                                                                                                      \
            } while (x < bytesPerLine);                                                                                \
            pixels += pitch;                                                                                           \
        }                                                                                                              \
        unlock;                                                                                                        \
    }

// The lines in the messages of LoadPicture and LoadPcx leave no room for this part, so the original probably has
// a macro here too.
#define READ_PIXELS(lock, unlock)                                                                                      \
    switch (g_pixelFormat)                                                                                             \
    {                                                                                                                  \
    case PIXEL_FORMAT_NONE:                                                                                            \
        READ_ROWS(lock, unlock, memset(&pixels[x], value, count); x += count;, pixels[x++] = value;)                   \
        break;                                                                                                         \
    case PIXEL_FORMAT_16:                                                                                              \
        READ_ROWS(lock, unlock, WRITE_PIXELS(WORD, color), WRITE_PIXEL(WORD, color))                                   \
        break;                                                                                                         \
    case PIXEL_FORMAT_24:                                                                                              \
        READ_ROWS(lock, unlock, WRITE_PIXELS(Pixel24, *(Pixel24*)&color), WRITE_PIXEL(Pixel24, *(Pixel24*)&color))     \
        break;                                                                                                         \
    }

// Draws a picture on one of the screens, at the left top.
// FUNCTION: SPEL 0x004944e0
int DrawPicture(int screen, const char* name, int flags)
{
    PictureHeader header;
    unsigned char colors[PALETTE_SIZE * 3];
    FILE* file = OpenFileForReading(name);
    if (!file)
        return ERROR_FILE_OPEN;
    if (flags & PICTURE_PALETTE)
        ReadPalette(file, colors);
    SeekFile(file, 0, SEEK_SET);
    fread(&header, sizeof(header), 1, file);
    if (ferror(file))
    {
        fclose(file);
        return ERROR_FILE_READ;
    }
    if ((flags & PICTURE_PIXELS) && header.m_id == 10 && header.m_version == 5)
    {
        int height = header.m_bottom - header.m_top + 1;
        int width = header.m_right - header.m_left + 1;
        if (height > g_screenHeight)
            height = g_screenHeight;
        Log("bpl %d, width %d\n", header.m_bytesPerLine, width);
        int bytesPerLine = header.m_bytesPerLine;
        int rowCount = height;
        if (height >= g_screenHeight)
            rowCount = g_screenHeight;
        IDirectDrawSurface* surface;
        int pitch;
        BYTE* pixels;
        int color;
        switch (screen)
        {
        case SCREEN_FRONT:
            pitch = g_frontPitch;
            surface = g_frontSurface;
            break;
        case SCREEN_BACK:
            pitch = g_backPitch;
            surface = g_backSurface;
            break;
        case SCREEN_BUFFER:
            pitch = g_bufferPitch;
            surface = g_bufferScreen;
            break;
        default:
            FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 167, screen);
            break;
        }
        RestoreSurface(surface);
        READ_PIXELS(LockScreen(screen), UnlockScreen(screen, pixels))
    }
    if ((flags & (PICTURE_PALETTE | PICTURE_SHOW_PALETTE)) == (PICTURE_PALETTE | PICTURE_SHOW_PALETTE))
        SetPaletteColors(g_palette, 0, PALETTE_SIZE);
    CloseFile(file);
    return 0;
}

// A file that is no PCX file gives a surface that was never set: a bug of the original.
// FUNCTION: SPEL 0x004948f0
IDirectDrawSurface* LoadPicture(const char* name, int* width, int* height)
{
    PictureHeader header;
    unsigned char colors[PALETTE_SIZE * 3];
    IDirectDrawSurface* surface;
    FILE* file = OpenFileForReading(name);
    if (!file)
        return 0;
    if (g_pixelFormat != PIXEL_FORMAT_NONE)
        ReadPalette(file, colors);
    SeekFile(file, 0, SEEK_SET);
    fread(&header, sizeof(header), 1, file);
    Log(" %s(%d)  : header read]\n", SOURCE, 607);
    if (ferror(file))
    {
        CloseFile(file);
        return 0;
    }
    Log(" %s(%d)  : no error header read]\n", SOURCE, 613);
    if (header.m_id == 10 && header.m_version == 5)
    {
        *width = header.m_right - header.m_left + 1;
        *height = header.m_bottom - header.m_top + 1;
        Log("creating surface %d,%d\n", *width, *height);
        surface = CreateSurface(*width, *height);
        Log("creation succesfull\n");
        int rowCount = *height;
        int bytesPerLine = header.m_bytesPerLine;
        int pitch;
        BYTE* pixels;
        int color;
        RestoreSurface(surface);
        READ_PIXELS(LockSurface(surface, &pitch), UnlockSurface(surface, pixels))
    }
    Log(" %s(%d)  : closing\n", SOURCE, 624, *width, *height);
    CloseFile(file);
    return surface;
}

// The same, for the kind of memory and the format that the caller asks.
// FUNCTION: SPEL 0x00494cf0
IDirectDrawSurface* LoadPcx(const char* name, int* width, int* height, int capabilities, DDPIXELFORMAT* format)
{
    PictureHeader header;
    unsigned char colors[PALETTE_SIZE * 3];
    IDirectDrawSurface* surface;
    SetColorParts(*format);
    FILE* file = OpenFileForReading(name);
    if (!file)
        return 0;
    if (g_pixelFormat != PIXEL_FORMAT_NONE)
        ReadPalette(file, colors);
    SeekFile(file, 0, SEEK_SET);
    fread(&header, sizeof(header), 1, file);
    Log(" %s(%d)  : header read]\n", SOURCE, 689);
    if (ferror(file))
    {
        CloseFile(file);
        return 0;
    }
    Log(" %s(%d)  : no error header read]\n", SOURCE, 695);
    if (header.m_id == 10 && header.m_version == 5)
    {
        *width = header.m_right - header.m_left + 1;
        *height = header.m_bottom - header.m_top + 1;
        Log("creating surface %d,%d\n", *width, *height);
        surface = CreateSurface(*width, *height, capabilities, format);
        Log("creation succesfull\n");
        int rowCount = *height;
        int bytesPerLine = header.m_bytesPerLine;
        int pitch;
        BYTE* pixels;
        int color;
        RestoreSurface(surface);
        READ_PIXELS(LockSurface(surface, &pitch), UnlockSurface(surface, pixels))
    }
    Log(" %s(%d)  : closing\n", SOURCE, 706);
    CloseFile(file);
    ReadPixelFormat();
    return surface;
}

// FUNCTION: SPEL 0x00495110
int GetPicturePixel(unsigned char* pixels, int x, int y, int pitch)
{
    return pixels[y * pitch + x];
}

// How many pixels after this one have the same color, but 1 when there are none. So a run of equal pixels is
// written in two parts. A PCX file can say this of 63 pixels at most. The width is used for the pitch here.
// FUNCTION: SPEL 0x00495130
int CountSamePixels(unsigned char* pixels, int x, int y, int left, int width)
{
    int count = 0;
    if (x < width)
        while (GetPicturePixel(pixels, x + count, y, width) == GetPicturePixel(pixels, x + count + 1, y, width) &&
               count < left && count < 63)
            count++;
    if (!count)
        return 1;
    return count;
}

// Only a color of 192 or more is written with its count; the others are always written one by one.
// FUNCTION: SPEL 0x004951d0
int WritePictureRow(FILE* file, unsigned char* pixels, int y, int width, int pitch)
{
    unsigned char pixel;
    unsigned char code;
    unsigned int x = 0;
    Log("%s[%d]\n", SOURCE, 990);
    Log("y = %d , xsize = %d , pitch = %d\n", y, width, pitch);
    do
    {
        pixel = pixels[y * pitch + x];
        if ((pixel & 0xc0) == 0xc0)
        {
            int count = CountSamePixels(pixels, x, y, width - x, width);
            code = count | 0xc0;
            fwrite(&code, 1, 1, file);
            fwrite(&pixel, 1, 1, file);
            x += count;
        }
        else
        {
            fwrite(&pixel, 1, 1, file);
            x++;
        }
    } while (x < width);
    Log("%s[%d]\n", SOURCE, 1006);
    return x;
}

// FUNCTION: SPEL 0x004952b0
int WritePicturePixels(FILE* file, unsigned char* pixels, int width, int height, int pitch)
{
    Log("%s[%d]\n", SOURCE, 1015);
    for (int y = 0; y < height; y++)
    {
        Log("%s[%d]\n", SOURCE, 1017);
        WritePictureRow(file, pixels, y, width, pitch);
    }
    Log("%s[%d]\n", SOURCE, 1020);
    return 0;
}
