/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 2026      by Jan Zahurancik / AmiKit

 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 MagicMenu project:  https://github.com/AmiKit/MagicMenu

***************************************************************************/

/*
** The built-in preferences banner.
**
** src/bannerdata.c holds the image chunky - one byte per pixel - because
** that is what packs: in the release archive the chunky bytes come to about
** 44 KB and the same image as eight bitplanes to about 74 KB. Dithering
** leaves neighbouring pixels uncorrelated, which a bitplane cannot hide.
** The price is this file: one chunky-to-planar pass when the window opens,
** on a screen that by then is known to be 256 colours or deeper.
**
** ChunkyToPlanar is kept free of Amiga types on purpose - tools/bannertest.c
** compiles this same file on the build host and checks its output against
** planar data computed independently in Python. See "make bannertest".
*/

#ifndef BANNER_HOST_TEST

#ifndef _SYSTEM_HEADERS_H
#include "system_headers.h"
#endif	/* _SYSTEM_HEADERS_H */

#include "bannerdata.h"
#include "banner.h"

/* edit.c owns these; they predate this file and are V36-safe, which
   AllocBitMap() would not be. */
extern struct BitMap *CreateBitMap(LONG Depth, LONG Width, LONG Height);
extern VOID DeleteBitMap(struct BitMap *BitMap, LONG Width, LONG Height);

#endif	/* BANNER_HOST_TEST */

/******************************************************************************/

/*
** Scatter width*height chunky bytes across `depth` bitplanes.
**
** planes[p] is a plane of bytesPerRow*height bytes which the caller has
** already cleared - this only ever sets bits. Bit 7 of the first byte is
** the leftmost pixel, which is how a struct BitMap is laid out; the bits
** past `width` in the last byte of a row are left untouched.
**
** A chunky value with bits above `depth` loses them rather than wrapping:
** a pixel that does not fit the bitmap it is going into is a caller error,
** and drawing it as some other colour would hide that.
*/
void
ChunkyToPlanar(const unsigned char *chunky, long width, long height,
	unsigned char **planes, long bytesPerRow, long depth)
{
	long y;

	for(y = 0 ; y < height ; y++)
	{
		const unsigned char *row = chunky + y * width;
		long rowbase = y * bytesPerRow;
		long x;

		for(x = 0 ; x < width ; x++)
		{
			unsigned char v = row[x];
			long byte;
			unsigned char bit;
			long p;

			/* Index 0 sets nothing in any plane, and the planes
			   arrive cleared. A banner is mostly background, so
			   this test earns its keep. */
			if(v == 0)
				continue;

			byte = rowbase + (x >> 3);
			bit = (unsigned char)(0x80 >> (x & 7));

			for(p = 0 ; p < depth ; p++)
			{
				if(v & (1 << p))
					planes[p][byte] |= bit;
			}
		}
	}
}

/******************************************************************************/

#ifndef BANNER_HOST_TEST

/*
** Build the bitmap MUI's Bitmap class displays. The caller owns it and hands
** it back to FreeBannerBitMap() after the MUI object has been disposed of:
** Bitmap.mui remaps into a copy of its own, but it reads this one for as
** long as the object lives.
*/
struct BitMap *
BuildBannerBitMap(VOID)
{
	struct BitMap *BitMap;

	if((BitMap = CreateBitMap(BANNER_DEPTH, BANNER_WIDTH, BANNER_HEIGHT)))
	{
		LONG plane;
		LONG bytes = (LONG)BitMap->BytesPerRow * BitMap->Rows;

		/* AllocRaster() does not clear, and ChunkyToPlanar only sets
		   bits - so every plane has to start empty or the banner
		   comes out of whatever was left in chip RAM. */
		for(plane = 0 ; plane < BANNER_DEPTH ; plane++)
			memset(BitMap->Planes[plane], 0, bytes);

		ChunkyToPlanar(BannerChunky, BANNER_WIDTH, BANNER_HEIGHT,
			(unsigned char **)BitMap->Planes, BitMap->BytesPerRow,
			BANNER_DEPTH);
	}

	return(BitMap);
}

VOID
FreeBannerBitMap(struct BitMap *BitMap)
{
	if(BitMap)
		DeleteBitMap(BitMap, BANNER_WIDTH, BANNER_HEIGHT);
}

#endif	/* BANNER_HOST_TEST */
