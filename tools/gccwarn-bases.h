#ifndef GCCWARN_BASES_H
#define GCCWARN_BASES_H

/* Force-included into src/prefsgui.c by "make gccwarn". Not part of any
   shipped build.

   src/system_headers.h defines __NOLIBBASE__, so the NDK proto/ headers
   declare no library bases. Under vbcc that is harmless - its pragma
   inlines are macros, and nothing is referenced while a header is parsed.
   GCC's inline/ headers are real static inline FUNCTIONS, so they
   reference the bases as <proto/muimaster.h> is parsed, eleven lines
   before prefsgui.c gets to declare MUIMasterBase itself. Declaring them
   up front is the whole fix.

   Types are those of the real definitions in src/edit.c and
   src/prefsgui.c; a mismatch here would be a hard error, not silence. */

#include <exec/types.h>
#include <exec/execbase.h>

struct ExecBase		*SysBase;
struct Library		*MUIMasterBase;
struct Library		*DOSBase;
struct IntuitionBase	*IntuitionBase;
struct GfxBase		*GfxBase;
struct Library		*UtilityBase;
struct Library		*AslBase;
struct Library		*LocaleBase;
struct Library		*IconBase;

#endif	/*  GCCWARN_BASES_H  */
