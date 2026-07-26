/*
** MagicMenu - The Intuition Menus Enhancer
**
** The built-in preferences banner. See the copyright header in banner.c.
*/

#ifndef BANNER_H
#define BANNER_H

/* Free of Amiga types so tools/bannertest.c can compile banner.c on the
   build host and check it against an independent implementation. */
void ChunkyToPlanar(const unsigned char *chunky, long width, long height,
	unsigned char **planes, long bytesPerRow, long depth);

struct BitMap *BuildBannerBitMap(VOID);
VOID FreeBannerBitMap(struct BitMap *BitMap);

#endif /* BANNER_H */
