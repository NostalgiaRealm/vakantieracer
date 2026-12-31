// Pictures in PCX files. Defined in Rcpcx.cpp of Davilex's dxdraw library; the names are ours.
#ifndef RCPCX_H
#define RCPCX_H

#include <stdio.h>

struct IDirectDrawSurface;

// The start of a PCX file.
struct PictureHeader
{
    char m_id; // 10
    char m_version;
    char m_encoding;
    char m_bitsPerPixel;
    short m_left;
    short m_top;
    short m_right;
    short m_bottom;
    short m_horizontalDpi;
    short m_verticalDpi;
    char m_colors[0x30];
    char m_reserved;
    char m_planeCount;
    short m_bytesPerLine;
    char m_unk0x44[0x80 - 0x44];
};

// What DrawPicture does. The palette is only shown when it is read as well.
enum PictureFlags
{
    PICTURE_PIXELS = 1,
    PICTURE_PALETTE = 2,
    PICTURE_SHOW_PALETTE = 4
};

int GetPictureSize(const char* name, int* width, int* height);              // 0x00494460
int DrawPicture(int screen, const char* name, int flags);                   // 0x004944e0
IDirectDrawSurface* LoadPicture(const char* name, int* width, int* height); // 0x004948f0
int WritePicturePixels(FILE* file, unsigned char* pixels, int width, int height, int pitch); // 0x004952b0

#endif
