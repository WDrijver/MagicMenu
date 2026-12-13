# MagicMenu (Apollo fork) — project notes

This project is part of **Apollo Projects**: the central project
instructions (knowledge base first, lessons back to it, toolchain
ApolloCrossDev, the test devices, work style) apply here. This file holds
only what is specific to this fork.

Read at the start of every session: `ROADMAP.md` (status, open items,
decisions) and `MEMORY.md` (working facts). Upstream's docs are
`README.md` and `ChangeLog`.

## What this project is

MagicMenu 3, the Intuition menu enhancer (pop-up, sticky, transparent
menus) for AmigaOS 2.04 and newer, with a MUI preferences editor;
maintained by Jan Zahurancik / AmiKit. This repository,
**WDrijver/MagicMenu** (public, a fork of `AmiKit/MagicMenu`, forked
2026-12-10), is where Apollo V4 work on it happens. Default branch
`master`.

## Target (exception, see ROADMAP)

Upstream targets AmigaOS 2.04+ on any 68k Amiga. Keep that working in
anything meant for upstream; Apollo work (for example a 68080 build, or
behaviour on ApolloOS and SAGA screens) is an addition and is tested on
the V4.

## Toolchain note (open question, see ROADMAP)

Upstream builds with **vbcc** (`CC := vc +aos68k` in the Makefile), not
GCC. The hub rule is ApolloCrossDev only. Until Willem decides, do not
switch the upstream build; an ApolloCrossDev build would be an extra
target.

## Rules

- **Upstream first.** Fixes that are not Apollo-specific go upstream as
  pull requests from a topic branch on upstream `master`, without this
  project's CLAUDE.md, MEMORY.md and ROADMAP.md, and only with Willem's
  OK. Record changes in `ChangeLog` the upstream way.
- **ApolloOS look:** when MagicMenu ships with ApolloOS, its preferences
  and defaults follow ApolloOS-R10-Dev's style guide.
- **Public repository:** no lab addresses, tokens or private tool names.
- **Licence:** GPL-2.0 (`LICENSE`); keep the authors' notices.
