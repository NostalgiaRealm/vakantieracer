// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 NostalgiaRealm
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_PICTURE_H
#define PORT_PICTURE_H

// What the page can set and ask of renderer.cpp.

struct PictureSize
{
    float m_scaleX, m_scaleY;      // pixels that are drawn for one of the game's
    int m_pageWidth, m_pageHeight; // of the canvas
    int m_samples;                 // of MSAA: 0, 2, 4 or 8
};
void PortSetPicture(const PictureSize& size);
int PortGetMostSamples();
int PortGetLargestPicture();

struct PictureCounts
{
    int m_shown, m_draws, m_corners, m_textures, m_reads, m_writes;
};
PictureCounts PortTakeCounts(); // since the last time

#endif
