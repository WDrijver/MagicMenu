# Third-party headers

Nothing in this drawer is MagicMenu's own code. It is here so the project
builds against a stock vbcc + NDK 3.9 installation without a separate SDK
download; the licence of MagicMenu itself (GPL-2.0, see `../LICENSE`) does
not apply to any of it.

| Files | Origin | Terms |
|---|---|---|
| `cybergraphx/cybergraphics.h`, `clib/cybergraphics_protos.h`, `pragmas/cybergraphics_pragmas.h` | cybergraphics.library 41.18 SDK, phase5 digital products, 1996-1998 | The headers say "All Rights reserved" and carry no redistribution grant. They were published as the CyberGraphX developer headers and have been redistributed with Amiga sources for decades, but that is practice, not a licence. |
| `SDI_compiler.h` | SDI (Dirk Stöcker and others), 1.6, 2001 | The file's own header says `Distribution: PD`. |

If you would rather not have them in your tree, both sets are available in
any CyberGraphX or SDI distribution and the include path can point there
instead; nothing in `include/` is generated or patched.

`gtlayout` used to live here too. MagicMenu 3.0 replaced the gtlayout
preferences editor with a MUI one, so the toolkit's headers and its bundled
archive were removed rather than shipped unused.
