/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 1993-1997 by Martin Korndörfer
 Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
 Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
 Copyright (C) 2009      by MagicMenu Open Source Team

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

#include <exec/memory.h>
#include <exec/semaphores.h>
#include <exec/execbase.h>

#include <clib/alib_protos.h>
#include <clib/exec_protos.h>

#include <pragmas/exec_pragmas.h>

#include <string.h>

#include <SDI_compiler.h>

extern struct ExecBase *SysBase;


	/* pools.lib */

#if defined(__GNUC__) || defined(__VBCC__)

/* SAS/C reached exec.library's pool functions through pools.lib wrappers that
   check exec's version and fall back to an AllocMem-based software pool below
   V39, because the exec CreatePool/AllocPooled/DeletePool/FreePooled vectors do
   not exist in ROM before Kickstart 3.0. amiga.lib ships the same
   version-checked wrappers as LibCreatePool & co (their prototypes are in
   clib/alib_protos.h, already included via system_headers.h). Map onto THOSE,
   not the bare exec CreatePool stubs: MemoryInit() below still calls exec
   CreatePool directly on the >=V39 arm (unchanged, bit-identical there), and the
   <V39 arm now correctly reaches the software fallback instead of jumping to a
   ROM vector that is not present on Kickstart 2.04/2.1 (which main.c still
   accepts, exec V37). */

#define AsmCreatePool(flags, puddle, thresh, base)   LibCreatePool((flags), (puddle), (thresh))
#define AsmDeletePool(pool, base)                    LibDeletePool((pool))
#define AsmAllocPooled(pool, size, base)             LibAllocPooled((pool), (size))
#define AsmFreePooled(pool, mem, size, base)         LibFreePooled((pool), (mem), (size))

#else

APTR __ASM AsmCreatePool (REG (d0, ULONG MemFlags), REG (d1, ULONG PuddleSize), REG (d2, ULONG ThreshSize), REG (a6,
			  struct ExecBase *ExecBase));
VOID __ASM AsmDeletePool (REG (a0, APTR PoolHeader), REG (a6,
		       struct ExecBase *ExecBase));
APTR __ASM AsmAllocPooled (REG (a0, APTR PoolHeader), REG (d0, ULONG Size), REG (a6,
			struct ExecBase *ExecBase));
VOID __ASM AsmFreePooled (REG (a0, APTR PoolHeader), REG (a1, APTR Memory), REG (d0, ULONG MemSize), REG (a6,
		       struct ExecBase *ExecBase));

#endif /* __GNUC__ */

STATIC struct SignalSemaphore MemorySemaphore;
STATIC APTR MemoryPool;

APTR
AllocVecPooled (ULONG Size, ULONG Flags)
{
  /* The pool test mirrors FreeVecPooled: after MemoryExit a still-running
     wedge caller (RegisterGlyphs) could reach AllocPooled on a deleted
     pool. */
  if (!Size || !MemoryPool)
    return (NULL);
  else
  {
    ULONG *Chunk;

    Size = (Size + 7) & ~7;

    ObtainSemaphore (&MemorySemaphore);
    /* Re-check under the lock: MemoryExit (serialized on this semaphore)
       may have deleted the pool while we were blocked at Obtain. */
    if (!MemoryPool)
      Chunk = NULL;
    else if (SysBase->LibNode.lib_Version >= 39L)	Chunk = (ULONG *) AllocPooled (MemoryPool, sizeof (ULONG) + Size);
    else Chunk = (ULONG *) AsmAllocPooled (MemoryPool, sizeof (ULONG) + Size, SysBase);
    ReleaseSemaphore (&MemorySemaphore);

    if (Chunk)
    {
      *Chunk++ = sizeof (ULONG) + Size;

      if (Flags & MEMF_CLEAR)
      {
	ULONG *Mem, Longs;

	Mem = Chunk;
	Longs = Size / sizeof (ULONG);

	do
	  *Mem++ = 0;
	while (--Longs);
      }
    }

    return (Chunk);
  }
}

VOID
FreeVecPooled (APTR Memory)
{
  if (Memory && MemoryPool)
  {
    ULONG *Chunk = Memory;

    ObtainSemaphore (&MemorySemaphore);
    /* Same re-check as AllocVecPooled - see MemoryExit. */
    if (MemoryPool)
    {
      if (SysBase->LibNode.lib_Version >= 39L) FreePooled (MemoryPool, &Chunk[-1], Chunk[-1]);
      else AsmFreePooled (MemoryPool, &Chunk[-1], Chunk[-1], SysBase);
    }
    ReleaseSemaphore (&MemorySemaphore);
  }
}

VOID
MemoryExit (VOID)
{
  /* Serialize against a concurrent AllocVecPooled/FreeVecPooled already
     past its own ObtainSemaphore - exec.doc requires arbitration for a
     multi-task pool, and deleting it mid-allocation corrupts the puddle
     list. The pointer is cleared inside the lock so late wedge callers
     see NULL, not a deleted pool. */
  ObtainSemaphore (&MemorySemaphore);

  if (MemoryPool)
  {
    if (SysBase->LibNode.lib_Version >= 39L) DeletePool (MemoryPool);
    else AsmDeletePool (MemoryPool, SysBase);

    MemoryPool = NULL;
  }

  ReleaseSemaphore (&MemorySemaphore);
}

BOOL
MemoryInit (VOID)
{
  InitSemaphore (&MemorySemaphore);

  if (SysBase->LibNode.lib_Version >= 39L) MemoryPool = CreatePool (MEMF_ANY | MEMF_PUBLIC, 8192, 8192);
  else MemoryPool = AsmCreatePool (MEMF_ANY | MEMF_PUBLIC, 8192, 8192, SysBase);

  return (MemoryPool!=NULL);
}
