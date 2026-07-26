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

#ifndef _SYSTEM_HEADERS_H
#define _SYSTEM_HEADERS_H 1

#include <dos/filehandler.h>
#include <dos/dosextens.h>
#include <dos/datetime.h>
#include <dos/dostags.h>
#include <dos/dosasl.h>
#include <dos/stdio.h>
#include <dos/rdargs.h>

#include <exec/execbase.h>
#include <exec/memory.h>

#include <intuition/intuitionbase.h>
#include <intuition/gadgetclass.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <graphics/videocontrol.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>

#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>

#include <libraries/commodities.h>
#include <libraries/gadtools.h>
#include <libraries/locale.h>
#include <libraries/asl.h>

#include <devices/inputevent.h>
#include <devices/input.h>

#include <hardware/blit.h>

#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <gadgets/gradientslider.h>
#include <gadgets/colorwheel.h>

#if defined(__GNUC__) || defined(__VBCC__)

/* GCC (Bebbo m68k-amigaos) has no SAS/C #pragma libcall mechanism; the
   proto/ headers pull in both the prototypes and the inline stubs. */

/* The program declares its own library bases in src/data.h, so suppress
   the ones the proto/ headers would otherwise declare with stricter types. */
#define __NOLIBBASE__

#include <proto/commodities.h>
#include <proto/gadtools.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/keymap.h>
#include <proto/locale.h>
#include <proto/layers.h>
#include <proto/input.h>
#include <proto/timer.h>
#include <proto/icon.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/asl.h>
#include <proto/colorwheel.h>
#include <proto/datatypes.h>

/* amiga.lib helpers are real linked functions, so they have no proto/ form. */
#include <clib/alib_protos.h>

#else

#include <clib/commodities_protos.h>
#include <clib/gadtools_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/utility_protos.h>
#include <clib/keymap_protos.h>
#include <clib/locale_protos.h>
#include <clib/layers_protos.h>
#include <clib/input_protos.h>
#include <clib/timer_protos.h>
#include <clib/icon_protos.h>
#include <clib/alib_protos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/asl_protos.h>
#include <clib/graphics_protos.h>
#include <clib/colorwheel_protos.h>
#include <clib/datatypes_protos.h>

#include <pragmas/commodities_pragmas.h>
#include <pragmas/gadtools_pragmas.h>
#include <pragmas/intuition_pragmas.h>
#include <pragmas/graphics_pragmas.h>
#include <pragmas/utility_pragmas.h>
#include <pragmas/keymap_pragmas.h>
#include <pragmas/locale_pragmas.h>
#include <pragmas/layers_pragmas.h>
#include <pragmas/input_pragmas.h>
#include <pragmas/timer_pragmas.h>
#include <pragmas/icon_pragmas.h>
#include <pragmas/datatypes_pragmas.h>
#ifdef __STORM__
#include <pragmas/exec_pragmas.h>
#else
#include <pragmas/exec_sysbase_pragmas.h>
#endif
#include <pragmas/dos_pragmas.h>
#include <pragmas/asl_pragmas.h>
#include <pragmas/graphics_pragmas.h>
#include <pragmas/colorwheel_pragmas.h>

#endif /* __GNUC__ */

#define USE_BUILTIN_MATH 1

#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stddef.h>
/*#include <stdio.h>*/
/*#include <math.h>*/

/*#include <ctype.h>*/
#ifdef AMITHLON
#include <stdio.h>
#include <amielf.h>
#endif

/* gtlayout.library is gone from 3.0. The preferences editor it drew is
   replaced by the MUI one in prefsgui.c, and nothing left in the program
   calls an LT_ function, so the headers and the bundled toolkit archive
   were removed rather than shipped unused in a public repository. */

#if defined(__GNUC__)
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>
#else
#include "cybergraphx/cybergraphics.h"
#include "clib/cybergraphics_protos.h"
#include "pragmas/cybergraphics_pragmas.h"
#endif

#include "SDI_compiler.h"

#if defined(__VBCC__)
/* SAS/C defined NULL as the integer 0L, and this code relies on it: it
   assigns NULL to integer fields and compares integer expressions against
   NULL in many places. vbcc's own libc defines NULL as (void*)0, which vbcc rejects
   in those contexts. Restore the classic integer NULL after all NDK headers. */
#undef NULL
#define NULL 0L
#endif

#endif	/* _SYSTEM_HEADERS_H */
