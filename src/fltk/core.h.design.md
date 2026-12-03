# SQL and persistence contracts

Core owns the value types shared by the GUI and session worker. Statement retains
the exact SQL and UTF-8 byte offset from splitSql, including leading comments.
Statement.result_names holds absolute byte ranges for all recognized leading
result-name line comments, excluding their LF/CRLF endings. The last annotation
still supplies title; strings, dollar bodies and nested block comments never
become annotations. SqlEditor uses these ranges to edit names without another lexer.
executionRange resolves current-statement, selection or whole-script scope without
executing SQL. Explain uses selected SQL when present, otherwise the cursor's
statement. Empty selection is an error, never an implicit whole-script fallback.
sqlBytePosition converts libpq's one-based character positions to FLTK byte offsets.
Profile serialization excludes passwords; Cell/Section retain exact server values.

File IO uses explicit paths and atomic replacement. No widget or database connection
is owned here. Parser, Unicode position and scope tests live in fltk_core.cpp.

sqlJavascriptArray accepts UTF-8 text independently of SQL validity and returns an
owned JavaScript array literal. Each LF-delimited line becomes one string; blank
and trailing lines and CR bytes are retained. Empty input becomes one empty item.
Joining the items with LF restores the exact input. Invalid UTF-8 throws; this
pure conversion has no clipboard, editor, file or server side effects.

The configuration-directory declaration now describes retained JSON/native-vault
identity; there is no legacy INI import path. Normal persistence is unchanged.
