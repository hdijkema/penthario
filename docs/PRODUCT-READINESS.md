# Functional and usability assessment

Assessment date: 2026-12-02. Target: developers and PostgreSQL administrators who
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

- Windows/MSVC Release application tests passed 4/4, covering core contracts,
  translations, XLSX and synthetic native UI/editor/workspace interactions.
- The current native binaries passed the existing isolated PostgreSQL 18.6 runner
  again on 2026-12-02. Its ownership guard checks the server data directory before
  mutation. The fixture covers independent sessions, stalled-handshake/query
  cancellation, EXPLAIN rollback/savepoints, exports, database/role/privilege and
  maintenance operations, and actual backup/restore. The runner stopped its own
  temporary server. No user database or credentials were used.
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
| Execute SQL | F5 runs selected text or the entire script. | DataGrip distinguishes the current statement, selection and script through explicit execution controls. | Add a clear current-statement action and make execution scope visible. pgAdmin also supports whole-script execution, so F5 itself is not a defect. |
| Explain | The selected output page determines whether the next Run/F5 becomes EXPLAIN; ANALYZE is an option there. | pgAdmin provides explicit Explain/Explain Analyze actions and a graphical plan view. | Separate the execution command from the output page being inspected. A graph can remain later work. |
| Transactions | The target strip shows Autocommit or Transaction open; users issue BEGIN/COMMIT/ROLLBACK in SQL. Open-transaction close/exit prompts exist. | DBeaver exposes mode, Commit/Rollback and pending-transaction controls. | Add discoverable transaction actions and distinguish an aborted transaction needing rollback. The underlying SQL support already exists. |
| Results | Read-only typed grid, selection/copy, cell details and retained/full CSV/XLSX exports. No grid search/sort/filter workflow in ResultTable. | DBeaver provides column/cell context actions for ordering, filtering, navigation and export. | Search, filtering/sorting and clear result-limit/export scope are daily-use priorities. Editing result cells is a separate scope decision. |
| Editor assistance | Syntax coloring, indent/comment/search/replace and prefix completion from keywords, text and loaded catalog names. | DataGrip integrates code assistance, history and statement-oriented execution in its editor. | Basic editing works; semantic completion/error navigation is less developed. |
| SQL errors | Worker messages reach the Messages page; no structured statement-position field is exposed in Event. | pgAdmin underlines failing syntax in the editor and displays server messages. | Preserve statement identity/SQLSTATE/error position and offer navigation to the failed SQL. |
| Workspace | SQL/tabs/targets/layout restore after normal exit; saves also occur for some settings/profile actions. No periodic SQL checkpoint in the 50ms pump. | This assessment does not infer a competitor crash-recovery guarantee. | Add qualified crash recovery for unsaved SQL; distinguish this from ordinary workspace restoration. |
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
- [ ] Make Run statement / Run selection / Run script / Explain / Explain Analyze
  explicit and consistent across menu, toolbar, shortcuts and context menu.
- [ ] Add discoverable Commit/Rollback and a clear failed-transaction state.
- [ ] Add result search and sorting/filtering with an explicit retained-preview
  versus server/full-result scope. Clearly distinguish exporting retained results
  from executing SQL again for a full export.
- [ ] Link errors to the exact statement/line and improve empty/disconnected states.
- [ ] Qualify periodic recovery of unsaved SQL, including crash/restart tests.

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

The release wiring and source-pin corrections are implemented in this increment.
The unchecked items describe the remaining path from the current pilot to
production quality.
