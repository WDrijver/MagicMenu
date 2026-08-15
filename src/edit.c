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

//#define DEMO_MENU

/******************************************************************************/

#ifndef _SYSTEM_HEADERS_H
#include "system_headers.h"
#endif	/* _SYSTEM_HEADERS_H */

#include <libraries/amigaguide.h>

#include <proto/amigaguide.h>

/******************************************************************************/

#include "MagicMenuPrefs_rev.h"

STRPTR VersTag = VERSTAG;

/******************************************************************************/

#define CATCOMP_ARRAY

#include "locale/magicmenu.h"

/******************************************************************************/

#ifdef __STORMGCC__
long __stacksize = 16000;
#else
long __stack = 16000;
#endif

/******************************************************************************/

#ifndef _STORAGE_H
#include "storage.h"
#endif	/* _STORAGE_H */

#ifndef min
#define min(a,b)	((a)>(b)?(b):(a))
#endif

/******************************************************************************/

#include "prefs.h"
#include "prefsgui.h"

struct MMPrefs DefaultPrefs =
{
	MMPREFS_MAGIC,				/* Magic */
	MMPREFS_VERSION,			/* Version */
	MT_AUTO,				/* MenuType */
	TRUE,					/* Enabled */
	TRUE,					/* MarkSub */
	FALSE,					/* DblBorder */
	TRUE,					/* NonBlocking */
	TRUE,					/* KCEnabled */
	TRUE,					/* KCGoTop */
	TRUE,					/* KCRAltRCommand */
	TRUE,					/* PUCenter */
	FALSE,					/* PreferScreenColours */
	FALSE,					/* Delayed */
	TRUE,					/* DrawFrame */
	TRUE,					/* CastShadows */

	MODE_STD,				/* PDMode */
	LOOK_MC,				/* PDLook */
	MODE_STD,				/* PUMode */
	LOOK_MC,				/* PULook */

	"ramiga space",				/* KCKeyStr */

	PRECISION_GUI,				/* Precision */

	0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,	/* LightEdge */
	0x00000000, 0x00000000, 0x00000000,	/* DarkEdge */
	0x95959595, 0x95959595, 0x95959595,	/* Background */
	0x00000000, 0x00000000, 0x00000000,	/* TextCol */
	0x00000000, 0x00000000, 0x00000000,	/* HiCol */
	0x3B3B3B3B, 0x67676767, 0xa3a3a3a3,	/* FillCol */

	FALSE,					/* Transparency */
	FALSE,					/* HighlightDisabled */
	0,					/* SeparatorBarStyle */
	FALSE,					/* VerifyPatches */
	FALSE,					/* FixPatches */
	"",
	TRUE,
	FALSE,
	FALSE
};

struct MMPrefs CurrentPrefs;
struct MMPrefs InitialPrefs;

struct MMPrefs TestPrefs;
BOOL TestPrefsValid;

/******************************************************************************/

UBYTE MagicColours[8][3] =
{
	0x95,0x95,0x95,
	0x00,0x00,0x00,
	0xFF,0xFF,0xFF,
	0x3B,0x67,0xA2,
	0x7B,0x7B,0x7B,
	0xAF,0xAF,0xAF,
	0xAA,0x90,0x7C,
	0xFF,0xA9,0x97
};

/******************************************************************************/

/* DUPLICATED TABLE: main.c keeps its own copy - see the note there. */
struct StorageItem PrefsStorage[] =
{
	DECLARE_ITEM(MMPrefs,mmp_MenuType,		SIT_UBYTE,	"MenuType"),
	DECLARE_ITEM(MMPrefs,mmp_Enabled,		SIT_BOOLEAN,	"Enabled"),
	DECLARE_ITEM(MMPrefs,mmp_MarkSub,		SIT_BOOLEAN,	"MarkSub"),
	DECLARE_ITEM(MMPrefs,mmp_DblBorder,		SIT_BOOLEAN,	"DblBorder"),
	DECLARE_ITEM(MMPrefs,mmp_NonBlocking,		SIT_BOOLEAN,	"NonBlocking"),
	DECLARE_ITEM(MMPrefs,mmp_KCEnabled,		SIT_BOOLEAN,	"KCEnabled"),
	DECLARE_ITEM(MMPrefs,mmp_KCGoTop,		SIT_BOOLEAN,	"KCGoTop"),
	DECLARE_ITEM(MMPrefs,mmp_KCRAltRCommand,	SIT_BOOLEAN,	"KCAltRCommand"),
	DECLARE_ITEM(MMPrefs,mmp_PUCenter,		SIT_BOOLEAN,	"KCPUCenter"),
	DECLARE_ITEM(MMPrefs,mmp_PreferScreenColours,	SIT_BOOLEAN,	"PreferScreenColours"),
	DECLARE_ITEM(MMPrefs,mmp_Delayed,		SIT_BOOLEAN,	"Delayed"),
	DECLARE_ITEM(MMPrefs,mmp_DrawFrames,		SIT_BOOLEAN,	"DrawFrames"),
	DECLARE_ITEM(MMPrefs,mmp_CastShadows,		SIT_BOOLEAN,	"CastShadows"),
	DECLARE_ITEM(MMPrefs,mmp_PDMode,		SIT_UBYTE,	"PDMode"),
	DECLARE_ITEM(MMPrefs,mmp_PDLook,		SIT_UBYTE,	"PDLook"),
	DECLARE_ITEM(MMPrefs,mmp_PUMode,		SIT_UBYTE,	"PUMode"),
	DECLARE_ITEM(MMPrefs,mmp_PULook,		SIT_UBYTE,	"PULook"),
	DECLARE_ITEM(MMPrefs,mmp_KCKeyStr,		SIT_TEXT,	"KCKeyStr"),
	DECLARE_ITEM(MMPrefs,mmp_Precision,		SIT_WORD,	"Precision"),

	DECLARE_RGB(MMPrefs,mmp_LightEdge,R,"LightEdge.R"),
	DECLARE_RGB(MMPrefs,mmp_LightEdge,G,"LightEdge.G"),
	DECLARE_RGB(MMPrefs,mmp_LightEdge,B,"LightEdge.B"),
	DECLARE_RGB(MMPrefs,mmp_DarkEdge,R,"DarkEdge.R"),
	DECLARE_RGB(MMPrefs,mmp_DarkEdge,G,"DarkEdge.G"),
	DECLARE_RGB(MMPrefs,mmp_DarkEdge,B,"DarkEdge.B"),
	DECLARE_RGB(MMPrefs,mmp_Background,R,"Background.R"),
	DECLARE_RGB(MMPrefs,mmp_Background,G,"Background.G"),
	DECLARE_RGB(MMPrefs,mmp_Background,B,"Background.B"),
	DECLARE_RGB(MMPrefs,mmp_TextCol,R,"Text.R"),
	DECLARE_RGB(MMPrefs,mmp_TextCol,G,"Text.G"),
	DECLARE_RGB(MMPrefs,mmp_TextCol,B,"Text.B"),
	DECLARE_RGB(MMPrefs,mmp_HiCol,R,"HighText.R"),
	DECLARE_RGB(MMPrefs,mmp_HiCol,G,"HighText.G"),
	DECLARE_RGB(MMPrefs,mmp_HiCol,B,"HighText.B"),
	DECLARE_RGB(MMPrefs,mmp_FillCol,R,"Fill.R"),
	DECLARE_RGB(MMPrefs,mmp_FillCol,G,"Fill.G"),
	DECLARE_RGB(MMPrefs,mmp_FillCol,B,"Fill.B"),

	DECLARE_ITEM(MMPrefs,mmp_Transparency,		SIT_BOOLEAN,	"Transparency"),	/* == item #37 */
	DECLARE_ITEM(MMPrefs,mmp_HighlightDisabled,	SIT_BOOLEAN,	"HighlightDisabled"),
	DECLARE_ITEM(MMPrefs,mmp_SeparatorBarStyle,	SIT_UBYTE,	"SeparatorBarStyle"),
	DECLARE_ITEM(MMPrefs,mmp_VerifyPatches,		SIT_BOOLEAN,	"VerifyPatches"),
	DECLARE_ITEM(MMPrefs,mmp_FixPatches,		SIT_BOOLEAN,	"FixPatches"),
	DECLARE_ITEM(MMPrefs,mmp_BackFill,		SIT_TEXT,	"Backfill"),
	DECLARE_ITEM(MMPrefs,mmp_PDTransparent,		SIT_BOOLEAN,	"PDTransparent"),
	DECLARE_ITEM(MMPrefs,mmp_TransHighlight,	SIT_BOOLEAN,	"TransHighlight"),
	DECLARE_ITEM(MMPrefs,mmp_TransBackfill,		SIT_BOOLEAN,	"TransBackfill"),
	DECLARE_ITEM(MMPrefs,mmp_ShadowDistance,	SIT_UBYTE,	"ShadowDistance"),
	DECLARE_ITEM(MMPrefs,mmp_ShadowIntensity,	SIT_UBYTE,	"ShadowIntensity"),
	DECLARE_ITEM(MMPrefs,mmp_PDOpenDelay,		SIT_UBYTE,	"PDOpenDelay"),
	DECLARE_ITEM(MMPrefs,mmp_PUOpenDelay,		SIT_UBYTE,	"PUOpenDelay"),
	DECLARE_ITEM(MMPrefs,mmp_PDCenterBox,	SIT_UBYTE,	"PDCenterBox"),
	DECLARE_ITEM(MMPrefs,mmp_PUCenterBox,	SIT_UBYTE,	"PUCenterBox"),
	DECLARE_ITEM(MMPrefs,mmp_PDSeparatorStyle,	SIT_UBYTE,	"PDSeparatorStyle"),
	DECLARE_ITEM(MMPrefs,mmp_PUSeparatorStyle,	SIT_UBYTE,	"PUSeparatorStyle"),
	DECLARE_ITEM(MMPrefs,mmp_PDMarkSub,	SIT_UBYTE,	"PDMarkSub"),
	DECLARE_ITEM(MMPrefs,mmp_PUMarkSub,	SIT_UBYTE,	"PUMarkSub"),
	DECLARE_ITEM(MMPrefs,mmp_PDDblBorder,	SIT_UBYTE,	"PDDblBorder"),
	DECLARE_ITEM(MMPrefs,mmp_PUDblBorder,	SIT_UBYTE,	"PUDblBorder"),
	DECLARE_ITEM(MMPrefs,mmp_PDDrawFrames,	SIT_UBYTE,	"PDDrawFrames"),
	DECLARE_ITEM(MMPrefs,mmp_PUDrawFrames,	SIT_UBYTE,	"PUDrawFrames"),
	DECLARE_ITEM(MMPrefs,mmp_PDCastShadows,	SIT_UBYTE,	"PDCastShadows"),
	DECLARE_ITEM(MMPrefs,mmp_PUCastShadows,	SIT_UBYTE,	"PUCastShadows"),
	DECLARE_ITEM(MMPrefs,mmp_PDShadowDist,	SIT_UBYTE,	"PDShadowDist"),
	DECLARE_ITEM(MMPrefs,mmp_PUShadowDist,	SIT_UBYTE,	"PUShadowDist"),
	DECLARE_ITEM(MMPrefs,mmp_PDShadowInt,	SIT_UBYTE,	"PDShadowInt"),
	DECLARE_ITEM(MMPrefs,mmp_PUShadowInt,	SIT_UBYTE,	"PUShadowInt"),
	DECLARE_ITEM(MMPrefs,mmp_PDBackground,	SIT_UBYTE,	"PDBackground"),
	DECLARE_ITEM(MMPrefs,mmp_PUBackground,	SIT_UBYTE,	"PUBackground"),
	DECLARE_ITEM(MMPrefs,mmp_PDSelColour,	SIT_UBYTE,	"PDSelColour"),
	DECLARE_ITEM(MMPrefs,mmp_PUSelColour,	SIT_UBYTE,	"PUSelColour"),
	DECLARE_RGB(MMPrefs,mmp_ShadowCol,R,"ShadowCol.R"),
	DECLARE_RGB(MMPrefs,mmp_ShadowCol,G,"ShadowCol.G"),
	DECLARE_RGB(MMPrefs,mmp_ShadowCol,B,"ShadowCol.B"),
};

/******************************************************************************/

#define NUM_ELEMENTS(a) (sizeof(a) / sizeof(a[0]))

#define SPREAD(c)	((c)<<24|(c)<<16|(c)<<8|c)	//(0x01010101UL * (c))

enum
{
	MODE_Edit,
	MODE_Save,
	MODE_Use
};

#define MAX_FILENAME_LENGTH 256

/******************************************************************************/

enum
{
	GAD_Pager=1000,
	GAD_PageGroup,
	GAD_GradientSlider,
	GAD_ColorWheel,
	GAD_WhichPen,
	GAD_Save,
	GAD_Use,
	GAD_Test,
	GAD_Cancel,
	GAD_ModelPager,
	GAD_Red,
	GAD_Green,
	GAD_Blue,
	GAD_Hue,
	GAD_Saturation,
	GAD_Brightness,
	GAD_PDMode,
	GAD_PDLook,
	GAD_PUMode,
	GAD_PULook,
	GAD_PUCenter,
	GAD_MenuType,
	GAD_MarkSub,
	GAD_DblBorder,
	GAD_NonBlocking,
	GAD_KCEnabled,
	GAD_KCGoTop,
	GAD_KCRAltRCommand,
	GAD_KCKeyStr,
	GAD_Precision,
	GAD_PreferScreenColours,
	GAD_Delayed,
	GAD_DrawFrames,
	GAD_CastShadows,
	GAD_Sample,
	GAD_HighlightDisabled,
	GAD_Transparency,
	GAD_SeparatorBarStyle,
	GAD_VerifyPatches,
	GAD_FixPatches,
	GAD_BackFillStr,
	GAD_GetFile,
	GAD_TransHighlight,
	GAD_TransBackfill,
	GAD_PDTransparent
};

enum
{
	MEN_Open,
	MEN_SaveAs,
	MEN_About,
	MEN_Quit,

	MEN_Reset,
	MEN_LastSaved,
	MEN_Restore,

	MEN_CreateIcons,
	MEN_RGB,
	MEN_HSB
};

/******************************************************************************/

struct LoadThatColour
{
	WORD One,Which;
	ULONG Red,Green,Blue;
};

/******************************************************************************/

extern struct ExecBase	*SysBase;
extern struct Library	*DOSBase;

#ifdef __STORMGCC__
extern LONG PrecisionDispFuncAsm(struct Gadget *, WORD);
#endif

/******************************************************************************/

struct IntuitionBase	*IntuitionBase;
struct GfxBase		*GfxBase;
struct Library		*UtilityBase;
struct Library		*AslBase;
struct Library		*LocaleBase;
struct Library		*IconBase;
struct Library		*AmigaGuideBase;

/******************************************************************************/

struct Catalog		*Catalog;

/******************************************************************************/

struct Library		*ColorWheelBase;
struct Library		*GradientSliderBase;

struct ColorWheelRGB	 ColorRGB;
struct ColorWheelHSB	 ColorHSB;

/******************************************************************************/

#define GRADIENT_PENS	 8
#define COLOUR_PENS	 21

WORD			 GradientPens[GRADIENT_PENS+1];
WORD			 GradientPensUsed;

LONG			 Pens[COLOUR_PENS];
BOOL			 GotPens;
BOOL			 ScreenIsTrueColour;

/******************************************************************************/

BOOL			 V39;
WORD			 ProgramMode;
BOOL			 CreateIcons;

/******************************************************************************/

LONG			 CX_Priority;
BOOL			 CX_PopUp;
UBYTE			 CX_PopKey[200];

/******************************************************************************/

struct Screen		*CustomScreen;
struct Screen		*PubScreen;
struct Window		*Window;
struct Menu		*Menu;
UBYTE			 WindowTitle[300];

/******************************************************************************/

WORD			 WhichPen;
BOOL			 RGB_Mode;

/******************************************************************************/

BPTR			 HomeDir;
UBYTE			 FileName[MAX_FILENAME_LENGTH];

/******************************************************************************/

extern struct Image	 Demo_8_Image;
extern struct Image	 Demo_11_Image;

/******************************************************************************/

struct RastPort		 SampleRPort;
struct BitMap		*SampleMenu;
LONG			 SampleMenuWidth,SampleMenuHeight;

/******************************************************************************/

struct Hook		 LocaleHook;
struct Hook		 SampleRefreshHook;

/******************************************************************************/

struct MsgPort		*ReplyPort;
struct MsgPort		*GlobalPort;

/******************************************************************************/

AMIGAGUIDECONTEXT	agc = NULL;
struct NewAmigaGuide	nag;

/******************************************************************************/

 /* This is how a linked list of directory search paths looks like. */

struct Path
{
  BPTR path_Next;               /* Pointer to next entry */
  BPTR path_Lock;               /* The drawer in question; may be NULL */
};

BPTR
ClonePath (BPTR StartPath)
{
  struct Path *First, *Last, *List, *New;

  for (List = BADDR (StartPath), First = Last = NULL; List; List = BADDR (List->path_Next))
  {
    if (List->path_Lock)
    {
      if (New = AllocVec (sizeof (struct Path), MEMF_ANY))
      {
        if (New->path_Lock = DupLock (List->path_Lock))
        {
          New->path_Next = NULL;

          if (Last)
            Last->path_Next = MKBADDR (New);

          if (!First)
            First = New;

          Last = New;
        }
        else
        {
          FreeVec (New);
          break;
        }
      }
      else
        break;
    }
  }

  return (MKBADDR (First));
}

VOID
AttachCLI (struct WBStartup * Startup)
{
  struct CommandLineInterface *DestCLI;

  /* Note: FreeDosObject can't free it, but the DOS */
  /*       process termination code can. */

  if (DestCLI = AllocDosObject (DOS_CLI, NULL))
  {
    struct MsgPort *ReplyPort;
    struct Process *Dest;

    DestCLI->cli_DefaultStack = 4096 / sizeof (ULONG);

    Dest = (struct Process *) FindTask (NULL);

    Dest->pr_CLI = MKBADDR (DestCLI);
    Dest->pr_Flags |= PRF_FREECLI;  /* Mark for cleanup */

    Forbid ();

    ReplyPort = Startup->sm_Message.mn_ReplyPort;

    /* Does the reply port data point somewhere sensible? */

    if (ReplyPort && (ReplyPort->mp_Flags & PF_ACTION) == PA_SIGNAL && TypeOfMem (ReplyPort->mp_SigTask))
    {
      struct Process *Father;

      /* Get the address of the process that sent the startup message */

      Father = (struct Process *) ReplyPort->mp_SigTask;

      /* Just to be on the safe side... */

      if (Father->pr_Task.tc_Node.ln_Type == NT_PROCESS)
      {
        struct CommandLineInterface *SourceCLI;

        /* Is there a CLI attached? */

        if (SourceCLI = BADDR (Father->pr_CLI))
        {
          STRPTR Prompt;

          /* Clone the other CLI data. */

          if (Prompt = (STRPTR) BADDR (SourceCLI->cli_Prompt))
            SetPrompt (&Prompt[1]);

          if (SourceCLI->cli_DefaultStack > DestCLI->cli_DefaultStack)
            DestCLI->cli_DefaultStack = SourceCLI->cli_DefaultStack;

          if (SourceCLI->cli_CommandDir)
            DestCLI->cli_CommandDir = ClonePath (SourceCLI->cli_CommandDir);
        }
      }
    }

    Permit ();
  }
}

/******************************************************************************/

struct Library *
SafeOpenLibrary(STRPTR Name,LONG Version)
{
	struct Library *Base;

	Forbid();

	if(Base = (struct Library *)FindName(&SysBase->LibList,FilePart(Name)))
	{
		if(Base->lib_Version < Version)
			RemLibrary(Base);
	}

	Permit();

	return(OpenLibrary(Name,Version));
}

/******************************************************************************/

STRPTR
GetString(ULONG ID)
{
	STRPTR Builtin;

	if(ID < NUM_ELEMENTS(CatCompArray) && CatCompArray[ID].cca_ID == ID)
		Builtin = CatCompArray[ID].cca_Str;
	else
	{
		LONG Left,Mid,Right;

		Left	= 0;
		Right	= NUM_ELEMENTS(CatCompArray) - 1;

		do
		{
			Mid = (Left + Right) / 2;

			if(ID < CatCompArray[Mid].cca_ID)
				Right	= Mid - 1;
			else
				Left	= Mid + 1;
		}
		while(ID != CatCompArray[Mid].cca_ID && Left <= Right);

		if(ID == CatCompArray[Mid].cca_ID)
			Builtin = CatCompArray[Mid].cca_Str;
		else
			Builtin = "";
	}

	if(Catalog)
	{
		STRPTR String = GetCatalogStr(Catalog,ID,Builtin);

		if(String[0])
			return(String);
	}

	return(Builtin);
}

/******************************************************************************/

/******************************************************************************/

VOID
AddIcon(STRPTR Name)
{
	STATIC UWORD DefaultPrefsIconI1Data[] =
	{
	/* Plane 0 */
	    0x0000,0x0000,0x0004,0x0000,0x0000,0x0000,0x0001,0x0000,
	    0x0000,0x07FF,0x8000,0x4000,0x0000,0x1800,0x6000,0x1000,
	    0x0000,0x20FC,0x1000,0x0800,0x0000,0x4102,0x0800,0x0C00,
	    0x0000,0x4082,0x0800,0x0C00,0x0000,0x4082,0x0800,0x0C00,
	    0x0000,0x2104,0x0800,0x0C00,0x0000,0x1E18,0x1000,0x0C00,
	    0x0000,0x0060,0x2000,0x0C00,0x0000,0x0080,0xC000,0x0C00,
	    0x0000,0x0103,0x0000,0x0C00,0x0000,0x021C,0x0000,0x0C00,
	    0x0000,0x0108,0x0000,0x0C00,0x0000,0x00F0,0x0000,0x0C00,
	    0x0000,0x0108,0x0000,0x0C00,0x0000,0x0108,0x0000,0x0C00,
	    0x4000,0x00F0,0x0000,0x0C00,0x1000,0x0000,0x0000,0x0C00,
	    0x0400,0x0000,0x0000,0x0C00,0x01FF,0xFFFF,0xFFFF,0xFC00,
	    0x0000,0x0000,0x0000,0x0000,
	/* Plane 1 */
	    0xFFFF,0xFFFF,0xFFF8,0x0000,0xD555,0x5555,0x5556,0x0000,
	    0xD555,0x5000,0x5555,0x8000,0xD555,0x47FF,0x9555,0x6000,
	    0xD555,0x5F03,0xE555,0x5000,0xD555,0x3E55,0xF555,0x5000,
	    0xD555,0x3F55,0xF555,0x5000,0xD555,0x3F55,0xF555,0x5000,
	    0xD555,0x5E53,0xF555,0x5000,0xD555,0x4147,0xE555,0x5000,
	    0xD555,0x551F,0xD555,0x5000,0xD555,0x557F,0x1555,0x5000,
	    0xD555,0x54FC,0x5555,0x5000,0xD555,0x55E1,0x5555,0x5000,
	    0xD555,0x54F5,0x5555,0x5000,0xD555,0x5505,0x5555,0x5000,
	    0xD555,0x54F5,0x5555,0x5000,0xD555,0x54F5,0x5555,0x5000,
	    0x3555,0x5505,0x5555,0x5000,0x0D55,0x5555,0x5555,0x5000,
	    0x0355,0x5555,0x5555,0x5000,0x0000,0x0000,0x0000,0x0000,
	    0x0000,0x0000,0x0000,0x0000
	};

	STATIC struct Image DefaultPrefsIconI1 =
	{
	    0, 0,			/* Upper left corner */
	    54, 23, 2,			/* Width, Height, Depth */
	    DefaultPrefsIconI1Data,		/* Image data */
	    0x0003, 0x0000,		/* PlanePick, PlaneOnOff */
	    NULL			/* Next image */
	};

	STATIC UBYTE *DefaultPrefsIconTools[] =
	{
	    "ACTION=USE",
	    NULL
	};

	STATIC struct DiskObject DefaultPrefsIcon =
	{
	    WB_DISKMAGIC,		/* Magic Number */
	    WB_DISKVERSION,		/* Version */
	    {				/* Embedded Gadget Structure */
		NULL,			/* Next Gadget Pointer */
		0, 0, 54, 23,		/* Left,Top,Width,Height */
		GFLG_GADGIMAGE | GADGBACKFILL,	/* Flags */
		GACT_RELVERIFY | GACT_IMMEDIATE,		/* Activation Flags */
		BOOLGADGET,		/* Gadget Type */
		(APTR)&DefaultPrefsIconI1,	/* Render Image */
		NULL,			/* Select Image */
		NULL,			/* Gadget Text */
		NULL,			/* Mutual Exclude */
		NULL,			/* Special Info */
		0,			/* Gadget ID */
		NULL,			/* User Data */
	    },
	    WBPROJECT,			/* Icon Type */
	    (char *)"MagicMenuPrefs",		/* Default Tool */
	    DefaultPrefsIconTools,			/* Tool Type Array */
	    NO_ICON_POSITION,		/* Current X */
	    NO_ICON_POSITION,		/* Current Y */
	    NULL,			/* Drawer Structure */
	    NULL,			/* Tool Window */
	    0				/* Stack Size */
	};

	if(CreateIcons)
	{
		if(IconBase = OpenLibrary("icon.library",37))
		{
			struct DiskObject *Icon;

			if(Icon = GetDiskObjectNew("ENV:sys/def_pref"))
			{
				Icon->do_DefaultTool = DefaultPrefsIcon.do_DefaultTool;

				PutDiskObject(Name,Icon);

				FreeDiskObject(Icon);
			}
			else
				PutDiskObject(Name,&DefaultPrefsIcon);

			CloseLibrary(IconBase);
		}
	}
}

/******************************************************************************/

VOID
InitMMMessage(struct MMMessage *Message)
{
	memset(Message,0,sizeof(*Message));

	Message->Message.mn_ReplyPort = ReplyPort;
	Message->Message.mn_Length = sizeof(*Message);
}

BOOL
AskPrefs(struct MMPrefs *Prefs,STRPTR CxPopKey)
{
	struct MsgPort *MMPort;
	struct MMMessage Message;
	BOOL Result;

	Result = FALSE;

	InitMMMessage(&Message);

	Message.Class = MMC_GETCONFIG;

	Forbid();

	if(MMPort = FindPort(MMPORT_NAME))
	{
		PutMsg(MMPort,(struct Message *)&Message);

		WaitPort(ReplyPort);
		GetMsg(ReplyPort);

		if(Message.Class == MMC_GETCONFIG)
		{
			ULONG size = Message.Arg2;

			if(size == 0)
				size = MMPREFS_SIZE_2X;
			else if(size > sizeof(*Prefs))
				size = sizeof(*Prefs);	/* newer peer */

			/* Whatever the peer does not have stays at the zero the
			   clamping accessors read as "never set". */
			memset(Prefs,0,sizeof(*Prefs));
			CopyMem(Message.Ptr1,Prefs,size);

			if(CxPopKey)
				strncpy(CxPopKey,Message.Ptr2,99);

			Result = TRUE;
		}
	}

	Permit();

	return(Result);
}

BOOL
NewPrefs(struct MMPrefs *Prefs)
{
	struct MsgPort *MMPort;
	struct MMMessage Message;
	BOOL Result;

	Result = FALSE;

	InitMMMessage(&Message);

	Message.Class = MMC_NEWCONFIG;
	Message.Ptr1 = Prefs;
	Message.Ptr2 = CX_PopKey;
	Message.Arg2 = sizeof(*Prefs);

	Prefs->mmp_Magic = MMPREFS_MAGIC;
	Prefs->mmp_Version = MMPREFS_VERSION;

	Forbid();

	if(MMPort = FindPort(MMPORT_NAME))
	{
		PutMsg(MMPort,(struct Message *)&Message);

		WaitPort(ReplyPort);
		GetMsg(ReplyPort);

		if(Message.Class == MMC_NEWCONFIG)
			Result = TRUE;
	}

	Permit();

	return(Result);
}

/******************************************************************************/

VOID
SPrintf(STRPTR buffer,STRPTR formatString,...)
{
	va_list varArgs;

	va_start(varArgs,formatString);
	RawDoFmt(formatString,varArgs,(VOID (*)())"\x16\xC0\x4E\x75",buffer);
	va_end(varArgs);
}

/******************************************************************************/

VOID
ClampColour(ULONG *RGB,LONG Red,LONG Green,LONG Blue)
{
	if(Red > 255)
		Red = 255;
	else if (Red < 0)
		Red = 0;

	if(Green > 255)
		Green = 255;
	else if (Green < 0)
		Green = 0;

	if(Blue > 255)
		Blue = 255;
	else if (Blue < 0)
		Blue = 0;

	*RGB++ = SPREAD(Red);
	*RGB++ = SPREAD(Green);
	*RGB   = SPREAD(Blue);
}

VOID
UpdateSample(struct MMPrefs *Prefs)
{
	struct LoadThatColour LoadTable[13+1];
	struct ColorWheelRGB *Colours;
	LONG i,Red,Green,Blue;

	for(i = 0 ; i < 13 ; i++)
	{
		LoadTable[i].One	= 1;
		LoadTable[i].Which	= Pens[8+i];
	}

	LoadTable[13].One = 0;

	Colours = (struct ColorWheelRGB *)&Prefs->mmp_LightEdge;

	Red	= (Prefs->mmp_LightEdge.R >> 24) + (Prefs->mmp_DarkEdge.R >> 24);
	Green	= (Prefs->mmp_LightEdge.G >> 24) + (Prefs->mmp_DarkEdge.G >> 24);
	Blue	= (Prefs->mmp_LightEdge.B >> 24) + (Prefs->mmp_DarkEdge.B >> 24);

	ClampColour((ULONG *)&LoadTable[0].Red,(Red + 1) / 2,(Green + 1) / 2,(Blue + 1) / 2);

	Red	= Prefs->mmp_Background.R >> 24;
	Green	= Prefs->mmp_Background.G >> 24;
	Blue	= Prefs->mmp_Background.B >> 24;

	ClampColour((ULONG *)&LoadTable[1].Red,Red - 26,Green - 26,Blue - 26);
	ClampColour((ULONG *)&LoadTable[2].Red,Red,Green,Blue);
	ClampColour((ULONG *)&LoadTable[3].Red,Red + 26,Green + 26,Blue + 26);

	Red	= Prefs->mmp_FillCol.R >> 24;
	Green	= Prefs->mmp_FillCol.G >> 24;
	Blue	= Prefs->mmp_FillCol.B >> 24;

	ClampColour((ULONG *)&LoadTable[4].Red,Red - 26,Green - 26,Blue - 26);
	ClampColour((ULONG *)&LoadTable[5].Red,Red,Green,Blue);
	ClampColour((ULONG *)&LoadTable[6].Red,Red + 26,Green + 26,Blue + 26);

	for(i = 0 ; i < 6 ; i++)
	{
		LoadTable[7+i].Red	= Colours[i].cw_Red;
		LoadTable[7+i].Green	= Colours[i].cw_Green;
		LoadTable[7+i].Blue	= Colours[i].cw_Blue;
	}

	LoadRGB32(&PubScreen->ViewPort,(ULONG *)LoadTable);
}

/******************************************************************************/

/******************************************************************************/

/******************************************************************************/

/******************************************************************************/

/******************************************************************************/

VOID
ShowRequest(STRPTR Text,...)
{
	struct EasyStruct Easy;
	va_list VarArgs;

	Easy.es_StructSize	= sizeof(struct EasyStruct);
	Easy.es_Flags		= NULL;
	Easy.es_Title		= "MagicMenu";
	Easy.es_TextFormat	= Text;
	Easy.es_GadgetFormat	= "Ok";

	/* The pre-MUI editor locked its gtlayout window while a requester was
	   up. There is no equivalent here, so the requester simply opens over
	   the window it was given. */
	va_start(VarArgs,Text);
	EasyRequestArgs(Window,&Easy,NULL,(APTR)VarArgs);
	va_end(VarArgs);
}

/******************************************************************************/

VOID
ShowError(LONG ID,LONG Error)
{
	UBYTE FaultBuffer[100];

	Fault(Error,NULL,FaultBuffer,sizeof(FaultBuffer));

	ShowRequest("%s\n%s",GetString(ID),FaultBuffer);
}

/******************************************************************************/

LONG
ReadPrefs(STRPTR Name,struct MMPrefs *HerePlease)
{
	struct MMPrefs LocalPrefs;
	LONG NumItemsFound;
	LONG Error;

	memset(&LocalPrefs,0,sizeof(LocalPrefs));

	if(!(Error = RestoreData(Name,"MagicMenu",MMPREFS_VERSION,PrefsStorage,ITEM_TABLE_SIZE(PrefsStorage),&LocalPrefs,&NumItemsFound)))
	{
		CopyMem(&LocalPrefs,HerePlease,sizeof(struct MMPrefs));
	}
	else
	{
		if(NumItemsFound >= 37 && Error == ERROR_REQUIRED_ARG_MISSING)
		{
			CopyMem(&LocalPrefs,HerePlease,sizeof(struct MMPrefs));
			Error = 0;
		}
	}

	return(Error);

/*
	BPTR FileHandle;
	LONG Error;

	if(!(FileHandle = Open(Name,MODE_OLDFILE)))
		Error = IoErr();
	else
	{
		struct MMPrefs LocalPrefs;

		if(Read(FileHandle,&LocalPrefs,sizeof(LocalPrefs)) != sizeof(LocalPrefs))
			Error = IoErr();
		else
		{
			if(LocalPrefs.mmp_Version == MMP_MAGIC && LocalPrefs.mmp_Size == sizeof(struct MMPrefs))
			{
				Error = 0;

				CopyMem(&LocalPrefs,HerePlease,sizeof(struct MMPrefs));
			}
			else
				Error = ERROR_OBJECT_WRONG_TYPE;
		}

		Close(FileHandle);
	}

	return(Error);
*/
}

LONG
WritePrefs(STRPTR Name,struct MMPrefs *ThisPlease)
{
	return(StoreData(Name,"MagicMenu",MMPREFS_VERSION,PrefsStorage,ITEM_TABLE_SIZE(PrefsStorage),ThisPlease));

/*
	BPTR FileHandle;
	LONG Error;

	if(!(FileHandle = Open(Name,MODE_NEWFILE)))
		Error = IoErr();
	else
	{
		if(Write(FileHandle,ThisPlease,sizeof(*ThisPlease)) == sizeof(*ThisPlease))
			Error = 0;
		else
			Error = IoErr();

		Close(FileHandle);
	}

	return(Error);
*/
}

/******************************************************************************/

VOID
DeleteBitMap(struct BitMap *BitMap, LONG Width, LONG Height)
{
	if(BitMap)
	{
		LONG i;

		WaitBlit();

		for(i = 0 ; i < BitMap->Depth ; i++)
		{
			if(BitMap->Planes[i])
				FreeRaster(BitMap->Planes[i], Width, Height);
		}

		FreeVec(BitMap);
	}
}

/* Screen depth in bitplanes, the V37-safe way. GetBitMapAttr is V39; on a
   real V37/V38 there is no RTG, so the classic BitMap->Depth is the honest
   plane count and returns the same number the call would. This is what lets
   the editor run from 2.04 - it used to reach GetBitMapAttr unconditionally.
   Used for the true-colour test below and the banner depth gate in
   prefsgui.c. */
LONG
ScreenColourDepth(struct Screen *Screen)
{
	struct BitMap *BitMap = Screen->RastPort.BitMap;

	if(V39)
		return((LONG)GetBitMapAttr(BitMap, BMA_DEPTH));

	return((LONG)BitMap->Depth);
}

struct BitMap *
CreateBitMap(LONG Depth,LONG Width,LONG Height)
{
	struct BitMap *BitMap;
	LONG Extra;

	if(Depth > 8)
		Extra = sizeof(PLANEPTR) * (Depth - 8);
	else
		Extra = 0;

	if(BitMap = AllocVec(sizeof(struct BitMap) + Extra,MEMF_ANY|MEMF_CLEAR|MEMF_PUBLIC))
	{
		LONG i;

		InitBitMap(BitMap,Depth,Width,Height);

		for(i = 0 ; i < BitMap->Depth ; i++)
		{
			if(!(BitMap->Planes[i] = AllocRaster(Width,Height)))
			{
				DeleteBitMap(BitMap,Width,Height);

				return(NULL);
			}
		}
	}

	return(BitMap);
}

VOID
CreateBitMapFromImage(struct Image *Image,struct BitMap *BitMap)
{
	PLANEPTR Data;
	ULONG Modulo;
	LONG i;

	LONG Depth = Image->Depth;

	/* Same clamp as the misc.c copy: struct BitMap declares
	   Planes[8] and the loop writes Planes[i] for i<Depth. In this binary
	   the caller is the trusted Depth=5 demo image, so it is not a live
	   hole - clamped for parity with the commodity's copy. */
	if (Depth > 8)
		Depth = 8;

	memset(BitMap,0,sizeof(*BitMap));
	InitBitMap (BitMap,Depth,Image->Width,Image->Height);

	Modulo = BitMap->BytesPerRow * BitMap->Rows;
	Data = (PLANEPTR)Image->ImageData;

	for(i = 0 ; i < BitMap->Depth ; i++)
	{
		BitMap->Planes[i] = Data;
		Data += Modulo;
	}
}

VOID
RecolourBitMap (struct BitMap *Src, struct BitMap *Dst, UBYTE * Mapping, LONG DestDepth, LONG Width, LONG Height)
{
	extern VOID __ASM RemapBitMap(REG(a0, struct BitMap *srcbm),REG(a1, struct BitMap *destbm),REG(a2, UBYTE *table),REG(d0, LONG width));

	WaitBlit();
	RemapBitMap(Src,Dst,Mapping,Width);
}

/******************************************************************************/

VOID
ReleasePens(struct ColorMap *ColorMap)
{
	LONG i;

	for(i = 0 ; i < COLOUR_PENS ; i++)
	{
		if(Pens[i] != -1)
		{
			ReleasePen(ColorMap,Pens[i]);
			Pens[i] = -1;
		}
	}

	for(i = 0 ; i < GradientPensUsed ; i++)
	{
		if(GradientPens[i] != -1)
		{
			ReleasePen(ColorMap,GradientPens[i]);
			GradientPens[i] = -1;
		}
	}

	GradientPensUsed = 0;
}

BOOL
AllocatePens(struct ColorMap *ColorMap)
{
	STATIC Tag Tags[] =
	{
		OBP_Precision, PRECISION_IMAGE,
		OBP_FailIfBad, TRUE,

		TAG_DONE
	};

	BOOL GotPens;
	LONG i;

	for(i = 0 ; i < 8 ; i++)
		Pens[i] = ObtainBestPenA(ColorMap,SPREAD(MagicColours[i][0]),SPREAD(MagicColours[i][1]),SPREAD(MagicColours[i][2]),(struct TagItem *)Tags);

	for(i = 8 ; i < COLOUR_PENS ; i++)
		Pens[i] = ObtainPen(ColorMap,-1,0,0,0,PEN_EXCLUSIVE|PEN_NO_SETCOLOR);

	GotPens = TRUE;

	for(i = 0 ; i < COLOUR_PENS ; i++)
	{
		if(Pens[i] == -1)
		{
			GotPens = FALSE;
			break;
		}
	}

	if(GotPens)
	{
		GradientPensUsed = 0;

		for(i = 0 ; i < GRADIENT_PENS ; i++)
		{
			GradientPens[i] = ObtainPen(ColorMap,-1,0,0,0,PEN_EXCLUSIVE|PEN_NO_SETCOLOR);

			if(GradientPens[i] != -1)
				GradientPensUsed++;
			else
			{
				if(GradientPensUsed < 2)
					GotPens = FALSE;

				break;
			}
		}
	}

	if(!GotPens)
		ReleasePens(ColorMap);

	return(GotPens);
}

/******************************************************************************/

VOID
CloseAll(VOID)
{
	DeleteMsgPort(ReplyPort);

	if(GlobalPort)
	{
		Forbid();

		RemPort(GlobalPort);
		FreeVec(GlobalPort);

		Permit();
	}

	MUIGUI_Close();

	DeleteBitMap(SampleMenu,SampleMenuWidth,SampleMenuHeight);

	if(V39 && PubScreen)
		ReleasePens(PubScreen->ViewPort.ColorMap);

	if(IntuitionBase)
	{
		if(CustomScreen)
			CloseScreen(CustomScreen);
		else
			UnlockPubScreen(NULL,PubScreen);
	}

	if(HomeDir)
		CurrentDir(HomeDir);

	if(Catalog)
		CloseCatalog(Catalog);

	if( agc ) CloseAmigaGuide(agc);

	CloseLibrary(AmigaGuideBase);

	CloseLibrary(GradientSliderBase);
	CloseLibrary(ColorWheelBase);

	CloseLibrary(LocaleBase);

	CloseLibrary(AslBase);

	CloseLibrary(UtilityBase);

	CloseLibrary(GfxBase);

	CloseLibrary(IntuitionBase);
}

STRPTR
OpenAll(struct WBStartup *StartupMsg)
{
	LONG i,Error;
	BOOL NewFileName;
	struct MsgPort *SomePort;

	for(i = 0 ; i < NUM_ELEMENTS(Pens) ; i++)
		Pens[i] = -1;

	for(i = 0 ; i < NUM_ELEMENTS(GradientPens) ; i++)
		GradientPens[i] = -1;

	ProgramMode = MODE_Edit;
	CreateIcons = TRUE;
	RGB_Mode = TRUE;

	CX_Priority = 0;
	CX_PopUp = TRUE;
	strcpy(CX_PopKey,"control alt space");

	NewFileName = FALSE;

	strcpy(FileName,"ENV:MagicMenu.prefs");

	if(!(IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library",37)))
		return("intuition.library V37");

	if(!(GfxBase = (struct GfxBase *)OpenLibrary("graphics.library",37)))
		return("graphics.library V37");

	V39 = (BOOL)(GfxBase->LibNode.lib_Version >= 39);

	if(!(UtilityBase = OpenLibrary("utility.library",37)))
		return("utility.library V37");

	if(!(AslBase = OpenLibrary("asl.library",37)))
		return("asl.library V37");

	AmigaGuideBase = OpenLibrary( "amigaguide.library", 39L );

	if(LocaleBase = OpenLibrary("locale.library",38))
	{
		STATIC ULONG LocaleTags[] =
		{
			OC_BuiltInLanguage, (ULONG)"english",

			TAG_DONE
		};

		Catalog = OpenCatalogA(NULL,"magicmenu.catalog",(struct TagItem *)LocaleTags);
	}

		/* Das hier geht leider nicht anders. Das colorwheel.gadget hat eine Macke
		 * in der LibInit-Routine. Läßt sich die graphics.library V39 nicht öffnen,
		 * setzt sie noch einen Alert() ab, aber dann wird beim Umladen des Stacks
		 * zuviel vom Stack genommen. Aus diesem Zustand kommt sie nicht mehr
		 * heile heraus.
		 */

	if(V39)
	{
		ColorWheelBase = OpenLibrary("gadgets/colorwheel.gadget",39);
		GradientSliderBase = OpenLibrary("gadgets/gradientslider.gadget",39);
	}

	if(StartupMsg)
	{
		if(IconBase = OpenLibrary("icon.library",0))
		{
			struct DiskObject *Icon;
			LONG WhichArg;

			if(StartupMsg->sm_NumArgs > 1)
			{
				WhichArg = 1;

				strcpy(FileName,StartupMsg->sm_ArgList[WhichArg].wa_Name);

				NewFileName = TRUE;
			}
			else
				WhichArg = 0;

			HomeDir = CurrentDir(StartupMsg->sm_ArgList[WhichArg].wa_Lock);

			if(Icon = GetDiskObject(StartupMsg->sm_ArgList[WhichArg].wa_Name))
			{
				char *Result;

				if(WhichArg)
				{
					if(Result = FindToolType(Icon->do_ToolTypes,"ACTION"))
					{
						if(MatchToolValue(Result,"EDIT"))
							ProgramMode = MODE_Edit;
						else if (MatchToolValue(Result,"SAVE"))
							ProgramMode = MODE_Save;
						else if (MatchToolValue(Result,"USE"))
							ProgramMode = MODE_Use;
					}
				}
				else
				{
					if(FindToolType(Icon->do_ToolTypes,"EDIT"))
						ProgramMode = MODE_Edit;
					else if (FindToolType(Icon->do_ToolTypes,"SAVE"))
						ProgramMode = MODE_Save;
					else if (FindToolType(Icon->do_ToolTypes,"USE"))
						ProgramMode = MODE_Use;

					if(Result = FindToolType(Icon->do_ToolTypes,"CREATEICONS"))
					{
						if(MatchToolValue(Result,"NO"))
							CreateIcons = FALSE;
					}

					if(Result = FindToolType(Icon->do_ToolTypes,"PUBSCREEN"))
						PubScreen = LockPubScreen(Result);
				}

				if(Result = FindToolType(Icon->do_ToolTypes,"CX_PRIORITY"))
				{
					StrToLong(Result,&CX_Priority);

					if(CX_Priority < -128)
						CX_Priority = -128;
					else if (CX_Priority > 127)
						CX_Priority = 127;
				}

				if(Result = FindToolType(Icon->do_ToolTypes,"CX_POPUP"))
				{
					if(MatchToolValue(Result,"NO"))
						CX_PopUp = FALSE;
				}

				if(Result = FindToolType(Icon->do_ToolTypes,"CX_POPKEY"))
				{
					strncpy(CX_PopKey,Result,sizeof(CX_PopKey) - 1);
					CX_PopKey[sizeof(CX_PopKey) - 1] = '\0';
				}

				FreeDiskObject(Icon);
			}

			CloseLibrary(IconBase);
		}
	}
	else
	{
		struct
		{
			STRPTR From;
			LONG Edit;
			LONG Use;
			LONG Save;
			STRPTR PubScreen;
			LONG *CX_Priority;
			STRPTR CX_PopKey;
			STRPTR CX_PopUp;
		} Params;

		struct RDArgs *Args;

		memset(&Params,0,sizeof(Params));

		if(Args = ReadArgs("FROM,EDIT/S,USE/S,SAVE/S,PUBSCREEN/K,CX_PRIORITY/N/K,CX_POPKEY/K,CX_POPUP/K",(LONG *)&Params,NULL))
		{
			if(Params.From)
			{
				strncpy(FileName,Params.From,sizeof(FileName));
				NewFileName = TRUE;
			}

			if(Params.Edit)
				ProgramMode = MODE_Edit;
			else if (Params.Use)
				ProgramMode = MODE_Use;
			else if (Params.Save)
				ProgramMode = MODE_Save;

			if(Params.PubScreen)
				PubScreen = LockPubScreen(Params.PubScreen);

			if(Params.CX_Priority)
			{
				CX_Priority = *Params.CX_Priority;

				if(CX_Priority < -128)
					CX_Priority = -128;
				else if (CX_Priority > 127)
					CX_Priority = 127;
			}

			if(Params.CX_PopKey)
			{
				strncpy(CX_PopKey,Params.CX_PopKey,sizeof(CX_PopKey) - 1);
				CX_PopKey[sizeof(CX_PopKey) - 1] = '\0';
			}

			if(Params.CX_PopUp)
			{
				if(!Stricmp(Params.CX_PopUp,"NO"))
					CX_PopUp = FALSE;
			}

			FreeArgs(Args);
		}
	}

	Forbid();

	if(SomePort = FindPort("« MagicMenu Preferences »"))
	{
		Signal(SomePort->mp_SigTask,SIGBREAKF_CTRL_F);
		Permit();

		return("");
	}

	if(GlobalPort = (struct MsgPort *)AllocVec(sizeof(struct MsgPort),MEMF_ANY|MEMF_PUBLIC|MEMF_CLEAR))
	{
		GlobalPort->mp_Node.ln_Name = "« MagicMenu Preferences »";
		GlobalPort->mp_Node.ln_Pri = 1;
		GlobalPort->mp_SigTask = FindTask(NULL);
		GlobalPort->mp_Flags = PA_IGNORE;

		AddPort(GlobalPort);
	}

	Permit();

	if(!GlobalPort)
		return("global port");

	if(!(ReplyPort = CreateMsgPort()))
		return("reply port");

	CopyMem(&DefaultPrefs,&CurrentPrefs,sizeof(CurrentPrefs));

	if(NewFileName)
	{
		Error = ReadPrefs(FileName,&CurrentPrefs);

		if(Error != 0 && Error != ERROR_OBJECT_NOT_FOUND)
		{
			ShowError(MSG_ERROR_READING_PREFERENCES_TXT,Error);

			if(ProgramMode != MODE_Edit)
				ProgramMode = MODE_Edit;
		}
	}
	else
	{
		if(!AskPrefs(&CurrentPrefs,CX_PopKey))
			ReadPrefs(FileName,&CurrentPrefs);
	}

	if(ProgramMode != MODE_Edit)
		return(NULL);

	CopyMem(&CurrentPrefs,&InitialPrefs,sizeof(CurrentPrefs));

	if(!PubScreen)
	{
		if(!(PubScreen = LockPubScreen(NULL)))
			return("public screen");
	}

	if(V39 && ColorWheelBase && GradientSliderBase)
	{
		struct Screen *WhichScreen;
		struct ColorMap *CMap;

		WhichScreen = PubScreen;

		CMap = PubScreen->ViewPort.ColorMap;

		GotPens = AllocatePens(CMap);

		if(!GotPens)
		{
/*
			struct LoadThatColour Colours[8+1];
			LONG i;

			for(i = 0 ; i < 8 ; i++)
			{
				Colours[i].One		= 1;
				Colours[i].Which	= (i < 4) ? i : (1<<5) - 4 + i - 4;
				Colours[i].Red		= SPREAD(MagicColours[i][0]);
				Colours[i].Green	= SPREAD(MagicColours[i][1]);
				Colours[i].Blue		= SPREAD(MagicColours[i][2]);
			}

			Colours[i].One = 0;
*/
			if(CustomScreen = OpenScreenTags(NULL,
				SA_LikeWorkbench,	TRUE,
				SA_Depth,		5,
				SA_Title,		VERS " (" DATE ")",
				SA_SharePens,		TRUE,
				SA_Behind,		TRUE,
/*				SA_Colors32,		Colours,*/
			TAG_DONE))
			{
				if(GotPens = AllocatePens(CustomScreen->ViewPort.ColorMap))
				{
					CMap = CustomScreen->ViewPort.ColorMap;

					WhichScreen = CustomScreen;
				}
			}
		}

		if(GotPens)
		{
			struct Image *WhichImage;
			LONG MaxPen,MaxDepth;

			MaxPen = -1;

			for(i = 0 ; i < COLOUR_PENS ; i++)
			{
				if(Pens[i] > MaxPen)
					MaxPen = Pens[i];
			}

			MaxDepth = min(8,GetBitMapAttr(WhichScreen->RastPort.BitMap,BMA_DEPTH));

			for(i = 1 ; i <= 8 ; i++)
			{
				if(MaxPen <= (1<<i)-1)
				{
					MaxDepth = i;
					break;
				}
			}

			if(WhichScreen->Font->ta_YSize >= 11)
				WhichImage = &Demo_11_Image;
			else
				WhichImage = &Demo_8_Image;

			if(SampleMenu = CreateBitMap(MaxDepth,SampleMenuWidth = WhichImage->Width,SampleMenuHeight = WhichImage->Height))
			{
				struct BitMap WhichBitMap;
				UBYTE Mapping[32];
				LONG i;

				memset(Mapping,0,sizeof(Mapping));

				for(i = 0 ; i < 21 ; i++)
					Mapping[i+1] = Pens[i];

				CreateBitMapFromImage(WhichImage,&WhichBitMap);

				RecolourBitMap(&WhichBitMap,SampleMenu,Mapping,MaxDepth,SampleMenuWidth,SampleMenuHeight);

				InitRastPort( &SampleRPort );
				SampleRPort.BitMap = SampleMenu;
			}
			else
				GotPens = FALSE;

			if(CustomScreen && GotPens)
			{
				UnlockPubScreen(NULL,PubScreen);
				PubScreen = CustomScreen;
				ScreenToFront(CustomScreen);
			}
		}

		if(!GotPens)
		{
			ReleasePens(CMap);

			if(CustomScreen)
			{
				CloseScreen(CustomScreen);
				CustomScreen = NULL;
			}
		}
	}

	/* Which shadow path the commodity will take on this screen decides
	   which of the shadow controls is meaningful - see prefsgui.c. */
	ScreenIsTrueColour =
		(ScreenColourDepth(CustomScreen ? CustomScreen : PubScreen) >= 15);

	if(GotPens)
	{
		WhichPen = 0;
		UpdateSample(&CurrentPrefs);
	}

	return(MUIGUI_Open(StartupMsg));
}

/******************************************************************************/

/******************************************************************************/

VOID
EventLoop(struct WBStartup *StartupMsg)
{
	MUIGUI_Loop(StartupMsg);
}

/******************************************************************************/

#ifdef __STORMGCC__
void
wbmain(struct WBStartup *wbmsg)
{
	main( 0L, (char **)wbmsg );
}
#endif

int
main(int argc,char **argv)
{
	struct WBStartup *StartupMsg;
	STRPTR Result;
	LONG Error;
	int ReturnCode;

	if(SysBase->LibNode.lib_Version < 37)
	{
		((struct Process *)FindTask(NULL))->pr_Result2 = ERROR_INVALID_RESIDENT_LIBRARY;
		return(RETURN_FAIL);
	}

	SetProgramName("MagicMenuPrefs");

	ReturnCode = RETURN_OK;

	if(argc)
		StartupMsg = NULL;
	else
		StartupMsg = (struct WBStartup *)argv;

	Result = OpenAll(StartupMsg);

	if(Result)
	{
		if(Result[0])
		{
			/* The too-small text is a whole sentence, not the name of
			   a thing that failed to initialize - pasted into "Error
			   initializing %s" it made a broken one. It goes out as
			   it is. */
			if(argc)
			{
				Printf("MagicMenu: ");
				if(Result == (STRPTR)ScreenTooSmall)
					Printf(Result);
				else
					Printf(GetString(MSG_SETUP_FAILURE_TXT),Result);
				Printf("\n");
			}
			else
			{
				if(IntuitionBase)
				{
					if(Result == (STRPTR)ScreenTooSmall)
						ShowRequest(Result);
					else
						ShowRequest(GetString(MSG_SETUP_FAILURE_TXT),Result);
				}
			}

			ReturnCode = RETURN_FAIL;
		}
	}
	else
	{
		switch(ProgramMode)
		{
			case MODE_Edit:

				EventLoop(StartupMsg);
				break;

			case MODE_Save:

				if(Error = WritePrefs("ENVARC:MagicMenu.prefs",&CurrentPrefs))
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT,Error);
				else
				{
					WritePrefs("ENV:MagicMenu.prefs",&CurrentPrefs);
					NewPrefs(&CurrentPrefs);
				}

				break;

			case MODE_Use:

				NewPrefs(&CurrentPrefs);
				break;
		}
	}

	CloseAll();

	return(ReturnCode);
}
