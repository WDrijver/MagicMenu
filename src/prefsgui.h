/*
** MagicMenu - The Intuition Menus Enhancer
**
** Shared declarations between edit.c (logic) and prefsgui.c (MUI GUI).
** See the copyright header in prefsgui.c.
*/

#ifndef PREFSGUI_H
#define PREFSGUI_H

/* edit.c globals the GUI binds to. */
extern STRPTR VersTag;
extern struct MMPrefs DefaultPrefs;
extern struct MMPrefs InitialPrefs;
extern struct MMPrefs CurrentPrefs;
extern struct MMPrefs TestPrefs;
extern BOOL TestPrefsValid;
extern BOOL CreateIcons;
extern BOOL GotPens;
extern BOOL ScreenIsTrueColour;
extern UBYTE CX_PopKey[200];
extern WORD WhichPen;
extern struct BitMap *SampleMenu;
/* The screen the editor runs on: the custom one when the public screen
   could not supply enough pens, otherwise the locked public screen (the
   PUBSCREEN tooltype picks which). The MUI window must be told. */
extern struct Screen *CustomScreen;
extern struct Screen *PubScreen;
/* edit.c's requesters open over this; the MUI GUI fills it in once its
   window exists and clears it again on the way out. */
extern struct Window *Window;
extern LONG SampleMenuWidth, SampleMenuHeight;

/* edit.c logic the GUI calls. */
STRPTR GetString(ULONG ID);
VOID SPrintf(STRPTR buffer, STRPTR formatString, ...);
VOID ShowRequest(STRPTR Text, ...);
VOID ShowError(LONG ID, LONG Error);
LONG ReadPrefs(STRPTR Name, struct MMPrefs *HerePlease);
LONG WritePrefs(STRPTR Name, struct MMPrefs *ThisPlease);
BOOL NewPrefs(struct MMPrefs *Prefs);
BOOL AskPrefs(struct MMPrefs *Prefs, STRPTR CxPopKey);
VOID AddIcon(STRPTR Name);
VOID AttachCLI(struct WBStartup *Startup);
VOID UpdateSample(struct MMPrefs *Prefs);
LONG ScreenColourDepth(struct Screen *Screen);

/* The "screen too small" text from prefsgui.c. edit.c compares the
   pointer and shows this one as the plain sentence it is, instead of
   pushing it through the MSG_SETUP_FAILURE_TXT format. */
extern char ScreenTooSmall[];

/* prefsgui.c entry points used by edit.c. */
STRPTR MUIGUI_Open(struct WBStartup *StartupMsg);
VOID MUIGUI_Loop(struct WBStartup *StartupMsg);
VOID MUIGUI_Close(VOID);
VOID MUIGUI_RefreshSample(VOID);

#endif /* PREFSGUI_H */
