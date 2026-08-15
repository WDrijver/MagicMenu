/*
** MagicMenu - The Intuition Menus Enhancer
** Copyright (C) 1993-1997 by Martin Korndoerfer
** Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
** Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
** Copyright (C) 2009      by MagicMenu Open Source Team
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** MagicMenuPrefs MUI GUI (v3). Replaces the gtlayout.library window of
** edit.c; the logic (prefs IO, commodity port protocol, sample rendering,
** pen allocation) stays in edit.c and is reached through prefsgui.h.
**
** Runs on MUI 3.8 or newer (MMPREFS_MUI_MINVER below). Compiled against
** the MUI 5 SDK. Every symbol used here is V4..V11 except two banner
** classes: Dtpic.mui (MUI 4+, for a user-supplied banner file, present on
** AmiKit even with MUI 3.8) and Bitmap.mui (V8, for the built-in banner).
** When Dtpic or the user file is missing the built-in banner is shown
** instead.
*/

#include "system_headers.h"

#define CATCOMP_NUMBERS
#include "locale/magicmenu.h"

#include "MagicMenuPrefs_rev.h"
#include "defines.h"
#include "prefs.h"

#include <intuition/classes.h>
#include <libraries/mui.h>
#include <proto/muimaster.h>

#include "prefsgui.h"
#include "bannerdata.h"
#include "banner.h"

/******************************************************************************/

/* MUI 5.0 reports muimaster.library version 21; MUI 3.8 was 19, MUI 4
   was 20. 3.8 is the supported floor, same reasoning as Wet: on real
   hardware most users run 3.8 because it is much lighter. */
#define MMPREFS_MUI_MINVER 19

/* A banner the user dropped beside MagicMenuPrefs, which replaces the
   built-in one. One name, and the extension says nothing about the format:
   whatever picture datatype is installed decides that. IFF, PNG, JPEG - if
   the system can open it, so can the editor. */
#define BANNER_USER_PIC ((STRPTR)"PROGDIR:magicmenuprefs.pic")

/* The built-in banner is 256 colours. Below an 8-bit screen it would be
   remapped into a handful of pens - and would be taking those pens from
   the editor, which already needs COLOUR_PENS of them for its own sample
   menu. So it is shown from 256 colours upwards, and hi/truecolour passes
   this trivially. A banner the USER supplies is shown whatever the depth:
   they chose it, and they can see the screen they chose it for. */
#define BANNER_MIN_DEPTH 8

struct Library *MUIMasterBase;

/* Opened and closed inside FileHoldsAPicture(), NULL the rest of the time.
   It has to be a global, not a local: vbcc reaches datatypes.library
   through amiga.lib stubs, and those take the base from the external
   symbol. The commodity keeps its own DataTypesBase in data.c - that file
   is not part of this program, so there is no clash. */
struct Library *DataTypesBase;

/******************************************************************************/

/* Application/window object tree. */
STATIC Object *App, *Win, *Banner;

/* The source bitmap behind the built-in banner. Bitmap.mui remaps into a
   copy of its own but reads this one for as long as the object lives, so it
   outlives the object and is freed in MUIGUI_Close. NULL when the banner
   came from a file, or when there is no banner at all. */
STATIC struct BitMap *BannerBitMap;
STATIC Object *PageRegister;

/* Look page */
STATIC Object *PDMode, *PDLook;
STATIC Object *PUMode, *PULook, *PUCenter;
STATIC Object *BackFillStr, *GetFile;
STATIC Object *PDCenter;
STATIC Object *PDSep, *PUSep, *PDMarkSub, *PUMarkSub, *PDDbl, *PUDbl;
STATIC Object *PDFrames, *PUFrames, *PDShadows, *PUShadows;
STATIC Object *PDEnable, *PUEnable, *PDDelaySl, *PUDelaySl;
STATIC Object *PDBackground, *PUBackground, *PDSelColour, *PUSelColour;

/* Keyboard page */
STATIC Object *KCEnabled, *KCGoTop, *KCRAltRCommand, *KCKeyStr;

/* Colour page (only when GotPens) */
STATIC Object *SampleObj, *WhichPenObj, *ColorAdj, *PrecisionObj;
STATIC Object *PDShadowDist, *PUShadowDist, *PDShadowInt, *PUShadowInt;
STATIC Object *PreferScreenColours;

/* Buttons */
STATIC Object *SaveBtn, *UseBtn, *TestBtn, *CancelBtn;

/* Return ids for the NewInput loop. */
enum
{
	RID_Save = 1,
	RID_Use,
	RID_Test,
	RID_Cancel,
	RID_GetFile,
	RID_WhichPen,
	RID_ColorChanged,
	RID_DepsChanged,
	RID_PDEnable,
	RID_PUEnable,
	RID_MenOpen,
	RID_MenSaveAs,
	RID_MenAbout,
	RID_MenReset,
	RID_MenLastSaved,
	RID_MenRestore
};

/* Menu item objects we need to read state back from. */
/* Variant C: the two expert switches live in the Settings menu instead of
   the Look & Feel page - set once, never touched again by normal users. */
STATIC Object *MenVerifyPatchesObj, *MenFixPatchesObj, *MenNonBlockingObj;

/* The Precision gadget was a continuous slider over -1..32 whose display
   hook bucketed it into the four named pen-precision states; only those
   four are meaningful to ObtainBestPen, so under MUI it is a Cycle over
   them (documented deviation). Order matches the old slider, min..max. */
STATIC CONST LONG PrecisionValue[4] =
{
	PRECISION_EXACT, PRECISION_IMAGE, PRECISION_ICON, PRECISION_GUI
};

STATIC LONG
PrecisionToIndex(LONG Value)
{
	/* Same bucketing as the old display hook. */
	if(Value == PRECISION_EXACT)
		return(0);
	if(Value >= PRECISION_IMAGE && Value < PRECISION_ICON)
		return(1);
	if(Value >= PRECISION_ICON && Value < PRECISION_GUI)
		return(2);
	return(3);
}

/******************************************************************************/

/* Cycle entry arrays are built from the catalog once at startup; MUI keeps
   the pointers, so they are static. */
/* The widest of the cycle-row labels; every such label column is fixed to
   this width so the drop-downs of all sections start at the same X. */
STATIC STRPTR WidestGadLabel;

STATIC STRPTR PageTitles[5];
STATIC STRPTR UsageLabels[4];
STATIC STRPTR LookLabels[4];
STATIC STRPTR StyleLabels[3];
STATIC STRPTR YesNoLabels[3];
STATIC STRPTR MarkerLabels[3];
STATIC STRPTR BackgroundLabels[5];
STATIC STRPTR SelColourLabels[3];
STATIC STRPTR PenNames[8];
STATIC STRPTR PrecisionLabels[5];

STATIC VOID
BuildLabelArrays(VOID)
{
	PageTitles[0] = GetString(MSG_PAGELABEL1_TXT);
	/* The colour controls share the backdrop page, and exist only with
	   allocated pens - so does the half of the title that names them. */
	PageTitles[1] = GetString(GotPens ? MSG_PAGELABEL5_TXT : MSG_PAGELABEL4_TXT);
	PageTitles[2] = GetString(MSG_PAGELABEL2_TXT);
	PageTitles[3] = NULL;

	UsageLabels[0] = GetString(MSG_USAGELABEL1_TXT);
	UsageLabels[1] = GetString(MSG_USAGELABEL2_TXT);
	UsageLabels[2] = GetString(MSG_USAGELABEL3_TXT);
	UsageLabels[3] = NULL;

	LookLabels[0] = GetString(MSG_LOOKLABEL1_TXT);
	LookLabels[1] = GetString(MSG_LOOKLABEL2_TXT);
	LookLabels[2] = GetString(MSG_LOOKLABEL3_TXT);
	LookLabels[3] = NULL;

	StyleLabels[0] = GetString(MSG_SEPARATOR_STYLE1_TXT);
	StyleLabels[1] = GetString(MSG_SEPARATOR_STYLE2_TXT);
	StyleLabels[2] = NULL;

	/* Yes first. Everything that reads or writes one of these cycles goes
	   through YesNoIdx/YesNoOn, so this is the only place the order is
	   decided. The Separator and Submenu marker cycles are NOT Yes/No -
	   their two entries are named states and keep the plain order. */
	YesNoLabels[0] = GetString(MSG_YES_TXT);
	YesNoLabels[1] = GetString(MSG_NO_TXT);
	YesNoLabels[2] = NULL;

	/* Not Yes/No: the choice is between the character the application
	   drew for itself and the image MagicMenu substitutes. */
	MarkerLabels[0] = GetString(MSG_MARKER_TEXT_TXT);
	MarkerLabels[1] = GetString(MSG_MARKER_REAL_TXT);
	MarkerLabels[2] = NULL;

	/* The four states misc.c's CreateBackgroundCover actually has. */
	BackgroundLabels[0] = GetString(MSG_BG_COLOUR_TXT);
	BackgroundLabels[1] = GetString(MSG_BG_SEE_TXT);
	BackgroundLabels[2] = GetString(MSG_BG_IMAGE_TXT);
	BackgroundLabels[3] = GetString(MSG_BG_SEEIMAGE_TXT);
	BackgroundLabels[4] = NULL;

	/* Not Yes/No: one entry names what happens, the other names the pen
	   that does it - which is the only way the user finds out that this
	   row and the pen cycle below are connected. Plain order, so these
	   two cycles do NOT go through YesNoIdx/YesNoOn. */
	SelColourLabels[0] = GetString(MSG_SEL_HIGHLIGHTED_TXT);
	SelColourLabels[1] = GetString(MSG_SEL_FILLPEN_TXT);
	SelColourLabels[2] = NULL;

	PenNames[0] = GetString(MSG_BRIGHT_EDGES_TXT);
	PenNames[1] = GetString(MSG_DARK_EDGES_TXT);
	PenNames[2] = GetString(MSG_BACKGROUND_TXT);
	PenNames[3] = GetString(MSG_TEXT_TXT);
	PenNames[4] = GetString(MSG_SELECTED_TEXT_TXT);
	PenNames[5] = GetString(MSG_SELECTED_BACKGROUND_TXT);
	PenNames[6] = GetString(MSG_SHADOW_TXT);
	PenNames[7] = NULL;

	{
		STATIC CONST ULONG ids[] =
		{
			MSG_USAGE_GAD, MSG_LOOK_GAD, MSG_DELAY_GAD,
			MSG_CENTER_GAD, MSG_SEPARATOR_STYLE_GAD,
			MSG_MARK_SUBMENUS_GAD, MSG_DOUBLE_BORDERS_GAD,
			MSG_DRAW_FRAME_GAD, MSG_CAST_DROP_SHADOWS_GAD,
			MSG_BACKFILL_GAD,
			MSG_SHADOW_DISTANCE_GAD, MSG_SHADOW_INTENSITY_GAD
		};
		LONG i;

		WidestGadLabel = GetString(ids[0]);

		for(i = 1 ; i < (LONG)(sizeof(ids) / sizeof(ids[0])) ; i++)
		{
			STRPTR t = GetString(ids[i]);

			if((LONG)strlen(t) > (LONG)strlen(WidestGadLabel))
				WidestGadLabel = t;
		}
	}

	PrecisionLabels[0] = GetString(MSG_PRECISION1_TXT);
	PrecisionLabels[1] = GetString(MSG_PRECISION2_TXT);
	PrecisionLabels[2] = GetString(MSG_PRECISION3_TXT);
	PrecisionLabels[3] = GetString(MSG_PRECISION4_TXT);
	PrecisionLabels[4] = NULL;
}

/******************************************************************************/

STATIC Object *
MakeCheck(CONST_STRPTR Label)
{
	Object *o = MUI_MakeObject(MUIO_Checkmark, (ULONG)Label);

	if(o)
		set(o, MUIA_CycleChain, TRUE);

	return(o);
}

STATIC Object *
MakeCycle(CONST_STRPTR Label, STRPTR *Entries)
{
	Object *o = MUI_MakeObject(MUIO_Cycle, (ULONG)Label, (ULONG)Entries);

	if(o)
		set(o, MUIA_CycleChain, TRUE);

	return(o);
}

STATIC Object *
MakeString(CONST_STRPTR Label, LONG MaxLen)
{
	Object *o = MUI_MakeObject(MUIO_String, (ULONG)Label, MaxLen);

	if(o)
		set(o, MUIA_CycleChain, TRUE);

	return(o);
}

STATIC Object *
MakeButton(CONST_STRPTR Label)
{
	Object *o = MUI_MakeObject(MUIO_Button, (ULONG)Label);

	if(o)
		set(o, MUIA_CycleChain, TRUE);

	return(o);
}

/* Catalog gadget labels carry a trailing colon (they used to sit left of
   the gadget); with the checkmark-first layout the text follows the mark,
   so the colon comes off. Copies live in a small arena because catalog
   strings must not be modified in place. */
STATIC UBYTE NoColonArena[2048];
STATIC LONG NoColonUsed;

STATIC STRPTR
NoColon(ULONG ID)
{
	STRPTR s = GetString(ID);
	LONG len = strlen(s);
	STRPTR out;

	if(len > 0 && s[len - 1] == ':')
		len--;
	else
		return(s);

	if(NoColonUsed + len + 1 > (LONG)sizeof(NoColonArena))
		return(s);	/* arena full - keep the colon rather than fail */

	out = (STRPTR)&NoColonArena[NoColonUsed];
	CopyMem(s, out, len);
	out[len] = '\0';
	NoColonUsed += len + 1;

	return(out);
}

/* MUI renders \33b as "bold from here on", so a heading only has to
   carry the escape. Shares NoColon's arena - both build short strings
   that live as long as the GUI does. */
STATIC STRPTR
Bold(STRPTR text)
{
	LONG len = strlen(text);
	STRPTR out;

	if(NoColonUsed + len + 3 > (LONG)sizeof(NoColonArena))
		return(text);	/* arena full - plain rather than nothing */

	out = (STRPTR)&NoColonArena[NoColonUsed];
	out[0] = '\033';
	out[1] = 'b';
	CopyMem(text, out + 2, len);
	out[len + 2] = '\0';
	NoColonUsed += len + 3;

	return(out);
}

/* Right-aligned label in a column fixed to the widest cycle label, so the
   drop-downs of the menu grid and the General section line up. */
STATIC Object *
GadLabel(CONST_STRPTR Text)
{
	return(TextObject,
		MUIA_Text_Contents, (ULONG)Text,
		MUIA_Text_PreParse, (ULONG)"\33r",
		MUIA_FixWidthTxt,   (ULONG)WidestGadLabel,
		MUIA_Weight,        0,
	End);
}

/* Slider subclass whose only job is to render position 0 as "Off". A
   printf format cannot say that, and MUIM_Numeric_Stringify is the
   documented hook for it (Numeric class, V11 - safely below the V19
   floor). The millisecond format is deliberately not localised, because
   a printf format is not prose and a mistyped one would corrupt the
   display. The returned string only has to live until the next call,
   so per-instance storage is enough. */
STATIC struct MUI_CustomClass *DelayClass;

struct DelayData
{
	UBYTE dd_Buf[16];
};

STATIC ULONG SAVEDS __ASM
DelayDispatch(REG(a0, struct IClass *cl), REG(a2, Object *obj), REG(a1, Msg msg))
{
	if(msg->MethodID == MUIM_Numeric_Stringify)
	{
		LONG v = ((struct MUIP_Numeric_Stringify *)msg)->value;

		if(v <= 0)
			return((ULONG)GetString(MSG_DELAY_OFF_TXT));
		else
		{
			struct DelayData *dd = INST_DATA(cl, obj);

			SPrintf((STRPTR)dd->dd_Buf, (STRPTR)"%ld ms",
				v * MMP_DELAY_UNIT_MS);

			return((ULONG)dd->dd_Buf);
		}
	}

	return(DoSuperMethodA(cl, obj, msg));
}

STATIC Object *
ShadowSlider(ULONG labelID, LONG lo, LONG hi)
{
	return((Object *)MUI_MakeObject(MUIO_Slider,
		(ULONG)GetString(labelID), lo, hi));
}

STATIC Object *
DelaySlider(VOID)
{
	if(!DelayClass)
		return(NULL);

	return(NewObject(DelayClass->mcc_Class, NULL,
		MUIA_Numeric_Min,    0,
		MUIA_Numeric_Max,    MMP_DELAY_MAX,
		MUIA_Numeric_Value,  0,
		MUIA_CycleChain,     TRUE,
	TAG_DONE));
}

/* Checkmark FIRST, label after it. Stacked in a column the marks align
   automatically, because every checkmark has the same fixed width. */
#define CheckRow(var, msgid) \
	Child, HGroup, \
		MUIA_Group_HorizSpacing, 4, \
		Child, (var) = MakeCheck(NoColon(msgid)), \
		Child, LLabel1(NoColon(msgid)), \
		Child, HVSpace, \
	End

/* Yes sits at index 0 of a Yes/No cycle, so the index is the inverse of
   the state it shows. */
#define YesNoIdx(state) ((state) ? 0 : 1)
#define YesNoOn(idx)    ((idx) == 0)

/* One empty row of a ColGroup(3), used to separate groups of settings. */
#define GapRow(h) \
	Child, VSpace(h), \
	Child, VSpace(h), \
	Child, VSpace(h)

/* The same, but centred in its cell (used under the menu-mode columns). */
#define CheckRowC(var, msgid) \
	Child, HGroup, \
		MUIA_Group_HorizSpacing, 4, \
		Child, HVSpace, \
		Child, (var) = MakeCheck(NoColon(msgid)), \
		Child, LLabel1(Bold(NoColon(msgid))), \
		Child, HVSpace, \
	End

/******************************************************************************/

/* The first six editable pens are contiguous in MMPrefs and indexed as an
   array; the shadow pen was appended at the end of the struct (see
   prefs.h, which explains why) so it is resolved explicitly. */
#define PEN_SHADOW 6

STATIC struct ColorWheelRGB *
PenColour(struct MMPrefs *p, LONG which)
{
	if(which == PEN_SHADOW)
		return((struct ColorWheelRGB *)&p->mmp_ShadowCol);

	return(&((struct ColorWheelRGB *)&p->mmp_LightEdge)[which]);
}

/* Same clamping the commodity applies (misc.c): a configuration written
   before 3.0 leaves these fields at zero and must show the defaults. */
STATIC UBYTE
ShadowDistanceOf(struct MMPrefs *p, BOOL PopUp)
{
	UBYTE d = PopUp ? p->mmp_PUShadowDist : p->mmp_PDShadowDist;

	if(d < MMP_SHADOW_DIST_MIN || d > MMP_SHADOW_DIST_MAX)
		d = p->mmp_ShadowDistance;

	if(d < MMP_SHADOW_DIST_MIN || d > MMP_SHADOW_DIST_MAX)
		d = MMP_SHADOW_DIST_DEFAULT;

	return(d);
}

/* The same derivation misc.c BackgroundMode() applies, minus the
   BackFillBM degradation - the editor has no loaded bitmap and must show
   what was configured, not what a missing file would fall back to. */
STATIC UBYTE
BackgroundModeOf(struct MMPrefs *p, BOOL PopUp)
{
	UBYTE m = PopUp ? p->mmp_PUBackground : p->mmp_PDBackground;

	if(m >= MMP_BG_COLOUR && m <= MMP_BG_SEEIMAGE)
		return(m);

	if(p->mmp_BackFill[0] != '\0')
		return(p->mmp_TransBackfill ? MMP_BG_SEEIMAGE : MMP_BG_IMAGE);

	if(!p->mmp_Transparency)
		return(MMP_BG_COLOUR);

	if(!PopUp && !p->mmp_PDTransparent)
		return(MMP_BG_COLOUR);

	return(MMP_BG_SEE);
}

STATIC UBYTE
OpenDelayOf(struct MMPrefs *p, BOOL PopUp)
{
	UBYTE d = PopUp ? p->mmp_PUOpenDelay : p->mmp_PDOpenDelay;

	if(d == MMP_DELAY_OFF)
		return(0);

	if(d < MMP_DELAY_MIN || d > MMP_DELAY_MAX)
		return(p->mmp_Delayed ? MMP_DELAY_DEFAULT : 0);

	return(d);
}

/* Editor-side view of the split per-type switches - the same fallback
   the commodity applies (misc.c SplitBool): explicit off/on wins, an
   unwritten field shows the old global switch. Returns the raw cycle
   index. Yes/No cycles run it through YesNoIdx/YesNoOn, where index 0 is
   Yes; the separator cycle uses 0 = Lite, 1 = Bold, and the marker cycle
   0 = Text, 1 = Arrow. */
STATIC ULONG
SplitActive(UBYTE v, BOOL legacy)
{
	if(v == MMP_SPLIT_OFF)
		return(0);

	if(v == MMP_SPLIT_ON)
		return(1);

	return(legacy ? 1 : 0);
}

STATIC UBYTE
ShadowIntensityOf(struct MMPrefs *p, BOOL PopUp)
{
	UBYTE i = PopUp ? p->mmp_PUShadowInt : p->mmp_PDShadowInt;

	if(i < MMP_SHADOW_INT_MIN || i > MMP_SHADOW_INT_MAX)
		i = p->mmp_ShadowIntensity;

	if(i < MMP_SHADOW_INT_MIN || i > MMP_SHADOW_INT_MAX)
		i = MMP_SHADOW_INT_DEFAULT;

	return(i);
}

/* GUI <-> CurrentPrefs synchronisation. gtlayout auto-stored through
   LA_BYTE; under MUI the states are read back explicitly right before
   they are consumed (Test/Save/Use), which is when the old GUI's stores
   became visible to the outside anyway. */

STATIC VOID
GuiFromPrefs(struct MMPrefs *Prefs)
{
	nnset(PDMode,   MUIA_Cycle_Active, Prefs->mmp_PDMode);
	nnset(PDLook,   MUIA_Cycle_Active, Prefs->mmp_PDLook);
	nnset(PUMode,   MUIA_Cycle_Active, Prefs->mmp_PUMode);
	nnset(PULook,   MUIA_Cycle_Active, Prefs->mmp_PULook);
	nnset(PUCenter, MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PUCenterBox, Prefs->mmp_PUCenter)));

	nnset(PDEnable, MUIA_Selected, (Prefs->mmp_MenuType != MT_POPUP));
	nnset(PUEnable, MUIA_Selected, (Prefs->mmp_MenuType != MT_PULLDOWN));
	nnset(PDSep, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PDSeparatorStyle, Prefs->mmp_SeparatorBarStyle != 0));
	nnset(PUSep, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PUSeparatorStyle, Prefs->mmp_SeparatorBarStyle != 0));
	nnset(BackFillStr, MUIA_String_Contents, (ULONG)Prefs->mmp_BackFill);

	nnset(PDCenter,  MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PDCenterBox, FALSE)));
	nnset(PDMarkSub, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PDMarkSub, Prefs->mmp_MarkSub));
	nnset(PUMarkSub, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PUMarkSub, Prefs->mmp_MarkSub));
	nnset(PDDbl,     MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PDDblBorder, Prefs->mmp_DblBorder)));
	nnset(PUDbl,     MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PUDblBorder, Prefs->mmp_DblBorder)));
	if(MenNonBlockingObj)
		nnset(MenNonBlockingObj, MUIA_Menuitem_Checked, Prefs->mmp_NonBlocking);
	if(MenVerifyPatchesObj)
		nnset(MenVerifyPatchesObj, MUIA_Menuitem_Checked, Prefs->mmp_VerifyPatches);
	if(MenFixPatchesObj)
		nnset(MenFixPatchesObj, MUIA_Menuitem_Checked, Prefs->mmp_FixPatches);

	nnset(PDShadowDist, MUIA_Numeric_Value, ShadowDistanceOf(Prefs, FALSE));
	nnset(PUShadowDist, MUIA_Numeric_Value, ShadowDistanceOf(Prefs, TRUE));
	nnset(PDShadowInt,  MUIA_Numeric_Value, ShadowIntensityOf(Prefs, FALSE));
	nnset(PUShadowInt,  MUIA_Numeric_Value, ShadowIntensityOf(Prefs, TRUE));
	nnset(PDDelaySl,    MUIA_Numeric_Value, OpenDelayOf(Prefs, FALSE));
	nnset(PUDelaySl,    MUIA_Numeric_Value, OpenDelayOf(Prefs, TRUE));
	nnset(PDFrames,  MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PDDrawFrames, Prefs->mmp_DrawFrames)));
	nnset(PUFrames,  MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PUDrawFrames, Prefs->mmp_DrawFrames)));
	nnset(PDShadows, MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PDCastShadows, Prefs->mmp_CastShadows)));
	nnset(PUShadows, MUIA_Cycle_Active, YesNoIdx(SplitActive(Prefs->mmp_PUCastShadows, Prefs->mmp_CastShadows)));
	nnset(PDBackground, MUIA_Cycle_Active, BackgroundModeOf(Prefs, FALSE) - MMP_BG_COLOUR);
	nnset(PUBackground, MUIA_Cycle_Active, BackgroundModeOf(Prefs, TRUE) - MMP_BG_COLOUR);
	nnset(PDSelColour, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PDSelColour, Prefs->mmp_TransHighlight));
	nnset(PUSelColour, MUIA_Cycle_Active, SplitActive(Prefs->mmp_PUSelColour, Prefs->mmp_TransHighlight));

	nnset(KCEnabled, MUIA_Selected, Prefs->mmp_KCEnabled);
	nnset(KCGoTop,   MUIA_Selected, Prefs->mmp_KCGoTop);
	nnset(KCRAltRCommand, MUIA_Selected, Prefs->mmp_KCRAltRCommand);
	nnset(KCKeyStr, MUIA_String_Contents, (ULONG)Prefs->mmp_KCKeyStr);

	if(GotPens)
	{
		nnset(WhichPenObj, MUIA_Cycle_Active, WhichPen);
		nnset(ColorAdj, MUIA_Coloradjust_RGB, (ULONG)PenColour(Prefs, WhichPen));
		nnset(PrecisionObj, MUIA_Cycle_Active, PrecisionToIndex(Prefs->mmp_Precision));
		nnset(PreferScreenColours, MUIA_Selected, Prefs->mmp_PreferScreenColours);

		UpdateSample(Prefs);
		MUIGUI_RefreshSample();
	}
}

STATIC VOID UpdateDependencies(VOID);

STATIC VOID
GuiFromPrefsAndDeps(struct MMPrefs *Prefs)
{
	GuiFromPrefs(Prefs);
	UpdateDependencies();
}

/* What the old single-valued field should say, given the two per-type
   values that replaced it. Only enabled menu types get a vote: the
   disabled column is ghosted, so its value is whatever the user last left
   there and must not decide what a 2.x commodity or the frozen GT editor
   sees. With both types off - which the editor prevents - fall back to
   either. */
STATIC BOOLEAN
LegacyMirror(UBYTE pdValue, UBYTE puValue)
{
	ULONG pdOn = 0, puOn = 0, kcOn = 0;

	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	/* Keyboard menus render through the pull-down column, so it counts
	   even with the pull-down menu type off - the same pdLive term
	   UpdateDependencies uses. */
	if(kcOn)
		pdOn = TRUE;

	if(!pdOn && !puOn)
		pdOn = puOn = TRUE;

	return((pdOn && pdValue == MMP_SPLIT_ON) ||
		(puOn && puValue == MMP_SPLIT_ON));
}

/* LegacyMirror's counterpart for settings that carry a value rather than
   a state. */
STATIC UBYTE
LegacyValue(UBYTE pdValue, UBYTE puValue)
{
	ULONG pdOn = 0, puOn = 0, kcOn = 0;

	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	if(kcOn)
		pdOn = TRUE;

	return((pdOn || !puOn) ? pdValue : puValue);
}

STATIC VOID
PrefsFromGui(struct MMPrefs *Prefs)
{
	ULONG v;
	STRPTR s;

	get(PDMode, MUIA_Cycle_Active, &v);   Prefs->mmp_PDMode = v;
	get(PDLook, MUIA_Cycle_Active, &v);   Prefs->mmp_PDLook = v;
	get(PUMode, MUIA_Cycle_Active, &v);   Prefs->mmp_PUMode = v;
	get(PULook, MUIA_Cycle_Active, &v);   Prefs->mmp_PULook = v;
	/* Split switches store explicit off/on; the old global fields are
	   kept written (any-on, or the pop-up side for the separator) so
	   the frozen GT editor and older commodities see something
	   sensible. */
	get(PUCenter, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUCenterBox = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	/* Centring never existed for pull-down boxes, so this legacy field
	   mirrors the pop-up column alone. */
	Prefs->mmp_PUCenter = YesNoOn(v);

	{
		ULONG pd = 0, pu = 0;

		get(PDEnable, MUIA_Selected, &pd);
		get(PUEnable, MUIA_Selected, &pu);

		if(pd && !pu)
			Prefs->mmp_MenuType = MT_PULLDOWN;
		else if(pu && !pd)
			Prefs->mmp_MenuType = MT_POPUP;
		else
			Prefs->mmp_MenuType = MT_AUTO;
	}
	get(PDSep, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDSeparatorStyle = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUSep, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUSeparatorStyle = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_SeparatorBarStyle = LegacyMirror(Prefs->mmp_PDSeparatorStyle,
		Prefs->mmp_PUSeparatorStyle);
	get(BackFillStr, MUIA_String_Contents, &s);
	strncpy(Prefs->mmp_BackFill, s, sizeof(Prefs->mmp_BackFill) - 1);
	Prefs->mmp_BackFill[sizeof(Prefs->mmp_BackFill) - 1] = '\0';

	get(PDCenter, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDCenterBox = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PDMarkSub, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDMarkSub = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUMarkSub, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUMarkSub = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_MarkSub = LegacyMirror(Prefs->mmp_PDMarkSub, Prefs->mmp_PUMarkSub);
	get(PDDbl, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDDblBorder = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUDbl, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUDblBorder = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_DblBorder = LegacyMirror(Prefs->mmp_PDDblBorder, Prefs->mmp_PUDblBorder);
	if(MenNonBlockingObj)
	{
		get(MenNonBlockingObj, MUIA_Menuitem_Checked, &v);
		Prefs->mmp_NonBlocking = v;
	}
	if(MenVerifyPatchesObj)
	{
		get(MenVerifyPatchesObj, MUIA_Menuitem_Checked, &v);
		Prefs->mmp_VerifyPatches = v;
	}
	if(MenFixPatchesObj)
	{
		get(MenFixPatchesObj, MUIA_Menuitem_Checked, &v);
		Prefs->mmp_FixPatches = v;
	}

	get(PDShadowDist, MUIA_Numeric_Value, &v);  Prefs->mmp_PDShadowDist = v;
	get(PUShadowDist, MUIA_Numeric_Value, &v);  Prefs->mmp_PUShadowDist = v;
	get(PDShadowInt,  MUIA_Numeric_Value, &v);  Prefs->mmp_PDShadowInt = v;
	get(PUShadowInt,  MUIA_Numeric_Value, &v);  Prefs->mmp_PUShadowInt = v;

	/* The pre-3.0 globals a 2.x commodity still reads. A value cannot be
	   OR-ed the way a switch can, so the enabled column decides, with the
	   pull-down side winning when both are on. */
	Prefs->mmp_ShadowDistance = LegacyValue(Prefs->mmp_PDShadowDist, Prefs->mmp_PUShadowDist);
	Prefs->mmp_ShadowIntensity = LegacyValue(Prefs->mmp_PDShadowInt, Prefs->mmp_PUShadowInt);

	get(PDDelaySl, MUIA_Numeric_Value, &v);
	Prefs->mmp_PDOpenDelay = v ? v : MMP_DELAY_OFF;
	get(PUDelaySl, MUIA_Numeric_Value, &v);
	Prefs->mmp_PUOpenDelay = v ? v : MMP_DELAY_OFF;

	/* What the frozen GT editor and an older commodity understand:
	   "some delay is on". Keeping the old switch written means a config
	   saved here still means something sensible to them. */
	Prefs->mmp_Delayed = (Prefs->mmp_PDOpenDelay != MMP_DELAY_OFF ||
		Prefs->mmp_PUOpenDelay != MMP_DELAY_OFF);
	get(PDFrames, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDDrawFrames = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUFrames, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUDrawFrames = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_DrawFrames = LegacyMirror(Prefs->mmp_PDDrawFrames, Prefs->mmp_PUDrawFrames);
	get(PDShadows, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDCastShadows = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUShadows, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUCastShadows = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_CastShadows = LegacyMirror(Prefs->mmp_PDCastShadows, Prefs->mmp_PUCastShadows);
	get(PDBackground, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDBackground = v + MMP_BG_COLOUR;
	get(PUBackground, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUBackground = v + MMP_BG_COLOUR;
	get(PDSelColour, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDSelColour = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUSelColour, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUSelColour = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;

	/* The three pre-3.0 booleans a 2.x commodity still reads, derived
	   back from the two modes. It cannot express every combination -
	   that is the point of replacing them - so this is the closest
	   honest approximation. */
	{
		UBYTE pd = Prefs->mmp_PDBackground, pu = Prefs->mmp_PUBackground;

		Prefs->mmp_Transparency = (pd != MMP_BG_COLOUR || pu != MMP_BG_COLOUR);
		Prefs->mmp_PDTransparent = (pd != MMP_BG_COLOUR);
		Prefs->mmp_TransBackfill = (pd == MMP_BG_SEEIMAGE || pu == MMP_BG_SEEIMAGE);
	}

	Prefs->mmp_TransHighlight = LegacyMirror(Prefs->mmp_PDSelColour, Prefs->mmp_PUSelColour);

	get(KCEnabled, MUIA_Selected, &v);    Prefs->mmp_KCEnabled = v;
	get(KCGoTop, MUIA_Selected, &v);      Prefs->mmp_KCGoTop = v;
	get(KCRAltRCommand, MUIA_Selected, &v); Prefs->mmp_KCRAltRCommand = v;
	get(KCKeyStr, MUIA_String_Contents, &s);
	strncpy(Prefs->mmp_KCKeyStr, s, sizeof(Prefs->mmp_KCKeyStr) - 1);
	Prefs->mmp_KCKeyStr[sizeof(Prefs->mmp_KCKeyStr) - 1] = '\0';

	if(GotPens)
	{
		get(PrecisionObj, MUIA_Cycle_Active, &v);
		Prefs->mmp_Precision = PrecisionValue[v & 3];
		get(PreferScreenColours, MUIA_Selected, &v);
		Prefs->mmp_PreferScreenColours = v;
		/* The pen colours themselves are stored live by the
		   Coloradjust notification. */
	}
}

/******************************************************************************/

/* The colour page edits one pen at a time: the WhichPen cycle selects it,
   Coloradjust edits it, the Bitmap.mui object previews the whole menu. */

VOID
MUIGUI_RefreshSample(VOID)
{
	if(SampleObj && SampleMenu)
	{
		/* Re-setting the bitmap makes Bitmap.mui redraw itself. */
		set(SampleObj, MUIA_Bitmap_Bitmap, (ULONG)SampleMenu);
	}
}

STATIC VOID
HandleWhichPen(VOID)
{
	ULONG v;

	get(WhichPenObj, MUIA_Cycle_Active, &v);
	WhichPen = v;

	nnset(ColorAdj, MUIA_Coloradjust_RGB, (ULONG)PenColour(&CurrentPrefs, WhichPen));
}

STATIC VOID
HandleColorChanged(VOID)
{
	struct ColorWheelRGB *c = PenColour(&CurrentPrefs, WhichPen);
	ULONG *rgb;

	get(ColorAdj, MUIA_Coloradjust_RGB, &rgb);

	c->cw_Red   = rgb[0];
	c->cw_Green = rgb[1];
	c->cw_Blue  = rgb[2];

	UpdateSample(&CurrentPrefs);
	MUIGUI_RefreshSample();
}

/******************************************************************************/

STATIC VOID
HandleGetFile(VOID)
{
	struct FileRequester *FileRequester;

	if(FileRequester = AllocAslRequestTags(ASL_FileRequest, TAG_DONE))
	{
		TEXT file[108], drawer[MAX_FILENAME_LENGTH - sizeof(file)];
		struct Window *AslWin = NULL;
		STRPTR cur;

		get(BackFillStr, MUIA_String_Contents, &cur);

		strncpy(drawer, cur, sizeof(drawer) - 1);
		drawer[sizeof(drawer) - 1] = '\0';
		*FilePart(drawer) = 0;
		strncpy(file, FilePart(cur), sizeof(file) - 1);
		file[sizeof(file) - 1] = '\0';

		set(App, MUIA_Application_Sleep, TRUE);

		/* Anchor the requester to our own window, so it follows the
		   editor onto the custom screen edit.c opens when AllocatePens
		   fails. Without it ASL uses the default public screen and the
		   requester opens behind us. A NULL window is the ASL default,
		   so the get() failing costs nothing. */
		get(Win, MUIA_Window_Window, &AslWin);

		if(AslRequestTags(FileRequester,
			ASLFR_InitialFile,   (ULONG)file,
			ASLFR_InitialDrawer, (ULONG)drawer,
			ASLFR_Window,        (ULONG)AslWin,
			ASLFR_Flags1,        FRF_DOPATTERNS | FRF_REJECTICONS,
		TAG_DONE))
		{
			UBYTE LocalBuffer[MAX_FILENAME_LENGTH];

			strncpy(LocalBuffer, FileRequester->fr_Drawer, sizeof(LocalBuffer) - 1);
			LocalBuffer[sizeof(LocalBuffer) - 1] = '\0';

			if(AddPart(LocalBuffer, FileRequester->fr_File, sizeof(LocalBuffer)))
				set(BackFillStr, MUIA_String_Contents, (ULONG)LocalBuffer);
		}

		set(App, MUIA_Application_Sleep, FALSE);

		FreeAslRequest(FileRequester);
	}
}

STATIC VOID
HandlePrefsFile(BOOL Saving)
{
	struct FileRequester *FileRequester;

	if(FileRequester = AllocAslRequestTags(ASL_FileRequest, TAG_DONE))
	{
		struct Window *AslWin = NULL;
		LONG Error;

		set(App, MUIA_Application_Sleep, TRUE);

		/* Same reason as HandleGetFile: follow the editor's screen. */
		get(Win, MUIA_Window_Window, &AslWin);

		if(AslRequestTags(FileRequester,
			ASLFR_TitleText, (ULONG)GetString(Saving ? MSG_SAVE_PREFERENCES_TXT : MSG_OPEN_PREFERENCES_TXT),
			ASLFR_Window,    (ULONG)AslWin,
			ASLFR_Flags1,    FRF_DOPATTERNS | (Saving ? FRF_DOSAVEMODE : 0),
		TAG_DONE))
		{
			if(FileRequester->fr_File[0])
			{
				UBYTE LocalBuffer[MAX_FILENAME_LENGTH];

				strncpy(LocalBuffer, FileRequester->fr_Drawer, sizeof(LocalBuffer) - 1);
				LocalBuffer[sizeof(LocalBuffer) - 1] = '\0';

				if(AddPart(LocalBuffer, FileRequester->fr_File, sizeof(LocalBuffer)))
				{
					if(Saving)
					{
						PrefsFromGui(&CurrentPrefs);

						if(Error = WritePrefs(LocalBuffer, &CurrentPrefs))
							ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT, Error);
						else if(CreateIcons)
						{
							/* Driven by the CREATEICONS tooltype
							   (default yes); the runtime menu
							   toggle was retired. */
							AddIcon(LocalBuffer);
						}
					}
					else
					{
						if(Error = ReadPrefs(LocalBuffer, &CurrentPrefs))
							ShowError(MSG_ERROR_READING_PREFERENCES_TXT, Error);
						else
							GuiFromPrefsAndDeps(&CurrentPrefs);
					}
				}
			}
		}

		set(App, MUIA_Application_Sleep, FALSE);

		FreeAslRequest(FileRequester);
	}
}

/******************************************************************************/

STATIC VOID
HandleTest(struct WBStartup *StartupMsg)
{
	/* Start the commodity if it is not running, then push the edited
	   prefs as a test configuration - same protocol as the gtlayout GUI. */
	Forbid();

	if(!FindPort(MMPORT_NAME))
	{
		BPTR In, Out;

		Permit();

		if(In = Open("NIL:", MODE_NEWFILE))
		{
			if(Out = Open("NIL:", MODE_NEWFILE))
			{
				if(StartupMsg && !Cli())
					AttachCLI(StartupMsg);

				SystemTags("MagicMenu",
					SYS_Input,  In,
					SYS_Output, Out,
					SYS_Asynch, TRUE,
					NP_Name,    "MagicMenu",
				TAG_DONE);
			}
			else
				Close(In);
		}
	}
	else
		Permit();

	PrefsFromGui(&CurrentPrefs);
	/* Only the FIRST Test may capture what to restore - a later one would
	   capture the previous test's settings and Cancel would then restore
	   those. RID_Use/RID_Save clear the flag when the settings become
	   permanent. */
	if(!TestPrefsValid)
		TestPrefsValid = AskPrefs(&TestPrefs, NULL);
	NewPrefs(&CurrentPrefs);
}

/******************************************************************************/

/* Menu strings use the GadTools shortcut convention "X\0Label": the
   first character is the keyboard shortcut and the real label starts past
   the embedded NUL. gtlayout understood this natively; for MUI the two
   halves are split - the leading one-char string IS the shortcut. */
STATIC STRPTR
MenuTitle(ULONG ID)
{
	STRPTR s = GetString(ID);

	if(s[0] != '\0' && s[1] == '\0')
		return(s + 2);

	return(s);
}

STATIC STRPTR
MenuShortcut(ULONG ID)
{
	STRPTR s = GetString(ID);

	if(s[0] != '\0' && s[1] == '\0')
		return(s);

	return(NULL);
}

STATIC Object *
BuildMenus(VOID)
{
	return(MenustripObject,
		Child, MenuObjectT(GetString(MSG_PROJECT_TITLE_MEN)),
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_OPEN_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_OPEN_MEN),
				MUIA_UserData, RID_MenOpen,
			End,
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_SAVE_AS_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_SAVE_AS_MEN),
				MUIA_UserData, RID_MenSaveAs,
			End,
			Child, MenuitemObject, MUIA_Menuitem_Title, (ULONG)NM_BARLABEL, End,
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_ABOUT_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_ABOUT_MEN),
				MUIA_UserData, RID_MenAbout,
			End,
			Child, MenuitemObject, MUIA_Menuitem_Title, (ULONG)NM_BARLABEL, End,
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_QUIT_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_QUIT_MEN),
				MUIA_UserData, RID_Cancel,
			End,
		End,
		Child, MenuObjectT(GetString(MSG_EDIT_TITLE_MEN)),
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_RESET_TO_DEFAULTS_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_RESET_TO_DEFAULTS_MEN),
				MUIA_UserData, RID_MenReset,
			End,
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_LAST_SAVED_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_LAST_SAVED_MEN),
				MUIA_UserData, RID_MenLastSaved,
			End,
			Child, MenuitemObject,
				MUIA_Menuitem_Title, (ULONG)MenuTitle(MSG_RESTORE_MEN),
				MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(MSG_RESTORE_MEN),
				MUIA_UserData, RID_MenRestore,
			End,
		End,
		Child, MenuObjectT(GetString(MSG_SETTINGS_TITLE_MEN)),
			Child, MenNonBlockingObj = MenuitemObject,
				MUIA_Menuitem_Title,   (ULONG)NoColon(MSG_NON_BLOCKING_GAD),
				MUIA_Menuitem_Checkit, TRUE,
				MUIA_Menuitem_Checked, CurrentPrefs.mmp_NonBlocking,
				MUIA_Menuitem_Toggle,  TRUE,
			End,
			Child, MenuitemObject, MUIA_Menuitem_Title, (ULONG)NM_BARLABEL, End,
			Child, MenVerifyPatchesObj = MenuitemObject,
				MUIA_Menuitem_Title,   (ULONG)NoColon(MSG_VERIFY_PATCHES_GAD),
				MUIA_Menuitem_Checkit, TRUE,
				MUIA_Menuitem_Checked, CurrentPrefs.mmp_VerifyPatches,
				MUIA_Menuitem_Toggle,  TRUE,
			End,
			Child, MenFixPatchesObj = MenuitemObject,
				MUIA_Menuitem_Title,   (ULONG)NoColon(MSG_FIX_PATCHES_GAD),
				MUIA_Menuitem_Checkit, TRUE,
				MUIA_Menuitem_Checked, CurrentPrefs.mmp_FixPatches,
				MUIA_Menuitem_Toggle,  TRUE,
			End,
		End,
	End);
}

/******************************************************************************/

STATIC Object *
BuildLookPage(VOID)
{
	/* Every setting exists once per menu type, in that type's column.
	   The old three-way "Type" cycle is expressed as the two enable
	   checkmarks heading the columns: both on is the old
	   position-dependent setting, exactly one on forces that menu type.
	   The mapping is GUI-only - storage still holds MT_PULLDOWN /
	   MT_POPUP / MT_AUTO. (Variant C of the declutter round still
	   applies: Verify/Fix patches live in the Settings menu.) */
	return(VGroup,
		Child, VSpace(5),
		Child, ColGroup(3),
			Child, HVSpace,
			CheckRowC(PDEnable, MSG_PULL_DOWN_GROUP_TXT),
			CheckRowC(PUEnable, MSG_POP_UP_GROUP_TXT),
			/* Ordered by how often it is worth touching: the two rows
			   that decide the overall shape of a menu, then how the
			   button behaves, then the detail work, then the shadow
			   block. GapRow keeps those groups apart - a ColGroup(3)
			   needs three cells to make one row. */
			Child, GadLabel(GetString(MSG_LOOK_GAD)),
			Child, PDLook = MakeCycle(GetString(MSG_LOOK_GAD), LookLabels),
			Child, PULook = MakeCycle(GetString(MSG_LOOK_GAD), LookLabels),
			Child, GadLabel(GetString(MSG_DOUBLE_BORDERS_GAD)),
			Child, PDDbl = MakeCycle(GetString(MSG_DOUBLE_BORDERS_GAD), YesNoLabels),
			Child, PUDbl = MakeCycle(GetString(MSG_DOUBLE_BORDERS_GAD), YesNoLabels),
			Child, GadLabel(GetString(MSG_USAGE_GAD)),
			Child, PDMode = MakeCycle(GetString(MSG_USAGE_GAD), UsageLabels),
			Child, PUMode = MakeCycle(GetString(MSG_USAGE_GAD), UsageLabels),
			Child, GadLabel(GetString(MSG_DELAY_GAD)),
			Child, PDDelaySl = DelaySlider(),
			Child, PUDelaySl = DelaySlider(),
			GapRow(5),
			Child, GadLabel(GetString(MSG_DRAW_FRAME_GAD)),
			Child, PDFrames = MakeCycle(GetString(MSG_DRAW_FRAME_GAD), YesNoLabels),
			Child, PUFrames = MakeCycle(GetString(MSG_DRAW_FRAME_GAD), YesNoLabels),
			Child, GadLabel(GetString(MSG_SEPARATOR_STYLE_GAD)),
			Child, PDSep = MakeCycle(GetString(MSG_SEPARATOR_STYLE_GAD), StyleLabels),
			Child, PUSep = MakeCycle(GetString(MSG_SEPARATOR_STYLE_GAD), StyleLabels),
			Child, GadLabel(GetString(MSG_MARK_SUBMENUS_GAD)),
			Child, PDMarkSub = MakeCycle(GetString(MSG_MARK_SUBMENUS_GAD), MarkerLabels),
			Child, PUMarkSub = MakeCycle(GetString(MSG_MARK_SUBMENUS_GAD), MarkerLabels),
			Child, GadLabel(GetString(MSG_CENTER_GAD)),
			Child, PDCenter = MakeCycle(GetString(MSG_CENTER_GAD), YesNoLabels),
			Child, PUCenter = MakeCycle(GetString(MSG_CENTER_GAD), YesNoLabels),
			GapRow(5),
			Child, GadLabel(GetString(MSG_CAST_DROP_SHADOWS_GAD)),
			Child, PDShadows = MakeCycle(GetString(MSG_CAST_DROP_SHADOWS_GAD), YesNoLabels),
			Child, PUShadows = MakeCycle(GetString(MSG_CAST_DROP_SHADOWS_GAD), YesNoLabels),
			Child, GadLabel(GetString(MSG_SHADOW_DISTANCE_GAD)),
			Child, PDShadowDist = ShadowSlider(MSG_SHADOW_DISTANCE_GAD,
				MMP_SHADOW_DIST_MIN, MMP_SHADOW_DIST_MAX),
			Child, PUShadowDist = ShadowSlider(MSG_SHADOW_DISTANCE_GAD,
				MMP_SHADOW_DIST_MIN, MMP_SHADOW_DIST_MAX),
			Child, GadLabel(GetString(MSG_SHADOW_INTENSITY_GAD)),
			Child, PDShadowInt = ShadowSlider(MSG_SHADOW_INTENSITY_GAD,
				MMP_SHADOW_INT_MIN, MMP_SHADOW_INT_MAX),
			Child, PUShadowInt = ShadowSlider(MSG_SHADOW_INTENSITY_GAD,
				MMP_SHADOW_INT_MIN, MMP_SHADOW_INT_MAX),
		End,
	End);
}

/* The colour controls, folded into the lower half of the Backdrop page.
   The wheel is Coloradjust's interior and fills whatever rectangle the
   object gets, so a free-sized object can never guarantee a circle; the
   gtlayout GUI solved it the same way, with an exact square tied to the
   sample height. Coloradjust stacks its R/G/B rows on top of the wheel
   row, so the fixed width is biased down against the fixed height to
   leave the wheel region itself square-ish.

   The clamps are lower than they were on the standalone page: this page
   now carries the backdrop rows above, and the window must not grow
   taller for it. */
STATIC Object *
ColourHalf(VOID)
{
	LONG cah = SampleMenuHeight * 2;
	LONG caw;

	if(cah < 110) cah = 110;
	if(cah > 165) cah = 165;

	caw = cah - 5;

	return(VGroup,
		Child, HGroup,
			Child, HVSpace,
			Child, VGroup,
				Child, HVSpace,
				Child, CLabel(GetString(MSG_PREVIEW_TXT)),
				Child, VSpace(5),
				Child, SampleObj = BitmapObject,
					MUIA_Bitmap_Bitmap,     (ULONG)SampleMenu,
					MUIA_Bitmap_Width,      SampleMenuWidth,
					MUIA_Bitmap_Height,     SampleMenuHeight,
					/* Everything the demo image does not draw carries
					   colour index 0, and edit.c's Mapping[] leaves that
					   index at pen 0 - so the fifth of the picture that
					   is meant to be "around the menus" arrived as a
					   solid block of whatever pen 0 happens to be. Let
					   the page show through it instead. */
					MUIA_Bitmap_Transparent, 0,
					MUIA_FixWidth,          SampleMenuWidth,
					MUIA_FixHeight,         SampleMenuHeight,
				End,
				Child, HGroup,
					MUIA_Group_HorizSpacing, 4,
					Child, Label1(GetString(MSG_PEN_FOR_GAD)),
					Child, WhichPenObj = MakeCycle(NULL, PenNames),
					/* An empty text fixed to the label's own width, so
					   the cycle stays centred under the preview instead
					   of being pushed right by the label. */
					Child, TextObject,
						MUIA_Text_Contents, (ULONG)"",
						MUIA_FixWidthTxt,   (ULONG)GetString(MSG_PEN_FOR_GAD),
						MUIA_Weight,        0,
					End,
				End,
				Child, HVSpace,
			End,
			Child, HVSpace,
			Child, ColorAdj = ColoradjustObject,
				MUIA_FixWidth,  caw,
				MUIA_FixHeight, cah,
			End,
			Child, HVSpace,
		End,
		Child, VSpace(10),
		Child, ColGroup(2),
			Child, GadLabel(GetString(MSG_PRECISION_GAD)),
			Child, HGroup,
				Child, PrecisionObj = MakeCycle(GetString(MSG_PRECISION_GAD), PrecisionLabels),
				Child, HSpace(10),
				Child, PreferScreenColours = MakeCheck(NoColon(MSG_PREFER_SCREEN_COLOURS_GAD)),
				Child, LLabel1(NoColon(MSG_PREFER_SCREEN_COLOURS_GAD)),
			End,
		End,
	End);
}

STATIC Object *
BuildBackdropColoursPage(VOID)
{
	/* Three of the four switches this page used to have were one choice
	   wearing three hats: misc.c CreateBackgroundCover has exactly four
	   outcomes and they encoded those, with most of their eight
	   combinations unreachable or inert. One cycle per menu type says the
	   same thing and cannot express a state that does nothing. */
	return(VGroup,
		Child, VSpace(5),
		Child, ColGroup(3),
			Child, HVSpace,
			Child, CLabel(Bold(GetString(MSG_PULL_DOWN_GROUP_TXT))),
			Child, CLabel(Bold(GetString(MSG_POP_UP_GROUP_TXT))),
			Child, GadLabel(GetString(MSG_BACKGROUND_GAD)),
			Child, PDBackground = MakeCycle(GetString(MSG_BACKGROUND_GAD), BackgroundLabels),
			Child, PUBackground = MakeCycle(GetString(MSG_BACKGROUND_GAD), BackgroundLabels),
			Child, GadLabel(GetString(MSG_SELCOLOUR_GAD)),
			Child, PDSelColour = MakeCycle(GetString(MSG_SELCOLOUR_GAD), SelColourLabels),
			Child, PUSelColour = MakeCycle(GetString(MSG_SELCOLOUR_GAD), SelColourLabels),
		End,
		Child, VSpace(5),
		/* Its own ColGroup(2) rather than a row of the grid above: the
		   file is shared by both columns, so it must not sit in one of
		   them. GadLabel fixes every label to the same width whichever
		   group it is in, so the string gadget still starts exactly
		   where the cycles above it do. */
		Child, ColGroup(2),
			Child, GadLabel(GetString(MSG_BACKFILL_GAD)),
			Child, HGroup,
				MUIA_Group_HorizSpacing, 2,
				Child, BackFillStr = MakeString(GetString(MSG_BACKFILL_GAD), 199),
				Child, GetFile = PopButton(MUII_PopFile),
			End,
		End,

		/* The colour half. It exists only with allocated pens, exactly as
		   the separate Colors page did - the sample bitmap and the pen
		   cycle have nothing to show without them. A Group takes its
		   children at construction, so the two halves are stitched with
		   the same conditional-Child idiom the page register uses. */
		GotPens ? Child : TAG_IGNORE, GotPens ? (ULONG)VSpace(20) : 0L,
		GotPens ? Child : TAG_IGNORE, GotPens ? (ULONG)ColourHalf() : 0L,
		Child, HVSpace,
	End);
}

STATIC Object *
BuildKeyboardPage(VOID)
{
	return(VGroup,
		Child, HVSpace,
		Child, HGroup,
			Child, HVSpace,
			Child, VGroup,
				CheckRow(KCEnabled,      MSG_KEYBOARD_CONTROL_ENABLED_GAD),
				CheckRow(KCGoTop,        MSG_MOVE_MOUSE_GAD),
				CheckRow(KCRAltRCommand, MSG_ACTIVATE_WITH_GAD),
				Child, ColGroup(2),
					Child, Label1(GetString(MSG_KEY_SHORTCUT_GAD)),
					Child, KCKeyStr = MakeString(GetString(MSG_KEY_SHORTCUT_GAD), 199),
				End,
			End,
			Child, HVSpace,
		End,
		Child, HVSpace,
		/* The emptiest page is where a note about the whole editor can
		   sit without pushing anything around. Every control in the
		   program carries bubble help and nothing else says so. */
		Child, CLabel(GetString(MSG_HINT_TXT)),
		Child, VSpace(10),
	End);
}


/******************************************************************************/

/* Variant B: the switches have real dependencies in the code that the GUI
   never showed. Ghosting them makes the user SEE what is active in their
   configuration instead of having to know the rules:
     - the whole transparency block only does anything in Multicolour 3D
       (CreateBackgroundCover requires LookMC);
     - the transparency detail switches need the master switch on, and the
       backdrop switch needs a backdrop path;
     - 3D-only decorations are dead in the flat Standard look.
   Plain MUIA_Disabled driven by MUIM_Notify - no new machinery. */
/* Refuse to let the last enabled menu type go: there is no MT_NONE, and
   a configuration with no menus at all is not a configuration (fully
   suspending MagicMenu is what Exchange is for). The checkmark the user
   just cleared simply snaps back on. */
STATIC VOID
EnforceEnable(Object *justCleared, Object *other)
{
	ULONG a = 0, b = 0;

	get(justCleared, MUIA_Selected, &a);
	get(other, MUIA_Selected, &b);

	if(!a && !b)
		nnset(justCleared, MUIA_Selected, TRUE);
}

STATIC VOID
UpdateDependencies(VOID)
{
	ULONG pdLook = 0, puLook = 0, whichPen = 0, pdBg = 0, puBg = 0;
	ULONG pdSh = 0, puSh = 0;
	ULONG preferScreen = 0, pdOn = 0, puOn = 0, kcOn = 0;
	STRPTR backdrop = NULL;
	BOOL anyMC, shadowPenLive, pdLive, wantsImage, pdCover, puCover;
	BOOL pdShadows, puShadows;

	if(!PDLook || !PULook)
		return;

	get(PDLook, MUIA_Cycle_Active, &pdLook);
	get(PULook, MUIA_Cycle_Active, &puLook);
	get(PDBackground, MUIA_Cycle_Active, &pdBg);
	get(PUBackground, MUIA_Cycle_Active, &puBg);
	get(BackFillStr, MUIA_String_Contents, &backdrop);
	get(PDShadows, MUIA_Cycle_Active, &pdSh);  pdSh = YesNoOn(pdSh);
	get(PUShadows, MUIA_Cycle_Active, &puSh);  puSh = YesNoOn(puSh);
	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	if(PreferScreenColours)
		get(PreferScreenColours, MUIA_Selected, &preferScreen);

	/* Pull-down settings stay live while EITHER the pull-down menu type
	   or keyboard control is on: main.c invokes keyboard menus with
	   DoIntuiMenu(MODE_KEYBOARD, FALSE, ...) gated on mmp_KCEnabled
	   alone, never on mmp_MenuType, and DrawMenuStrip then sets
	   StripPopUp = FALSE - so they are styled by exactly the pull-down
	   column. */
	pdLive = (pdOn || kcOn);

	/* Only looks that can actually appear on screen count. */
	anyMC = ((pdLive && pdLook == LOOK_MC) || (puOn && puLook == LOOK_MC));
	/* The cycles are zero-based; MMP_BG_COLOUR is the first entry.
	   Not gated on ScreenIsTrueColour, for the reason given below where
	   the background cycles are ghosted: it describes this editor's
	   screen, not the one the menus will open on. */
	pdCover = (pdLive && pdLook == LOOK_MC &&
		pdBg != MMP_BG_COLOUR - MMP_BG_COLOUR);
	puCover = (puOn && puLook == LOOK_MC &&
		puBg != MMP_BG_COLOUR - MMP_BG_COLOUR);
	wantsImage = ((pdLive && (pdBg == MMP_BG_IMAGE - MMP_BG_COLOUR ||
			pdBg == MMP_BG_SEEIMAGE - MMP_BG_COLOUR)) ||
		(puOn && (puBg == MMP_BG_IMAGE - MMP_BG_COLOUR ||
			puBg == MMP_BG_SEEIMAGE - MMP_BG_COLOUR)));

	/* A shadow needs a 3D look on a type that can appear, plus that
	   type's Cast shadows. */
	pdShadows = (pdLive && pdLook != LOOK_2D && pdSh);
	puShadows = (puOn && puLook != LOOK_2D && puSh);

	/* The Shadow PEN is narrower still: MenShadowCol is only ever
	   allocated on the multicolour path (menuboxes.c), so on a plain 3D
	   configuration the shadow exists but the pen does not. */
	shadowPenLive = ((pdLive && pdLook == LOOK_MC && pdSh) ||
		(puOn && puLook == LOOK_MC && puSh));

	/* Background page. A cover is only ever built for a multicolour look,
	   so each column follows its own look; the image file is shared and
	   lives as long as either column asks for it.

	   Deliberately NOT gated on ScreenIsTrueColour. That flag describes
	   the screen the EDITOR sits on, and when AllocatePens fails the
	   editor opens a depth-5 screen of its own (edit.c), which makes the
	   flag FALSE by construction on exactly the truecolour RTG Workbench
	   where the setting matters most. The menus render on whatever screen
	   the application is on, not on this one. The high-colour requirement
	   is stated in the bubble instead. */
	set(PDBackground, MUIA_Disabled, !pdLive || pdLook != LOOK_MC);
	set(PUBackground, MUIA_Disabled, !puOn   || puLook != LOOK_MC);
	set(PDSelColour,  MUIA_Disabled, !pdCover);
	set(PUSelColour,  MUIA_Disabled, !puCover);
	set(BackFillStr,  MUIA_Disabled, !wantsImage);
	set(GetFile,      MUIA_Disabled, !wantsImage);

	/* Shadow settings: dead without Cast shadows, and beyond that the two
	   rendering paths are mutually exclusive - on a truecolour screen
	   DrawShadow darkens the real pixels (intensity applies, a pen would
	   be meaningless), on a palette screen it fills with a pen (the
	   Shadow pen applies, intensity is meaningless). Distance is pure
	   geometry and applies on both.

	   Which of the two paths runs is decided by the screen the MENUS
	   appear on, which this editor cannot know. It used to guess with
	   ScreenIsTrueColour and ghost the intensity when that was false -
	   but that flag describes the editor's own screen, and the
	   pen-fallback path gives the editor a depth-5 screen, so the guess
	   was permanently wrong on the machines most likely to have a
	   truecolour Workbench. Both sliders stay live and the bubbles say
	   which screen each one applies to. */
	set(PDShadowDist, MUIA_Disabled, !pdShadows);
	set(PUShadowDist, MUIA_Disabled, !puShadows);
	set(PDShadowInt,  MUIA_Disabled, !pdShadows);
	set(PUShadowInt,  MUIA_Disabled, !puShadows);

	/* "Prefer screen colours" makes the commodity build its palette from
	   the screen's own DrawInfo pens and skip every configured colour, so
	   the whole pen editor is dead while it is on. On top of that the
	   Shadow pen stays selectable in the cycle - a single Cycle entry
	   cannot be ghosted - so the colour editor also goes dead while that
	   pen is picked and would have no effect anyway. */
	/* The configured pens only ever reach the renderer on the multicolour
	   path (menuboxes.c AddMenuColour, inside NewLook == LOOK_MC); every
	   other look overwrites the lot from the screen's DrawInfo. So with
	   no multicolour look in sight the entire page is inert - including
	   "prefer screen colours", which is read at that same one site. */
	if(WhichPenObj)
		set(WhichPenObj, MUIA_Disabled, !anyMC || preferScreen);

	if(SampleObj)
		set(SampleObj, MUIA_Disabled, !anyMC || preferScreen);

	if(PreferScreenColours)
		set(PreferScreenColours, MUIA_Disabled, !anyMC);

	if(ColorAdj && WhichPenObj)
	{
		get(WhichPenObj, MUIA_Cycle_Active, &whichPen);

		/* The Shadow pen behaves unlike the six others, so the cycle
		   explains itself while it is the one selected. */
		set(WhichPenObj, MUIA_ShortHelp,
			(ULONG)GetString((whichPen == PEN_SHADOW) ?
				MSG_HELP_SHADOWPEN : MSG_HELP_WHICHPEN));

		set(ColorAdj, MUIA_Disabled,
			!anyMC || preferScreen ||
			((whichPen == PEN_SHADOW) && (!shadowPenLive || ScreenIsTrueColour)));
	}

	/* Precision is the error ObtainBestPen may tolerate while mapping a
	   wanted RGB onto an entry of the screen's palette. A truecolour
	   screen has no palette to compromise with - AllocateColour() gets
	   exactly the colour it asked for whatever the setting says - so the
	   gadget is dead there. It stays live under "prefer screen colours",
	   which only changes which RGB values are allocated, not how. */
	if(PrecisionObj)
		set(PrecisionObj, MUIA_Disabled, !anyMC || ScreenIsTrueColour);

	/* Per-type rows. Most of the pull-down column follows pdLive rather
	   than pdOn, because keyboard menus render through it. The three
	   exceptions genuinely need pdOn: Usage is read only where the mouse
	   opens a menu (main.c), and both the disabled-item highlight and the
	   deferral are short-circuited by MODE_KEYBOARD in menuboxes.c. */
	set(PDMode,   MUIA_Disabled, !pdOn);
	set(PUMode,   MUIA_Disabled, !puOn);
	set(PDLook,   MUIA_Disabled, !pdLive);
	set(PULook,   MUIA_Disabled, !puOn);
	set(PDCenter, MUIA_Disabled, !pdLive);
	set(PUCenter, MUIA_Disabled, !puOn);
	set(PDMarkSub, MUIA_Disabled, !pdLive);
	set(PUMarkSub, MUIA_Disabled, !puOn);

	set(PDDelaySl, MUIA_Disabled, !pdOn);
	set(PUDelaySl, MUIA_Disabled, !puOn);

	/* The 3D-only decorations die with a flat look on their own side. */
	set(PDDbl,     MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUDbl,     MUIA_Disabled, !puOn   || puLook == LOOK_2D);
	set(PDFrames,  MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUFrames,  MUIA_Disabled, !puOn   || puLook == LOOK_2D);
	set(PDShadows, MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUShadows, MUIA_Disabled, !puOn   || puLook == LOOK_2D);

	/* The separator style is multicolour-only, and nothing else. */
	set(PDSep, MUIA_Disabled, !pdLive || pdLook != LOOK_MC);
	set(PUSep, MUIA_Disabled, !puOn   || puLook != LOOK_MC);

	/* Keyboard page: three settings behind their master switch. */
	set(KCGoTop,        MUIA_Disabled, !kcOn);
	set(KCRAltRCommand, MUIA_Disabled, !kcOn);
	set(KCKeyStr,       MUIA_Disabled, !kcOn);
}

/* Bubble help, sourced from the manual.
   MUIA_ShortHelp is V11, so it is fully 3.8-safe; on any object it just
   pops the bubble when the mouse rests there. */
STATIC VOID
SetHelp(Object *o, ULONG id)
{
	if(o)
		set(o, MUIA_ShortHelp, (ULONG)GetString(id));
}

STATIC VOID
AttachHelp(VOID)
{
	SetHelp(PDMode,            MSG_HELP_USAGE);
	SetHelp(PUMode,            MSG_HELP_USAGE);
	SetHelp(PDLook,            MSG_HELP_LOOK);
	SetHelp(PULook,            MSG_HELP_LOOK);
	SetHelp(PDCenter,          MSG_HELP_PDCENTER);
	SetHelp(PUCenter,          MSG_HELP_PUCENTER);
	SetHelp(PDSep,             MSG_HELP_SEPARATOR);
	SetHelp(PUSep,             MSG_HELP_SEPARATOR);
	SetHelp(BackFillStr,       MSG_HELP_BACKDROP);
	SetHelp(GetFile,           MSG_HELP_BACKDROP);
	SetHelp(PDMarkSub,         MSG_HELP_MARKSUB);
	SetHelp(PUMarkSub,         MSG_HELP_MARKSUB);
	SetHelp(PDDbl,             MSG_HELP_DBLBORDER);
	SetHelp(PUDbl,             MSG_HELP_DBLBORDER);
	SetHelp(PDEnable,          MSG_HELP_PDENABLE);
	SetHelp(PUEnable,          MSG_HELP_PUENABLE);
	SetHelp(PDShadowDist,      MSG_HELP_SHADOWDISTANCE);
	SetHelp(PUShadowDist,      MSG_HELP_SHADOWDISTANCE);
	SetHelp(PDShadowInt,       MSG_HELP_SHADOWINTENSITY);
	SetHelp(PUShadowInt,       MSG_HELP_SHADOWINTENSITY);
	SetHelp(PDDelaySl,         MSG_HELP_PDOPENDELAY);
	SetHelp(PUDelaySl,         MSG_HELP_PUOPENDELAY);
	SetHelp(PDFrames,          MSG_HELP_DRAWFRAMES);
	SetHelp(PUFrames,          MSG_HELP_DRAWFRAMES);
	SetHelp(PDShadows,         MSG_HELP_CASTSHADOWS);
	SetHelp(PUShadows,         MSG_HELP_CASTSHADOWS);
	SetHelp(PDBackground,      MSG_HELP_BACKGROUND);
	SetHelp(PUBackground,      MSG_HELP_BACKGROUND);
	SetHelp(PDSelColour,       MSG_HELP_SELCOLOUR);
	SetHelp(PUSelColour,       MSG_HELP_SELCOLOUR);

	SetHelp(KCEnabled,         MSG_HELP_KCENABLED);
	SetHelp(KCGoTop,           MSG_HELP_KCGOTOP);
	SetHelp(KCRAltRCommand,    MSG_HELP_KCRALTRCOMMAND);
	SetHelp(KCKeyStr,          MSG_HELP_KCKEYSTR);

	if(GotPens)
	{
		SetHelp(WhichPenObj,         MSG_HELP_WHICHPEN);
		SetHelp(ColorAdj,            MSG_HELP_COLORADJUST);
		SetHelp(SampleObj,           MSG_HELP_SAMPLE);
		SetHelp(PrecisionObj,        MSG_HELP_PRECISION);
		SetHelp(PreferScreenColours, MSG_HELP_PREFERSCREEN);
	}

	SetHelp(SaveBtn,   MSG_HELP_SAVE);
	SetHelp(UseBtn,    MSG_HELP_USE);
	SetHelp(TestBtn,   MSG_HELP_TEST);
	SetHelp(CancelBtn, MSG_HELP_CANCEL);
}

/*
** Does this file actually hold a picture?
**
** Lock() proves only that the file exists. A "magicmenuprefs.pic" that no
** datatype understands - png.datatype not installed, a text file someone
** renamed, a truncated header - would otherwise be handed to Dtpic, which
** creates its object, draws nothing, and leaves the empty strip this whole
** branch exists to avoid. Worse, having taken the user's file the code
** would never fall back to the built-in banner.
**
** datatypes.library decides, not the extension: it matches on the data
** itself. What it cannot catch is a file whose first 64 bytes are a valid
** header but whose body is damaged - it says yes and the decode fails
** later. That leaves a smaller hole than the one it closes.
**
** The library is V39 while this program runs from V37. Where it is missing
** Dtpic cannot work either, so answering FALSE is the right answer, not a
** cautious one.
*/
STATIC BOOL
FileHoldsAPicture(BPTR FileLock)
{
	BOOL IsPicture = FALSE;

	if(DataTypesBase = OpenLibrary("datatypes.library", 39))
	{
		struct DataType *Type;

		if(Type = ObtainDataTypeA(DTST_FILE, (APTR)FileLock, NULL))
		{
			IsPicture = (BOOL)(Type->dtn_Header->dth_GroupID == GID_PICTURE);

			ReleaseDataType(Type);
		}

		CloseLibrary(DataTypesBase);
		DataTypesBase = NULL;
	}

	return(IsPicture);
}

/******************************************************************************/

/* The title is a format string plus two numbers and CX_PopKey, and
   SPrintf goes through RawDoFmt with no bound - so the buffer has to be
   able to hold the whole key however long it is. */
STATIC UBYTE WinTitle[sizeof(CX_PopKey) + 128];

/* Returned by TryLayout when the window would not open on this screen.
   MUIGUI_Open compares against it to tell "try a more modest layout" from
   a real failure; when even the last rung returns it, edit.c shows the
   text on its own, NOT through the MSG_SETUP_FAILURE_TXT frame - this is
   a reason, not the name of a thing that failed to initialize, and pasted
   into "Error initializing %s" it made a broken sentence. So somebody on
   a 320-pixel screen learns WHY the editor did not appear. Shared with
   edit.c through prefsgui.h; the identity of the array is the signal. */
char ScreenTooSmall[] = "The screen is too small for the preferences window.";

/*
** Build the whole application and try to open the window, in one of the
** layout variants of the ladder in MUIGUI_Open. AllowUserPic admits the
** user's magicmenuprefs.pic, AllowBuiltIn the compiled-in banner, and
** WithScroller wraps the pages in a virtual group behind scrollbars.
**
** ActualKind reports the banner the attempt REALLY showed - 0 none, 1 the
** user's picture, 2 the built-in. The ladder's duplicate skipping compares
** the next rung's prediction against this, because a prediction can go
** stale: the .pic can appear after the probe, or Dtpic.mui can be missing
** so the probed .pic cannot be shown after all. Compared against reality,
** a stale prediction costs at most one extra build; compared against
** another prediction it could skip the one variant that would have opened.
*/
STATIC STRPTR
TryLayout(BOOL AllowUserPic, BOOL AllowBuiltIn, BOOL WithScroller,
	LONG *ActualKind)
{
	Object *pages[4];
	Object *PageArea;
	Object *MenuStrip;
	LONG npages;
	BPTR lock;

	*ActualKind = 0;

	/* The banner, in order of preference:
	
	     1. magicmenuprefs.pic beside the editor, through Dtpic.mui,
	        shown unconditionally;
	     2. the built-in image through Bitmap.mui, from 256 colours up;
	     3. no banner, and the window starts at the tabs.
	
	   The file is checked with Lock() before any object is made, because
	   a missing file does NOT make Dtpic fail: it is created quite
	   happily, finds nothing to draw, and still claims its minimum
	   height, which showed up as an empty strip above the pages. Both
	   paths leave Banner NULL when they cannot deliver, and the window
	   group below drops the child entirely in that case.
	
	   Lock() only proves the file is there, so what it hands over goes
	   past FileHoldsAPicture() before Dtpic ever sees it - a .pic nothing
	   can decode drops through to the built-in banner instead of
	   replacing it with an empty strip.
	
	   Dtpic is a MUI 4+ class shipped separately from muimaster (AmiKit
	   has it even on MUI 3.8), so a user file on a system without it
	   falls through to the built-in banner rather than to nothing. */
	if(AllowUserPic && (lock = Lock(BANNER_USER_PIC, ACCESS_READ)))
	{
		BOOL Usable = FileHoldsAPicture(lock);

		UnLock(lock);

		if(Usable)
		{
			Banner = MUI_NewObject("Dtpic.mui",
				MUIA_Dtpic_Name, (ULONG)BANNER_USER_PIC,
			TAG_DONE);

			if(Banner)
				*ActualKind = 1;
		}
	}

	if(AllowBuiltIn && Banner == NULL &&
	   ScreenColourDepth(CustomScreen ? CustomScreen : PubScreen) >= BANNER_MIN_DEPTH)
	{
		if((BannerBitMap = BuildBannerBitMap()))
		{
			/* Bitmap.mui is min 1 pixel and clips to whatever it
			   is given unless it is told to be exactly this big -
			   see the class autodoc under MUIA_Bitmap_Width. */
			Banner = MUI_NewObject("Bitmap.mui",
				MUIA_Bitmap_Bitmap,       (ULONG)BannerBitMap,
				MUIA_Bitmap_Width,        BANNER_WIDTH,
				MUIA_Bitmap_Height,       BANNER_HEIGHT,
				MUIA_Bitmap_SourceColors, (ULONG)BannerColours,
				MUIA_Bitmap_Precision,    PRECISION_IMAGE,
				MUIA_Bitmap_UseFriend,    TRUE,
				MUIA_FixWidth,            BANNER_WIDTH,
				MUIA_FixHeight,           BANNER_HEIGHT,
			TAG_DONE);

			if(Banner == NULL)
			{
				FreeBannerBitMap(BannerBitMap);
				BannerBitMap = NULL;
			}
			else
				*ActualKind = 2;
		}
	}

	npages = 0;
	pages[npages++] = BuildLookPage();
	pages[npages++] = BuildBackdropColoursPage();
	pages[npages++] = BuildKeyboardPage();
	pages[npages] = NULL;

	PageRegister = RegisterObject,
		MUIA_Register_Titles, (ULONG)PageTitles,
		Child, pages[0],
		Child, pages[1],
		Child, pages[2],
	End;

	if(!(MenuStrip = BuildMenus()))
	{
		/* Dispose the page tree - and with it the two DelayClass
		   instances - before MUI_DeleteCustomClass runs in MUIGUI_Close;
		   App is still NULL, so nothing else would. Disposing the register
		   disposes its children (Group.mui autodoc), so the pages are not
		   freed twice; and if the register itself failed to build, MUI
		   already disposed the pages it was handed, so there is nothing
		   left to do. The banner object is not yet a child of any group
		   and would otherwise leak - BannerBitMap is separate and
		   MUIGUI_Close frees it. */
		if(PageRegister)
			MUI_DisposeObject(PageRegister);

		if(Banner)
			MUI_DisposeObject(Banner);

		return("MUI menu strip");
	}

	/* With room to spare the plain register keeps today's look - no bars
	   anywhere, on any MUI. The scroller variant exists for screens the
	   layout does not fit: the virtual group lets the window open and the
	   pages scroll. Its bars disable or vanish when unneeded (class doc),
	   and MUI 4+ hides them entirely through AutoBars, a V20 tag V19
	   ignores as unknown. The buttons stay outside, always reachable. */
	if(WithScroller)
	{
		PageArea = ScrollgroupObject,
			MUIA_Scrollgroup_AutoBars, TRUE,
			MUIA_Scrollgroup_Contents, (ULONG)(VGroupV,
				Child, PageRegister,
			End),
		End;

		if(PageArea == NULL)
		{
			/* The register went in as a child of the virtual group, so
			   whichever of the two failed took it along: a failing
			   group disposes the children it was handed, and any error
			   inside one MUI_NewObject call fails the whole call
			   "without leaving back any previously created object"
			   (both Group.mui autodoc). The menu strip and the banner
			   are still ours. */
			MUI_DisposeObject(MenuStrip);

			if(Banner)
				MUI_DisposeObject(Banner);

			return("MUI scroll group");
		}
	}
	else
		PageArea = PageRegister;

	App = ApplicationObject,
		MUIA_Application_Title,       (ULONG)"MagicMenuPrefs",
		MUIA_Application_Version,     (ULONG)VersTag,
		MUIA_Application_Copyright,   (ULONG)"\2511993-2009 MagicMenu Open Source Team, 2026 Jan Zahurancik / AmiKit",
		MUIA_Application_Author,      (ULONG)"MagicMenu Open Source Team, Jan Zahurancik / AmiKit",
		MUIA_Application_Description, (ULONG)"MagicMenu preferences",
		MUIA_Application_Base,        (ULONG)"MAGICMENUPREFS",
		/* HELP over any control opens the manual; without it
		   amigaguide.library was opened for nothing. */
		MUIA_Application_HelpFile,    (ULONG)"PROGDIR:MagicMenu.guide",
		MUIA_Application_Menustrip,   (ULONG)MenuStrip,
		SubWindow, Win = WindowObject,
			MUIA_Window_Title, (ULONG)WinTitle,
			MUIA_Window_ID,    MAKE_ID('M','M','P','R'),
			/* Open where edit.c prepared the pens and the sample
			   bitmap. Without this the window lands on the default
			   public screen: the PUBSCREEN tooltype does nothing, and
			   on the custom-screen fallback the editor ends up behind
			   an empty MagicMenu screen with a sample drawn from a
			   ColorMap that is not the one on display. The pointer
			   form rather than MUIA_Window_PublicScreen, which wants
			   a screen NAME: edit.c has already locked whichever
			   screen this is and holds that lock for the editor's
			   whole life, and after LockPubScreen(NULL) the name is
			   not something we have. */
			MUIA_Window_Screen, (ULONG)(CustomScreen ? CustomScreen : PubScreen),
			WindowContents, VGroup,
				Banner ? Child : TAG_IGNORE, Banner ? Banner : NULL,
				Child, PageArea,
				Child, HGroup,
					MUIA_Group_SameSize, TRUE,
					Child, SaveBtn   = MakeButton(GetString(MSG_SAVE_GAD)),
					Child, UseBtn    = MakeButton(GetString(MSG_USE_GAD)),
					Child, TestBtn   = MakeButton(GetString(MSG_TEST_GAD)),
					Child, CancelBtn = MakeButton(GetString(MSG_CANCEL_GAD)),
				End,
			End,
		End,
	End;

	if(!App)
		return("MUI application");

	/* Close box and the four buttons. */
	DoMethod(Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
		App, 2, MUIM_Application_ReturnID, RID_Cancel);
	DoMethod(SaveBtn, MUIM_Notify, MUIA_Pressed, FALSE,
		App, 2, MUIM_Application_ReturnID, RID_Save);
	DoMethod(UseBtn, MUIM_Notify, MUIA_Pressed, FALSE,
		App, 2, MUIM_Application_ReturnID, RID_Use);
	DoMethod(TestBtn, MUIM_Notify, MUIA_Pressed, FALSE,
		App, 2, MUIM_Application_ReturnID, RID_Test);
	DoMethod(CancelBtn, MUIM_Notify, MUIA_Pressed, FALSE,
		App, 2, MUIM_Application_ReturnID, RID_Cancel);
	DoMethod(GetFile, MUIM_Notify, MUIA_Pressed, FALSE,
		App, 2, MUIM_Application_ReturnID, RID_GetFile);

	/* Anything a dependency hangs on re-evaluates the ghosting. */
	DoMethod(PDLook, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PULook, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PDBackground, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PUBackground, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PDShadows, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PUShadows, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	/* Everything else UpdateDependencies reads must announce itself, or
	   the ghosting goes stale until some other control happens to fire. */
	DoMethod(KCEnabled, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(PDEnable, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_PDEnable);
	DoMethod(PUEnable, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_PUEnable);

	if(GotPens)
		DoMethod(PreferScreenColours, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			App, 2, MUIM_Application_ReturnID, RID_DepsChanged);
	DoMethod(BackFillStr, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, RID_DepsChanged);

	if(GotPens)
	{
		DoMethod(WhichPenObj, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
			App, 2, MUIM_Application_ReturnID, RID_WhichPen);
		DoMethod(ColorAdj, MUIM_Notify, MUIA_Coloradjust_RGB, MUIV_EveryTime,
			App, 2, MUIM_Application_ReturnID, RID_ColorChanged);
	}

	AttachHelp();

	GuiFromPrefs(&CurrentPrefs);
	UpdateDependencies();

	set(Win, MUIA_Window_Open, TRUE);

	/* Hand the Intuition window to edit.c so its requesters open over
	   the editor rather than on whatever screen happens to be in front.
	   Valid only while the window is open, which is the whole time any
	   requester can be raised. */
	get(Win, MUIA_Window_Window, &Window);

	{
		ULONG opened = FALSE;

		get(Win, MUIA_Window_Open, &opened);

		if(!opened)
		{
			/* The layout does not fit this screen. Tear the tree down
			   so the caller can try the next, more modest rung of the
			   ladder. The application takes its children and the menu
			   strip with it; the source bitmap behind the built-in
			   banner is ours and has to go now, or the next attempt
			   would overwrite the pointer and leak it. */
			MUI_DisposeObject(App);
			App = NULL;
			Win = NULL;
			Window = NULL;
			Banner = NULL;

			if(BannerBitMap)
			{
				FreeBannerBitMap(BannerBitMap);
				BannerBitMap = NULL;
			}

			return((STRPTR)ScreenTooSmall);
		}
	}

	return(NULL);
}

/*
** Open the GUI, degrading until the window fits the screen:
**
**   1. everything as designed - banner, plain pages;
**   2. the built-in banner is given up (a user's .pic stays: they chose
**      it, and it is theirs to size);
**   3. the pages go behind scrollbars;
**   4. even the user's .pic is given up, so an image wider than the
**      screen cannot lock the editor out entirely.
**
** The screen size picks where the ladder starts climbing, so a slow
** machine pays for exactly one build either way. Issue #1 supplied the
** one empirical number there is: the full layout - banner and plain
** pages - wants an 800x600 screen. At least that big, the ladder starts
** at rung 1 and the first build is the only one, exactly as before the
** ladder existed. Below it, it starts at rung 3 straight away. The
** numbers are only a guess at where "fits" lies - the truth depends on
** the user's font, the MUI theme and the catalog language, and only
** MUI's layout knows it - so every rung below the start remains
** reachable: the ladder still decides by actually opening the window.
** A rung whose predicted look matches what the previous attempt really
** showed (TryLayout reports it) is skipped without building. Reality
** rather than a second prediction is the yardstick on purpose: a stale
** probe - the .pic appearing late, or Dtpic.mui missing - then costs at
** most one extra build and can never skip the one variant that would
** have opened.
*/
STRPTR
MUIGUI_Open(struct WBStartup *StartupMsg)
{
	STATIC struct
	{
		UBYTE UserPic, BuiltIn, Scroller;
	} Ladder[] =
	{
		{ TRUE,  TRUE,  FALSE },
		{ TRUE,  FALSE, FALSE },
		{ TRUE,  FALSE, TRUE  },
		{ FALSE, FALSE, TRUE  },
	};

	struct Screen *Screen = CustomScreen ? CustomScreen : PubScreen;
	STRPTR Result = (STRPTR)ScreenTooSmall;
	BOOL UserPic = FALSE;
	BOOL BuiltInPossible;
	LONG LastKind = -1, LastScroller = -1;
	LONG First = 0;
	LONG i;
	BPTR lock;

	if(!(MUIMasterBase = OpenLibrary(MUIMASTER_NAME, MMPREFS_MUI_MINVER)))
		return("muimaster.library v19 (MUI 3.8)");

	if(!(DelayClass = MUI_CreateCustomClass(NULL, MUIC_Slider, NULL,
			sizeof(struct DelayData), (APTR)DelayDispatch)))
		return("MUI slider subclass");

	BuildLabelArrays();

	/* The remaining arguments are passed for translations that still want
	   the revision or the popup key; a format that names fewer of them
	   simply ignores the rest. */
	SPrintf(WinTitle, GetString(MSG_PREFSTITLE_TXT), VERSION, REVISION, CX_PopKey);

	/* Probed once here so the ladder can reason about what each rung
	   would actually show; TryLayout re-checks the file itself. */
	if((lock = Lock(BANNER_USER_PIC, ACCESS_READ)))
	{
		UserPic = FileHoldsAPicture(lock);
		UnLock(lock);
	}

	BuiltInPossible = (BOOL)(ScreenColourDepth(Screen) >= BANNER_MIN_DEPTH);

	if(Screen->Width < 800 || Screen->Height < 600)
		First = 2;

	for(i = First ; i < 4 ; i++)
	{
		LONG Kind = (Ladder[i].UserPic && UserPic) ? 1 :
			((Ladder[i].BuiltIn && BuiltInPossible) ? 2 : 0);

		if(Kind == LastKind && (LONG)Ladder[i].Scroller == LastScroller)
			continue;

		LastScroller = Ladder[i].Scroller;

		/* TryLayout deposits the banner it really showed straight into
		   LastKind, so the next iteration's skip test runs against
		   reality, not against the prediction above. */
		Result = TryLayout((BOOL)Ladder[i].UserPic,
			(BOOL)Ladder[i].BuiltIn, (BOOL)Ladder[i].Scroller,
			&LastKind);

		if(Result != (STRPTR)ScreenTooSmall)
			break;
	}

	return(Result);
}

/******************************************************************************/

VOID
MUIGUI_Loop(struct WBStartup *StartupMsg)
{
	BOOL Done = FALSE;
	ULONG sigs = 0;
	LONG Error;

	while(!Done)
	{
		LONG id = DoMethod(App, MUIM_Application_NewInput, &sigs);

		switch(id)
		{
			case RID_Test:

				HandleTest(StartupMsg);
				break;

			case RID_Save:

				PrefsFromGui(&CurrentPrefs);

				if(Error = WritePrefs("ENVARC:MagicMenu.prefs", &CurrentPrefs))
				{
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT, Error);
					break;
				}

				/* Falls through to Use, like the buttons always did. */

			case RID_Use:

				PrefsFromGui(&CurrentPrefs);
				WritePrefs("ENV:MagicMenu.prefs", &CurrentPrefs);
				NewPrefs(&CurrentPrefs);
				TestPrefsValid = FALSE;

				/* Falls through to... */

			case RID_Cancel:

				Done = TRUE;
				break;

			case RID_GetFile:

				HandleGetFile();
				UpdateDependencies();	/* the picker may have set a backdrop */
				break;

			case RID_PDEnable:

				EnforceEnable(PDEnable, PUEnable);
				UpdateDependencies();
				break;

			case RID_PUEnable:

				EnforceEnable(PUEnable, PDEnable);
				UpdateDependencies();
				break;

			case RID_DepsChanged:

				UpdateDependencies();
				break;

			case RID_WhichPen:

				HandleWhichPen();
				UpdateDependencies();	/* the Shadow pen may be dead */
				break;

			case RID_ColorChanged:

				HandleColorChanged();
				break;

			case RID_MenOpen:

				HandlePrefsFile(FALSE);
				break;

			case RID_MenSaveAs:

				HandlePrefsFile(TRUE);
				break;

			case RID_MenAbout:

				ShowRequest(GetString(MSG_ABOUT_TXT), VERSION, REVISION, DATE);
				break;

			case RID_MenReset:

				CopyMem(&DefaultPrefs, &CurrentPrefs, sizeof(CurrentPrefs));
				GuiFromPrefsAndDeps(&CurrentPrefs);
				break;

			case RID_MenLastSaved:

				if(!(Error = ReadPrefs("ENVARC:MagicMenu.prefs", &CurrentPrefs)))
					GuiFromPrefsAndDeps(&CurrentPrefs);
				else
					ShowError(MSG_ERROR_READING_PREFERENCES_TXT, Error);
				break;

			case RID_MenRestore:

				CopyMem(&InitialPrefs, &CurrentPrefs, sizeof(CurrentPrefs));
				GuiFromPrefsAndDeps(&CurrentPrefs);
				break;

			case MUIV_Application_ReturnID_Quit:

				Done = TRUE;
				break;
		}

		if(!Done && sigs)
		{
			sigs = Wait(sigs | SIGBREAKF_CTRL_C);

			if(sigs & SIGBREAKF_CTRL_C)
				Done = TRUE;
		}
	}

	if(TestPrefsValid)
		NewPrefs(&TestPrefs);
}

/******************************************************************************/

VOID
MUIGUI_Close(VOID)
{
	if(App)
	{
		MUI_DisposeObject(App);
		App = NULL;
		Window = NULL;
	}

	/* After the object tree, never before: Bitmap.mui reads this bitmap
	   for as long as its object is alive. */
	if(BannerBitMap)
	{
		FreeBannerBitMap(BannerBitMap);
		BannerBitMap = NULL;
	}

	if(DelayClass)
	{
		MUI_DeleteCustomClass(DelayClass);
		DelayClass = NULL;
	}

	if(MUIMasterBase)
	{
		CloseLibrary(MUIMasterBase);
		MUIMasterBase = NULL;
	}
}
