---
title: Dependencies and releases
description: "Libraries, selected releases and source repositories used to build penthario."
---

# Dependencies and releases

For the public APIs and C++ usage examples of the four widget libraries, see
[Library documentation](LIBRARIES.md).

| Component | Selected release | Purpose |
| --- | --- | --- |
| [FLTK](https://www.fltk.org/) | 1.4.5 (`release-1.4.5`) | Native widgets, drawing, SVG |
| [fltk-css](https://github.com/hdijkema/fltk-css) | 0.3.2 (`53cece4e8608edbdcaf899758b0b6a820605e55a`) | Styles and native widget property mapping |
| [fltk-cell](https://github.com/hdijkema/fltk-cell) | 0.1.1 (`908bb9c0d2e678dec7bd5f21466054edd5b55bc4`) | Typed cell drawers/editors |
| [fltk-dock](https://github.com/hdijkema/fltk-dock) | 0.3.0 (`036b9336a2c8fedd9d6544957ba961b4af29a4be`) | Dockable tool windows and rectangular tabs |
| [fltk-toolbar](https://github.com/hdijkema/fltk-toolbar) | 0.1.1 (`78e31c62f5e7a4cc0bdb8965c0acb2da60cca8f5`) | Toolbar layout and SVG buttons |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.12.0 | Workspace and metadata |
| [hrantzsch/keychain](https://github.com/hrantzsch/keychain) | 1.3.1 | Windows Credential Manager, macOS Keychain, Linux Secret Service |
| [libxlsxwriter](https://github.com/jmcnamara/libxlsxwriter) | 1.2.4 | XLSX output |
| [zlib](https://github.com/madler/zlib) | 1.3.2 | XLSX compression |
| [PostgreSQL](https://www.postgresql.org/) | libpq >=15; Windows/Flatpak tools 18.6; macOS Homebrew libpq | Protocol and administration tools |
| [libsecret](https://gitlab.gnome.org/GNOME/libsecret) | 0.21.7 (Flatpak) | Linux Secret Service integration |
| [Inno Setup](https://github.com/jrsoftware/issrc) | 7.1.1 | Windows installer compiler |

[fltk-trayicon](https://github.com/hdijkema/fltk-trayicon) is a separate library
at version 0.1.0, also targeting FLTK 1.4.5.
It is not a dependency of penthario, which has no tray workflow.

Dependencies use explicit release tags, qualified source commits or checksummed
release archives rather than moving branches. An installed FLTK package
must satisfy the minimum supported release. Upgrades are deliberate, tested
changes; builds do not silently choose whatever happens to be newest that day.

## Current native widget correction pins

Direct CMake and offline Flatpak builds both select CSS 0.3.2 at
`53cece4e8608edbdcaf899758b0b6a820605e55a` and dock 0.3.0 at
`036b9336a2c8fedd9d6544957ba961b4af29a4be`. The manifest regression checks their
agreement. Installed packages must meet these minima. Native source and independent
installed-consumer tests passed on Windows; local checkout overrides remain available.
The following tag verification is historical evidence for earlier releases.

## Earlier published library tags

The selected releases are fltk-css and fltk-toolbar `v0.1.1`, with fltk-cell
and fltk-dock at `v0.1.0`. The fltk-dock tag identifies commit
`8ca3e3456ebb7821e7cdb77b0e1599d6566eec61`. Application builds can fetch all
widget dependencies by release tag; fltk-trayicon remains independent.
Publish and validate library tags before selecting them in application builds.

## Remote verification: 24 November 2026

The ten selected source tags (including independent fltk-trayicon and Flatpak's
libsecret) were checked against their GitHub remotes. All are available.
Fresh downloads of zlib, libxlsxwriter, PostgreSQL source and the Inno Setup
compiler match the committed SHA-256 values. The PostgreSQL Windows SDK URL is
also available. The referenced GitHub Action tags and the pinned pull-request
action commit are accessible. This verifies source availability and archive
integrity; it does not replace builds on each target platform.

A clean Windows Release build fetched fltk-cell, fltk-css, fltk-dock, JSON and
keychain from their published tags and passed all four application tests. It used
the installed Release FLTK 1.4.5 SDK and PostgreSQL 18.6 SDK, with no local widget
library source overrides. The thirteen release-helper tests also pass, including
offline Flatpak staging of all three widget libraries. Other platform builds
remain subject to their hosted runners.

## Local development

Local development uses explicit `PGADM_FLTK_CELL_SOURCE_DIR`,
`FLTK_CELL_CSS_SOURCE_DIR`, `PGADM_FLTK_DOCK_SOURCE_DIR` and
`PGADM_FLTK_TOOLBAR_SOURCE_DIR` paths. Empty paths mean installed packages or pinned
source downloads. Invalid nonempty overrides fail instead of silently falling
back. `build-fltk.cmd` selects the sibling checkouts explicitly.

Linux requires X11/Xft/OpenGL development packages as selected by FLTK, libpq,
libsecret, fonts and a session Secret Service to remember passwords. Database
access itself does not require a credential vault. Match PostgreSQL command-line
tools to the server major version or newer for backups. Debian's default client
may be older than a PostgreSQL 18 server; install matching tools and put them on
PATH. Distribution notices accompany the packaged dependencies.

## Shared widget license policy

Original code in the four FLTK widget dependencies uses
LGPL-2.0-only WITH FLTK-exception, matching the owner's policy for all eleven
fltk-* projects. Full root grants and updated asset notices are retained. The
exception applies to each widget library explicitly; unrelated/transitive code
keeps its own terms. Penthario's own license is unchanged.

Direct CMake and offline Flatpak builds pin all four widgets to the matching
licensed source commits, including cell and toolbar. These replace older tags
without moving those tags. Local source overrides can still supply explicit SDKs.
