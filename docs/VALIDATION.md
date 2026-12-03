---
title: Validation report
description: "Local build, packaging, PostgreSQL and interface validation results for penthario, including platform limits."
---

# Local validation: 23 November 2026

Host: Windows x64, MSVC 2022, Release, FLTK 1.4.5. Local sibling library
checkouts were used because their v0.1.0 source tags are not yet published.

Passed:

- Native application build and all three CTest tests (core, XLSX,
  native GUI rendering/editor/workspace behavior).
- Disposable PostgreSQL 18.6 integration: independent sessions, cancellation
  including a stalled connection handshake, EXPLAIN rollback/savepoints,
  large preview/full exports, role/privilege SQL, maintenance and database
  create/drop/backup/restore. Tool tests include Unicode/quotes/spaces and
  restored bytea contents. The runner stopped its own cluster afterwards.
- fltk-cell core-only and CSS-enabled tests, installation and installed CMake
  consumers; fltk-css and fltk-trayicon Windows contract tests.
- Windows staging with development PATH removed, ZIP CRC/payload/notices checks,
  and Inno Setup install/reinstall/startup/uninstall with a private identity.
- PE import inspection: native release runtime and libpq.
- Thirteen release-asset helper tests, release-version cases, five macOS
  dependency-audit tests, actionlint, Python/JSON parsing and diff whitespace.

The staged startup check recorded 24 ms to construct its empty window. This is
one local measurement, not an end-to-end startup guarantee or a server benchmark.
The native executable is approximately 2.3 MiB; the portable ZIP is approximately
6.2 MiB including PostgreSQL client tools, DLLs, runtime and notices.

Not validated here: actual macOS bundle/DMG, Debian/ARM64/Flatpak builds, native
macOS/Linux vault behavior, and interactive desktop automation. The Windows
computer-use connection was unavailable; GUI tests render the application's
own widgets programmatically. Hosted workflows must validate other platforms
once fltk-css and fltk-cell v0.1.0 tags have been published. No source tags,
commits, pushes or public releases were created by this work.

## 24 November 2026: version 0.3.9

The local Release build now links a separately installed Release FLTK 1.4.5 SDK.
The previous Debug-only SDK was causing FLTK's WinMain to allocate a console.
An explicit negative configuration check rejects that SDK for Release builds.
All three application tests pass with the Release SDK. PE inspection confirms
Windows GUI subsystem and no AllocConsole import. The staged startup reports
`Console window: none`; ZIP integrity and private installer lifecycle checks pass.

## 24 November 2026: version 0.3.10

Light, Dark and Classic themes, custom CSS reload, invalid-file recovery and
workspace theme persistence pass the native UI tests. Light, Dark and Classic
render artifacts were visually inspected. SQL and pane proportions survive theme
changes, including floating dock windows. All four CTest tests pass, including
the editable JSON translation catalog check.

Obsolete source, build routes and translation generation were removed from the
active tree. Legacy workspace import remains covered by the core tests. Previous
source files are preserved in an ignored local build archive.

The fltk-dock contract test, thirteen release-asset tests, five macOS dependency
audit tests, actionlint and the Razer application boundary check pass. Windows
ZIP staging and isolated Inno Setup install/reinstall/startup/uninstall pass for
0.3.10. The staged application reports no console window. Other platforms still
require their hosted build and runtime checks.

## 25 November 2026: homepage, About link and schema browser

Windows x64 Release build completed with MSVC 2022 and the existing FLTK 1.4.5
SDK. The stale local `PGADM_RELEASE_VERSION=0.3.10` cache override was cleared;
the application uses the source version, 0.3.18. All four CTest tests passed.

The native UI checks now cover counted schema-object groups, partitioned tables,
routine overload signatures/OIDs, category-to-database query targets, translated
category captions and refresh cleanup without a database connection. The About
dialog renders its fixed homepage hyperlink without scrollbars. Its browser
launcher was not invoked automatically by the test.

The exact catalog and routine-inspector SQL extracted from the application
source was also exercised against an isolated PostgreSQL 18.6 cluster. Checks
covered ordinary/partitioned tables, views, materialized views, sequences,
foreign tables, overloaded functions, procedures, trigger functions, a quoted
schema name and reconstructed routine definitions. The temporary server was
stopped afterward; no existing database or credentials were used.

The buildless homepage was rendered locally in headless Chrome. Both themes
passed layout/asset checks at 320, 390, 768 and 1440 logical pixels, without
horizontal page overflow. Theme toggling, persisted preference, system dark
preference and CSS fallback with the page script blocked passed. The desktop
dark rendering and the SVG racing-elephant illustration were visually inspected.
Local asset references and matching application logo/favicon copies were checked.

GitHub Pages settings, remote publication and native macOS/Linux execution were
not changed or validated by these checks.

## 25 November 2026: generated documentation and installer scopes

The website built locally with Jekyll 3.10.0, Kramdown 2.4.0,
jekyll-relative-links 0.6.1 and jekyll-optional-front-matter 0.3.2. The ten source
guides produced HTML pages with shared light/dark styling, sidebar navigation,
source links and links back to the homepage. All 278 local references, assets
and anchors across the eleven HTML pages passed checks. An isolated extra
Markdown file without front matter also received the layout and a sidebar entry.

Headless Chrome served the actual generated output over local HTTP. All eleven
pages passed narrow-screen overflow, image and navigation checks at 320 pixels.
The documentation was also rendered and visually inspected in light/dark mode
at 390 and 1440 pixels; the preference persisted between guide pages.

The Windows 0.4.1 Release build and all four CTest tests passed. Inno Setup 7.1.1
compiled the installer with current-user/all-users selection and mode-dependent
paths. An isolated current-user test passed install/reinstall/startup/uninstall,
checked HKCU registration and preserved separate settings and an untracked query.
The private test identity is kept short to avoid Inno's registry-key shortening.
Actual all-users installation was not run: this session is not elevated.

No GitHub Pages settings or remote deployments were changed. The preview server
and browser were stopped; website build tools remain in the ignored local build
directory and are not application dependencies.

## 26 November 2026: MacBook Air M1 user report

Hans reported that the macOS build worked out of the box on his MacBook Air M1.
This is a real-device user check on Apple Silicon, in addition to the hosted
macOS build workflow. The exact application version, macOS version and individual
feature checks were not recorded. This report does not establish Intel Mac
compatibility, Developer ID signing/notarisation or full macOS feature coverage.

## 26 November 2026: Penthario rename

The Windows x64 Release build produces `penthario.exe`. All four application
CTest checks pass, including the About homepage link and saved-workspace behavior.
The About dialog with the Penthario name and The Master of Transactions slogan
was visually inspected. Release-version checks, thirteen release-asset tests and
five macOS dependency-audit helper tests pass with the renamed artifacts.

The portable ZIP and Inno Setup installer build under the new name. An isolated
current-user installer check covers install/reinstall/startup/uninstall and
preservation of user SQL/settings. Storage paths, credential service and upgrade
identities remain unchanged; no production workspace or vault entries were used.

The Jekyll site builds at `/penthario/`. Navigation for all ten guides, canonical
URLs, metadata, sitemap, Google verification and asset isolation pass checks.
Headless Chrome checks at 320, 768 and 1440 pixels show no page overflow or missing
hero artwork. The homepage with the new brand, slogan and mascot title was
visually inspected. Native macOS/Linux packages with the new name still require
their respective platform workflows; the earlier M1 report applies to the build
tested by Hans before this rename.

## 2 December 2026: current PostgreSQL and release wiring checks

The current Windows/MSVC native binaries passed the existing isolated PostgreSQL
18.6 integration runner again, including its server ownership guard, session/
cancellation, EXPLAIN rollback/savepoint, export and administrative/backup/restore
cases. Its private server was stopped. Existing user databases/workspaces/keys
were not used. Core/translation/XLSX/native UI checks remain 4/4 passed.

The custom macOS notary keychain now travels from the workflow through the real
Bash wrapper and CLI/environment parsing to notarytool submit. Fourteen portable
packaging tests pass without skips, including spaced arguments and failed-submit
propagation; signing/service calls remain mocked. Bash syntax and actionlint pass.
Two Flatpak manifest checks pass with CSS/dock pins matching direct CMake builds.
Actual current Apple signing/Gatekeeper and Linux/Flatpak runtime remain open.

The [functional and usability assessment](PRODUCT-READINESS.md) records the current
pilot-readiness judgment and the remaining task-based user/release qualification.
No end-user usability trial or comparative performance benchmark was conducted.


## 2 December 2026: predictable SQL workflow increment

The Windows/MSVC Release build passes 5/5 CTests: core, translations, XLSX,
native UI and periodic SQL recovery. The recovery test terminates only its owned
probe process after the actual Window timer/background writer publishes two
unsaved Unicode tabs. A fresh process restores active SQL/cursor/dirty state
without connecting or executing. Core cases cover previous-generation fallback,
stale normal-save baselines, preserved corruption, oversized-snapshot rejection
and writer failure reporting. A failed recovery write does not block normal saving.

The disposable PostgreSQL 18.6 runner passes the expanded core suite plus the
native Window workflow probe. Both validate data_directory ownership before
mutations. The probe verifies current-statement/selection/script scope despite
an open plan page, plain Explain versus Analyze rollback, result preservation
across Begin, blocked Commit after failure, Rollback, and exact Unicode/Explain
error positions with refusal after edits. The runner stops its private cluster.
No normal settings, user databases or stored passwords participate.

Local result tests verify exact numeric ordering beyond double precision, numeric
special values, filter/view versus retained-export separation, repeated find and
filtered-out rows. Matching is ASCII case-insensitive, not Unicode collation.
No server-side result filter or implicit SQL rewriting is introduced. Existing
preview limits and explicit whole-script full-export confirmation remain visible.
This does not qualify macOS/Linux packages, physical power loss or a user study.


## 2 December 2026: query forms and contextual plan execution

The combined native save/edit form is exercised for Cancel, invalid names, literal
category dropdown choices, new category text, direct save, case-insensitive
collisions, explicit replacement and rename/category with preserved SQL/bindings.
The real form is rendered as query-save-form.png in the UI fixture. Windows core
cases use a real metadata sharing lock to verify SQL/name rollback after a failed
atomic metadata publication. This is not a two-file power-loss transaction test.

ANALYZE is again an editable native checkbox, with an inline execution warning.
Toolbar Play follows the plan page/option; fixed F5/F7/Shift+F7 remain available.
The disposable PostgreSQL workflow checks contextual Play/tooltip, rollback after
ANALYZE UPDATE, and preserved plan mode after an error so retry cannot become an
ordinary SQL execution. Five CTests include native forms and crash/restart recovery.
All fixture state and server ownership remain isolated from user settings/databases.

The open user test executable was kept running. This iteration's native binaries
are built under build/interaction/usability; the earlier Release binaries remain
separate. No clean-machine packaging or other-platform qualification is implied.


## 3 December 2026: shared themes, tab clicks and table wheel

fltk-dock 0.2.3's nested single-click test fails on the previous source and passes
with per-press content routing. Both the source native suite and independently
installed SDK consumer pass, retaining existing dock/drag/close/overflow cases.

fltk-css 0.1.5 ships canonical light/dark/classic/office CSS plus generated immutable
library sources. Three CSS suites and the installed SDK consumer pass. Palette
checks measure normal/focused field boundary contrast and normal/disabled text;
these are not whole-app accessibility certification. Native compound cases cover
focus in children, disabled state, framed popups and cancellation for all themes.

Penthario's native matrix captures the same form and real category popup in each
theme. Name/category both use CSS field drawing with aligned captions and a helper
gap. Application overlays contain SQL/result/icon rules only. Native tests also
alternate one-click document/output changes after child input and check row-based
wheel movement against the current read-only Windows preference, including reverse,
large deltas, clamping, horizontal input and preserved selection. Zero/page branches
are supported but the test does not change OS settings to force each preference.
No database, normal user workspace or system preference was modified.

The new executable is built separately under build/interaction/themes; open user
processes were left running. Windows native evidence does not establish other
platform/package behavior or a representative usability trial.

## 3 December 2026: SQL copying as a JavaScript array

Windows/MSVC Release builds and the five existing CTests pass. New core cases
verify formatted JavaScript/JSON strings and exact LF-join reconstruction for
quotes, backslashes, controls/NUL, CRLF, empty/trailing lines, Unicode and dollar
bodies. Incomplete SQL is accepted; invalid UTF-8 is reported without replacement.
Native editor cases verify exact selection/whole-query scope and preserved text,
cursor and selection, plus English/Dutch Edit entries. Existing native context
menu dispatch remains covered after adding the copy item. Tests do not write the
OS clipboard or execute SQL; native clipboard interoperability is not a new
qualification claim. No new dependency or storage format is introduced.

The new test executable is build/interaction/javascript-copy/penthario.exe. Earlier
user processes and real settings/databases remain untouched.

## 3 December 2026: menu metrics and 0.4.7 About inventory

Windows/MSVC Release builds and five application CTests pass. Shared fltk-css
0.2.0 source suites pass 3/3 and its independent installed SDK consumer passes
1/1. Standard themes activate ten pixels of extra native menu row space; native
popup cancellation and existing application context actions remain qualified.
Horizontal FLTK menu geometry is unchanged. The two portable Flatpak manifest
checks pass with matching direct/offline CSS pins.

The native About fixture verifies two real tabs, actual target/package version
pairs and project/license URLs. Light/dark library captures were visually inspected.
A separate read-only HTTP HEAD check returned 200 for all eleven license URLs.
The inventory needs no network to display; tests do not follow links in a browser.
Unknown installed versions are marked, and runtime libpq is separate from server
versions. Existing packaged notices cover bundled/transitive dependencies too.

The final Windows executable reports FileVersion and ProductVersion 0.4.7, matching
CMake/About. Local binaries are under build/interaction/release-0.4.7. User apps,
settings and databases were untouched. No fresh clean-machine installer or other
platform runtime qualification is claimed. Release notes are in RELEASE-0.4.7.md;
no GitHub release or tag has been created by this change.

## 3 December 2026: native gutters and selection readability

Shared CSS 0.3.0 source suites pass 3/3 and its installed consumer passes 1/1.
Native tests measure the enlarged popup width/height and select the first row
from the right-side hit region, without padding labels or changing check state.
The extra eight horizontal pixels also enlarge the outer vertical gutter through
FLTK's shared inset metric. Non-default explicit menu boxes remain preserved.
Parser tests check the actual native selected-tree foreground contrast (at least
4.5:1) and neutral active tab surfaces across all four standard themes.

Penthario passes 5/5 CTests and the two portable Flatpak manifest checks. After
adjusting the fixture to show its owned root window before capturing it, the
native UI test passes again. The real light About, white-on-blue tree selection
and translated SQL popup captures were visually inspected. These are isolated
fixtures; no user workspace, clipboard, browser or database was changed. Native
shortcuts/copy/execution actions remain covered by the existing menu tests.

Binaries are under build/interaction/ui-consistency, still version 0.4.7 before
its release draft. The CSS source pin includes the new exported late-menu helper;
matching consumers are rebuilt. Menubar title spacing, ownerless/OS popup geometry
and other-platform runtime qualification remain outside this correction. No true
CSS-off control is implemented; Classic still applies CSS.

## 3 December 2026: shared license grants and removal of legacy import

All eleven original fltk-* projects now carry the owner-approved
LGPL-2.0-only WITH FLTK-exception grant, full FLTK COPYING terms and consistent
current README/source-header declarations. The license audit compares the common
full text and verifies unchanged hashes for independently retained external license
notices. Historical tags and third-party grants were not rewritten. Existing
uncommitted calendar implementation files and writer image.png were not staged.

Penthario ships matching copies for its four widget dependencies, labels them in
About and pins their licensed sources consistently for direct/Flatpak builds.
Both manifest contracts pass. The About license table was visually inspected.
Application licensing, the independent engine and external dependency terms remain
unchanged. No release or tag is created by this change.

The legacy INI import action/host declaration/reader/fixture is removed from source
and the build. Current JSON restore, library/SQL files, profile-vault identity and
crash/restart recovery remain covered: all five Windows application CTests pass.
The dock float control now draws overlapping windows, with unchanged actions/hit
regions. Its native source suite and installed-consumer suite each pass 1/1; its
actual application rendering was inspected. Other-platform runtime qualification
and new clean-machine installer checks were not run for this change.

The separate executable is build/interaction/license-cleanup/penthario.exe,
version 0.4.7. Existing user applications and real settings/databases were untouched.

## 3 December 2026: menu row padding and dock page edges

fltk-css 0.3.1 moves the eight horizontal padding pixels inside measured normal
menu labels. Native row highlights and right-edge hit regions include that space;
the outer popup frame stays two pixels. Labels/paths are not changed. Native
checks, shortcuts, activation and inline submenus remain in use. Readonly menu
arrays exercise native copy-on-write, retained selection and idempotent styling.
All four standard palettes pass pixel checks at both edges of an actual hovered
native popup row. Source CSS suites pass 3/3; installed SDK consumer passes 1/1.

fltk-dock 0.3.0 suppresses the redundant native five-pixel selection strip during
rectangular Tabs painting while preserving the requested tab fill and page bounds.
A three-pixel page-edge marker stays visible after switching and resizing. Source
and independently installed native contract suites each pass 1/1. The actual
page-edge capture was inspected.

Penthario styles late menus after population and pins both shared corrections in
direct and offline builds. All five application CTests and the two portable
manifest checks pass on Windows/MSVC. The SQL context screenshot shows the hovered
JavaScript-copy row with internal side padding; light/dark application captures
show the dock title directly below the tab strip. The UI test was rerun after
adjusting the capture to hover an enabled row. Existing shortcut/menu dispatch,
selection, tabs and crash/restart recovery remain covered.

New executable: build/interaction/tab-menu-rows/penthario.exe (0.4.7). All tests use
owned fixtures, synthetic settings and windows; existing user applications and
real databases/settings were untouched. No new other-platform or installer
qualification, release publication or tag is implied.

## 3 December 2026: native menubar-to-pulldown join

CSS 0.3.2 removes the default native raised-menubar inset, retaining the separate
pulldown frame and all internal row padding. A native menubar test opens real
title/pulldown windows in all four palettes, measures their relative edges and
selects a command. The pulldown starts at the bar bottom with only FLTK's one-pixel
seam; the previous raised geometry leaves three pixels. Source CSS suites pass
3/3 and the installed consumer passes 1/1.

Penthario's direct/offline source pins agree. All five application CTests and two
portable manifest checks pass on Windows/MSVC. Light/dark composite captures show
the owned application root with its separate native menutitle and pulldown windows;
both were visually inspected. Existing input/shortcut/recovery scenarios still
pass. Tests use synthetic settings and owned windows, without desktop input or
real database access. Other platforms and installers were not requalified.

The new executable is build/interaction/menu-join/penthario.exe, version 0.4.7.
Existing running user binaries were left in place.

## 3 December 2026: 0.4.8 translation/release increment

The GUI source audit found missing confirmation, progress, target/search/export
and About messages. The en/nl/de catalog grew from 259 to 425 IDs. Native widget
localization remains in place; dynamic messages now translate at display time.
Known application error IDs are translated at GUI boundaries. SQL, identifiers,
user-defined names, result cells and PostgreSQL/OS/tool diagnostics are retained.
This does not claim translation of external technical diagnostics or arbitrary
future runtime text.

The catalog check now rejects missing literal source IDs and menu-path captions,
unlocalized direct native alerts, duplicate keys, absent language values and
inconsistent newline/printf/Qt placeholders. Runtime coverage exercises all three
locales for structured session completion success/cancel/failure, duration and
transaction state, asserting unchanged server text containing an English
identifier. Workers publish elapsed/cancelled/detail alongside raw diagnostic
text and never access the GUI locale.

Windows/MSVC build and all five CTests pass. After wiring the new runtime case
into the fixture, the native UI suite was rebuilt and passed again. The 425-ID
source/catalog check, release-version resolver and two portable manifest checks
pass. The Dutch native application capture was visually inspected. Tests use
owned settings/windows and no real database/credential operations. No fresh
Linux/macOS runtime or clean-machine installer qualification was performed.

CMake's release base, executable PE FileVersion/ProductVersion and --version all
report 0.4.8. Build: build/interaction/release-0.4.8/penthario.exe. Release notes
are in RELEASE-NOTES.md and docs/RELEASE-0.4.8.md, including the unreleased 0.4.7
work since published 0.4.6. This change publishes no tag or GitHub release.

## 3 December 2026: release-publication triggers and Homebrew formula

Automatic workflow listeners change from push/PR to release: published, following
the owner's choice. workflow_dispatch stays available for explicit retries. The
resolver tests published/action/ref eligibility, numeric versions, tag spelling
and non-release rejection; tests pass. Three portable asset/manifest contracts
also pass, including source trigger routing and absence of duplicate listeners.
Existing release assets/notes are still preserved by the unchanged uploader.

The supplied macOS 0.4.8 log fails before compilation: Homebrew cannot resolve
libpq@18 after the 14 prior packaging tests pass. Installation, SDK prefix lookup
and package-license collection now all use Homebrew libpq. A new synthetic
Homebrew/license-copy test plus strict formula checking in the executed Bash
wrapper pass on Windows: 15/15 macOS packaging tests, no skips. Bash syntax check
passes. This qualifies the regression locally, not an actual new Apple build,
Developer ID import, notarization or Gatekeeper execution.

Remote tag 0.4.8 already points to 073684a. It was not moved, and no existing
release/workflow run was edited or triggered. Re-running that tag uses its old
workflow; a future release must include these fixes. No application source or
version changes are part of this CI correction. Full POSIX release-publisher
scenarios and hosted platform builds were not executed locally for this change.

## 3 December 2026: 0.4.9 version and release notes

CMake's default application version is now 0.4.9. The Windows application target
builds successfully; --version and both PE FileVersion/ProductVersion report
0.4.9. The actual release resolver accepts a published 0.4.9 tag and produces the
matching portable archive name. Application implementation is unchanged in this
version-only increment; prior test evidence remains above.

RELEASE-NOTES.md and docs/RELEASE-0.4.9.md describe the Homebrew fix, published-only
automatic release builds and their local validation limits. The earlier 0.4.8
notes remain available. No tag or release was created; publishing a new 0.4.9 tag
from the updated main branch is the owner's next step. Local executable:
build/interaction/release-0.4.9/penthario.exe.

## 3 December 2026: 0.4.10 ad-hoc macOS packaging

The supplied 0.4.9 log confirms Homebrew succeeds, then the Developer ID import
fails with all six Apple secret values absent. Hans explicitly selected ad-hoc
packages and confirmed no Developer ID is available. Defaults now reflect that
choice for both versioned releases and development builds. A repository variable
or manual input can explicitly select developer-id, retaining strict secret
validation in that mode. Ad-hoc never silently becomes notarized/signed by Apple.

The executed selection script clears identity/profile/keychain in GITHUB_ENV,
records its mode in the summary, and rejects unknown modes. Apple credential
import is guarded by the selected mode. Packaged ad-hoc DMGs include a maintained
opening notice with Apple's official guidance; reports record signing mode.
Native code/dependency/signature and mounted-image checks remain in the packager.

All 17 portable macOS packaging tests pass on Windows, without skips. The actual
selection script runs with synthetic environment/summary files, including stale
credential values, default/ad-hoc/developer-id/invalid modes. Three portable
release/manifest contracts and Bash syntax checks pass. SHA256-verified actionlint
1.7.12 validates all three workflow files (shellcheck/pyflakes disabled); it was
installed only under ignored build/tools for this check.

The Windows application target builds and --version plus PE FileVersion and
ProductVersion report 0.4.10. This host cannot establish an actual successful
macOS compile, Apple bundle execution or Gatekeeper installation. No Apple
account, signing keys or notarization services were accessed by local tests.
No tag/release was created or moved. Release notes are docs/RELEASE-0.4.10.md;
local executable: build/interaction/release-0.4.10/penthario.exe.

## 3 December 2026: native file-clock compile failure

The supplied 0.4.10 log reaches native compilation, then recovery.cpp fails at
std::to_string(file_time_type::duration::rep). Apple's libc++ representation is
an extended integer without a matching to_string overload. A local Clang front-end
reproducer with __int128 produces the same ambiguity; its expected failure is
captured under build/wide-stamp-before.log.

The private formatter now serializes original signed ticks directly, without
clock conversion/narrowing and without negating a minimum signed value. The JSON
envelope remains version 1; existing 64-bit spellings are unchanged. The new
standalone test compiles native file-clock and explicit 128-bit extrema/adjacent
cases through Clang on Windows. The wide checks are syntax qualification only;
MSVC executes the 64-bit cases and reports that limitation explicitly.

The Windows application and tests build successfully. All six CTests pass,
including existing-file baseline restore/stale rejection and forced crash/restart
SQL recovery. The final standalone test additionally passes after adding its
native file-clock type probe. Seventeen portable macOS packaging tests, three
release/manifest contracts and actionlint pass. Other native time conversions
were inspected; the ambiguous file-clock conversion was confined to this path.

macOS now compiles/runs the standalone test before installing/building vendor
libraries, then retains the full existing build/package checks. This host has no
macOS SDK/runner and does not establish a successful hosted build. The next check
is a manual macOS package workflow from main, empty version/ad-hoc; no new release
is required to perform that check. Existing Windows setup.exe/ZIP outputs remain.
No version bump, release publication, tag move or workflow dispatch was performed.
Local Windows executable: build/interaction/recovery-clock-fix/penthario.exe.

## 3 December 2026: 0.4.11 draft preparation

Hans reported the manual macOS workflow green after the file-clock correction.
Read-only GitHub Actions metadata independently confirms workflow_dispatch run
47132894189 at 8b8e523fea19db51ae3aab93fd17bd1579fe2386 completed successfully:
https://github.com/hdijkema/penthario/actions/runs/47132894189
The configured pipeline includes native preflight, compilation/tests, dependency
and signature checks, mounted-DMG smoke checks and artifact upload. Individual
run logs were not re-read here; no physical-device/Gatekeeper or Apple notarization
claim is added.

The release base and notes are now 0.4.11. The Windows application target builds;
--version and PE FileVersion/ProductVersion all report 0.4.11. The resolver accepts
published tag 0.4.11 and returns its matching version/archive. This increment changes
version/documentation only; the prior six application tests and packaging evidence
remain applicable, without rerunning the full suite for a version string change.
No tag/release was created or moved. Release notes: docs/RELEASE-0.4.11.md.
Local binary: build/interaction/release-0.4.11/penthario.exe.

## 3 December 2026: 0.4.12 result naming and About logo

The SQL editor context menu now edits a result annotation for the clicked
statement, with a prefilled name and empty-to-remove behavior. The shared lexer
reports real leading comment spans, including CRLF and duplicate annotations.
Core and native GUI cases cover Unicode, unrelated comments/string/dollar bodies,
neighboring statements, selection/caret mapping, one-step Undo, Cancel, inline
statements and the Dutch context-menu action. Existing five execution shortcuts
continue to dispatch their original actions after the menu insertion. SQL is not
executed by these naming tests and no real databases/user settings are used.

The About logo uses CPU-composited opaque RGB rather than a display-driver alpha
transfer. Native application-page pixel checks pass in Classic, Office, Light
and Dark, with blue/turquoise artwork and theme-matched corners. This is a
compatibility change for the logo reported missing on Windows Server 2019; that
server/RDP environment has not been reproduced locally and needs user confirmation.

The Windows Release application and tests build successfully. All six CTests
pass, including native UI and forced crash/restart SQL recovery. The new GUI
fixture initially sent an incomplete synthetic mnemonic event; supplying its
text/length and FL_SHORTCUT resolved the test-driver failure. --version and
PE FileVersion/ProductVersion report 0.4.12; the release resolver accepts
published tag 0.4.12 and its matching archive. Dutch/German catalog validation
passes for 430 messages. The ordinary Play tooltip names both cursor-statement
F5 and whole-script Ctrl+F5; their execution policy is unchanged.

Release notes are standalone in docs/RELEASE-0.4.12.md and RELEASE-NOTES.md.
No release/tag was created or moved. Existing installer/portable/Mac/Linux release
workflows and source dependency pins are unchanged. No macOS/Linux build is
claimed for this increment. Local binary: build/interaction/release-0.4.12/penthario.exe.
