# Functional and usability assessment

Assessment date: 2026-12-03. Target: developers and PostgreSQL administrators who
already know SQL. Scope: the current Windows native application and the release
scripts in this checkout. Other products are compared using their official current
documentation, not a timed hands-on benchmark or a participant usability study.

## Judgment

Penthario has a working, tested PostgreSQL core and is suitable for a controlled
pilot with experienced SQL users. A broad production release with the daily
interaction quality expected of established database tools is not yet qualified.
The recently corrected menus, checkbox input and themes were expected baseline
behavior; their repair alone does not establish overall product readiness.

The database/editor/results layout is familiar. Independent sessions, visible
connection targets, bounded result previews, exact-value exports, native password
storage and common administration operations are useful strengths. A focused
read-only result viewer is a valid product scope; feature count need not match a
complete database IDE. Comparable startup/performance superiority is not measured.

## Current evidence

- Windows/MSVC Release application tests passed 5/5, covering core contracts,
  translations, XLSX, native UI/editor/workspace interactions and an actual
  owned-process crash/restart of periodic SQL recovery.
- The current native binaries passed the existing isolated PostgreSQL 18.6 runner
  again on 2026-12-02. Its ownership guard checks the server data directory before
  mutation. The fixture covers independent sessions, stalled-handshake/query
  cancellation, EXPLAIN rollback/savepoints, exports, database/role/privilege and
  maintenance operations, and actual backup/restore. The runner stopped its own
  temporary server. The added native host workflow also verifies explicit scope,
  transaction controls, failed-transaction recovery and Unicode/stale error
  navigation. No user database or credentials were used.
- Fourteen macOS helper/routing tests pass, including the real Bash wrapper with
  synthetic tools. Developer ID signing, credential lookup at Apple, notarization
  and Gatekeeper are still untested on a real Mac for this correction.
- Two portable Flatpak manifest tests pass and verify that offline CSS/dock source
  pins match direct CMake builds. This is not a Linux/Flatpak runtime qualification.
- Existing validation records include earlier isolated Windows installer checks
  and Hans's M1 user report; their dates/scope remain in [VALIDATION.md](VALIDATION.md).
- There is no recorded task-based usability study with representative users.

## Comparison of daily workflows

| Area | Penthario now | Established reference behavior | Assessment |
| --- | --- | --- | --- |
| Execute SQL | Explicit statement (F5), selection (Shift+F5), script (Ctrl+F5), Explain (F7) and Analyze (Shift+F7), shared by menu/toolbar/context. | DataGrip distinguishes the current statement, selection and script through explicit execution controls. | Implemented; lexical scope and host routing tested. No semantic SQL parser is claimed. |
| Explain | Explicit Explain/Analyze actions; toolbar Play follows the plan page and editable ANALYZE, with an inline execution warning and rollback/savepoint cleanup. | pgAdmin provides explicit Explain/Explain Analyze actions and a graphical plan view. | Contextual Play is intentional and its tooltip names the action. Fixed F7/Shift+F7 remain available. A graphical plan remains later work. |
| Transactions | Begin/Commit/Rollback controls on the active tab session; failed state explicitly requests Rollback and blocks Commit. SQL transaction commands and close/exit prompts remain. | DBeaver exposes mode, Commit/Rollback and pending-transaction controls. | Basic discoverable controls implemented and tested. A full transaction inspector is outside this increment. |
| Results | Read-only typed grid with loaded-row filter/sort, visible-cell find, selection/copy, details and explicit retained/full exports. | DBeaver provides column/cell context actions for ordering, filtering, navigation and export. | Local scope is explicit; full export confirms whole-script re-execution. Server-wide filtering/sorting is explicit SQL. Editing cells is a separate scope decision. |
| Editor assistance | Syntax coloring, indent/comment/search/replace and prefix completion from keywords, text and loaded catalog names. | DataGrip integrates code assistance, history and statement-oriented execution in its editor. | Basic editing works; semantic completion/error navigation is less developed. |
| SQL errors | Structured SQLSTATE, statement identity and source position; Go to SQL error navigates only while the original editor snapshot still matches. | pgAdmin underlines failing syntax in the editor and displays server messages. | Exact navigation including Unicode/Explain prefixes is tested. Inline squiggles remain optional refinement. |
| Workspace | Ordinary restoration plus five-second background checkpoints with previous-copy fallback, atomic publication and no session/query replay. | This assessment does not infer a competitor crash-recovery guarantee. | Forced termination/restart is tested. Physical power loss, competing processes on one settings path and filesystem durability are not qualified. |
| Administration | PostgreSQL browsing, definitions, roles/privileges, maintenance and backup/restore. | pgAdmin exposes a broader PostgreSQL administration environment. | Keep monitoring, ERD/debugging and other documented non-goals outside the release gate. Validate the promised everyday tasks. |

Primary references, checked 2026-12-02:

- [pgAdmin Query Tool](https://www.pgadmin.org/docs/pgadmin4/latest/query_tool.html):
  execution, results, errors and Explain interaction.
- [DBeaver transaction modes](https://dbeaver.com/docs/dbeaver/Auto-and-Manual-Commit-Modes/)
  and [data filters](https://dbeaver.com/docs/dbeaver/Data-Filters/): explicit
  transaction and result exploration controls.
- [DataGrip code editor](https://www.jetbrains.com/help/datagrip/code-editor.html)
  and [execution settings](https://www.jetbrains.com/help/datagrip/query-execution.html):
  current-statement/selection/script scope and editor assistance.

The comparison concerns documented workflows. It does not claim that competing
tools are uniformly intuitive, bug-free or faster/slower, or that commercial
components should be incorporated into Penthario.

## Sub-plan before a general production release

### 1. Predictable SQL and result operation

- [x] Repair result/editor/saved-query context actions and nested tab input.
- [x] Correct inactive tabs, palette changes and incremental translation embedding.
- [x] Make Run statement / Run selection / Run script / Explain / Explain Analyze
  explicit and consistent across menu, toolbar, shortcuts and context menu.
- [x] Add discoverable Commit/Rollback and a clear failed-transaction state.
- [x] Add result search and sorting/filtering with an explicit retained-preview
  versus server/full-result scope. Clearly distinguish exporting retained results
  from executing SQL again for a full export.
- [x] Link errors to the exact statement/line and improve empty/disconnected states.
- [x] Qualify periodic recovery of unsaved SQL, including crash/restart tests.

- [x] Combine library name/category entry with inline validation and explicit replacement.
- [x] Keep direct save for existing library queries; reuse the form for metadata editing.
- [x] Make plan Play contextual with editable ANALYZE, an inline warning and safe retry.

- [x] Correct one-click tab routing after native child input and row-based wheel movement.
- [x] Share standard CSS themes/compound field frames; capture each form/popup theme.

### 2. Representative user check

- [ ] Have 3-5 SQL-capable users perform connection/database selection, single-query
  execution, script execution, rollback, result search/copy/export, saved-query
  reopening and error recovery on a disposable database.
- [ ] Record help needed, wrong targets/actions and completion failures. In
  particular, users must correctly predict execution and transaction scope.
- [ ] Check keyboard/context-menu parity, high DPI, resizing and both palettes.
  Complete native clipboard/accessibility checks independently of synthetic events.

These are proposed acceptance tasks, not completed user research or an industry
certification. Intuitiveness should be judged from observed tasks, not screenshots
or the number of successful automated assertions.

### 3. Release qualification

- [x] Fix custom notary-keychain routing and regression-test workflow/shell/CLI.
- [x] Align Flatpak CSS/dock pins with the qualified direct-build source versions.
- [x] Repeat the disposable PostgreSQL integration suite on the current Windows build.
- [ ] Qualify current clean Windows install/upgrade/uninstall and workspace preservation.
- [ ] Run current native Linux/macOS packages; validate actual Apple signing,
  notarization and Gatekeeper on a clean machine.
- [ ] Add target server/authentication/TLS/failure and large-result endurance cases
  appropriate to the supported user environments; document exact supported limits.

The five predictable-operation items are implemented. The implementation and
exact user-visible scope are documented in [DEVELOPMENT.md](DEVELOPMENT.md).
The unchecked user/platform acceptance tasks remain release gates; passing native
contract tests is not evidence that a representative usability trial has happened.
