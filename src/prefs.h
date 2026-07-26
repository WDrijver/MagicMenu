/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 1993-1997 by Martin Korndörfer
 Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
 Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
 Copyright (C) 2009      by MagicMenu Open Source Team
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

/* Magic Menu Prefs Header */

typedef unsigned char BOOLEAN;

struct RGBSet
{
  ULONG R, G, B;
};

struct MMPrefs
{
  ULONG mmp_Magic;
  LONG mmp_Version;

  UBYTE mmp_MenuType;

  BOOLEAN mmp_Enabled;
  BOOLEAN mmp_MarkSub;
  BOOLEAN mmp_DblBorder;
  BOOLEAN mmp_NonBlocking;
  BOOLEAN mmp_KCEnabled;
  BOOLEAN mmp_KCGoTop;
  BOOLEAN mmp_KCRAltRCommand;
  BOOLEAN mmp_PUCenter;
  BOOLEAN mmp_PreferScreenColours;
  BOOLEAN mmp_Delayed;
  BOOLEAN mmp_DrawFrames;
  BOOLEAN mmp_CastShadows;

  UBYTE mmp_PDMode;
  UBYTE mmp_PDLook;

  UBYTE mmp_PUMode;
  UBYTE mmp_PULook;

  char mmp_KCKeyStr[200];

  WORD mmp_Precision;

  struct RGBSet mmp_LightEdge;
  struct RGBSet mmp_DarkEdge;
  struct RGBSet mmp_Background;
  struct RGBSet mmp_TextCol;
  struct RGBSet mmp_HiCol;
  struct RGBSet mmp_FillCol;

  BOOLEAN mmp_Transparency;
  /* Dead since 3.0: it only decided whether a disabled entry lit up
     under the pointer, in the multicolour look alone. The field stays
     because everything after it in this struct would otherwise move. */
  BOOLEAN mmp_HighlightDisabled;
  UBYTE mmp_SeparatorBarStyle;
  BOOLEAN mmp_VerifyPatches;
  BOOLEAN mmp_FixPatches;
  
  char mmp_BackFill[256];
  
  BOOLEAN mmp_PDTransparent;
  BOOLEAN mmp_TransHighlight;
  BOOLEAN mmp_TransBackfill;

  /* Shadow customisation (3.0). APPENDED deliberately - the six editable
     pens above are indexed as a contiguous array by the editor, and
     MMPREFS_VERSION must NOT be bumped because RestoreData rejects any
     config file older than the requested version (storage.c), which would
     throw away every existing user configuration. Missing (old config) or
     garbage (an old MagicMenuPrefs talking to a new commodity over
     MMPORT, whose struct is shorter) values are handled by clamping at
     the point of use - see ShadowDistance()/ShadowIntensity(). The one
     exception is mmp_ShadowCol: no clamp is meaningful for a colour, so
     it relies on never receiving garbage in the first place, which is
     what the MMPORT length guard (MMPREFS_SIZE_2X) is for. */
  UBYTE mmp_ShadowDistance;   /* 1..MMP_SHADOW_DIST_MAX px */
  UBYTE mmp_ShadowIntensity;  /* 1..100 %, truecolour screens only */
  struct RGBSet mmp_ShadowCol;  /* palette screens only */

  /* How long the pointer must hold still before a delayed menu unfolds,
     in units of MMP_DELAY_UNIT_MS. One value per menu mode: a pull-down
     bar is swept horizontally and a pop-up strip vertically, so the same
     number does not feel the same in both. MMP_DELAY_OFF disables the
     delay for that mode; 0 means the field was never written, and the
     pre-3.0 mmp_Delayed switch decides instead. Appended and clamped at
     the point of use for the same reasons as the shadow fields above. */
  UBYTE mmp_PDOpenDelay;      /* 1..MMP_DELAY_MAX */
  UBYTE mmp_PUOpenDelay;      /* 1..MMP_DELAY_MAX */

  /* Per-menu-type settings (3.0). Each pair splits one of the old
     global switches. The encoding leaves old configurations intact
     without bumping MMPREFS_VERSION: MMP_SPLIT_UNSET means the field
     was never written and the old global field decides, otherwise
     MMP_SPLIT_OFF/MMP_SPLIT_ON (for the separator style: Indented/
     Full width). The old fields keep being written by the editor so
     the frozen GT editor and older commodities still see something
     sensible. */
  UBYTE mmp_PDCenterBox,      mmp_PUCenterBox;
  UBYTE mmp_PDSeparatorStyle, mmp_PUSeparatorStyle;
  UBYTE mmp_PDMarkSub,        mmp_PUMarkSub;
  UBYTE mmp_PDDblBorder,      mmp_PUDblBorder;
  UBYTE mmp_PDDrawFrames,     mmp_PUDrawFrames;
  UBYTE mmp_PDCastShadows,    mmp_PUCastShadows;

  /* The shadow geometry, per menu type. Unlike the switches above these
     are values, not tri-states, so 0 is the "never written" marker and
     anything in range is the setting; an unwritten field falls back to
     the pre-3.0 global mmp_ShadowDistance / mmp_ShadowIntensity, and
     that in turn to the default. Same shape as the delays. */
  UBYTE mmp_PDShadowDist,     mmp_PUShadowDist;
  UBYTE mmp_PDShadowInt,      mmp_PUShadowInt;

  /* What a menu is filled with, per type - one of MMP_BG_*. This
     replaces mmp_Transparency, mmp_PDTransparent and mmp_TransBackfill,
     which between them were three booleans encoding these same four
     states, with most combinations unreachable or inert. 0 means the
     field was never written and the three old ones decide instead; the
     old fields are still written for a 2.x commodity. */
  UBYTE mmp_PDBackground,     mmp_PUBackground;
  UBYTE mmp_PDSelColour,      mmp_PUSelColour;
};

/* Menu background, per type. The renderer (misc.c CreateBackgroundCover)
   has exactly these four outcomes. */
#define MMP_BG_UNSET      0
#define MMP_BG_COLOUR     1	/* flat menu colour, no cover at all       */
#define MMP_BG_SEE        2	/* blurred screen, tinted with Background  */
#define MMP_BG_IMAGE      3	/* the backdrop image, tiled and opaque    */
#define MMP_BG_SEEIMAGE   4	/* blurred screen, tinted with the image   */

/* Bounds and defaults for the shadow settings. The distance default keeps
   the shipped look (SHADOW_SIZE), the intensity default is the hardcoded
   256/4 the original darkened by, expressed in percent. */
#define MMP_SHADOW_DIST_MIN     1
#define MMP_SHADOW_DIST_MAX     10
#define MMP_SHADOW_DIST_DEFAULT 2
#define MMP_SHADOW_INT_MIN      1
#define MMP_SHADOW_INT_MAX      100
#define MMP_SHADOW_INT_DEFAULT  25

/* Opening delay. The unit is what the pointer-settling test can actually
   resolve: it runs on input.device's IECLASS_TIMER events, so a setting
   finer than one of those events would not be observable. The default is
   the shortest step, which reproduces the original behaviour of firing on
   the first quiet tick. */
#define MMP_DELAY_UNIT_MS       100
#define MMP_DELAY_MIN           1
#define MMP_DELAY_MAX           10
#define MMP_DELAY_DEFAULT       1
#define MMP_DELAY_OFF           255

/* Encoding of the split per-menu-type switches above. */
#define MMP_SPLIT_UNSET         0
#define MMP_SPLIT_OFF           1
#define MMP_SPLIT_ON            2

enum
{
  MT_PULLDOWN,
  MT_POPUP,
  MT_AUTO
};

enum
{
  LOOK_2D,
  LOOK_3D,
  LOOK_MC
};

enum
{
  MODE_STD,
  MODE_STICKY,
  MODE_SELECT,
  MODE_KEYBOARD
};

#define CONFIG_NAME "MagicMenu.config"
#define PATHENV "MagicMenuPath"

/* MMPORT protocol note: on MMC_GETCONFIG and MMC_NEWCONFIG, Arg2 carries
   sizeof(struct MMPrefs) as the sender knows it. A sender older than 3.0
   leaves it 0 (InitMMMessage clears the message), which the receiver reads
   as MMPREFS_SIZE_2X - the struct as it stood through 2.35, ending after
   mmp_TransBackfill. Without this the receiver copied its own, larger,
   sizeof from the peer's shorter struct. */
struct MMMessage
{
  struct Message Message;

  ULONG Class;

  ULONG Arg1;
  ULONG Arg2;
  ULONG Arg3;

  APTR Ptr1;
  APTR Ptr2;
  APTR Ptr3;
};

enum
{
  MMC_VOID,
  MMC_NEWCONFIG,
  MMC_REMOVE,
  MMC_GETCONFIG,
  MMC_ENABLE
};

#define MMPORT_NAME "MagicMenu"

#define MMPREFS_MAGIC 20041970
#define MMPREFS_VERSION 2

/* Size of struct MMPrefs through MagicMenu 2.35, expressed as the offset
   of the first field appended after it - which is precisely where the old
   struct ended. Used to bound a copy from an MMPORT peer that does not
   announce its size. Keep mmp_ShadowDistance the first appended field, or
   move this with it. */
#define MMPREFS_SIZE_2X ((ULONG)&(((struct MMPrefs *)0)->mmp_ShadowDistance))
