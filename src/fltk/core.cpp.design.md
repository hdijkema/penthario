# SQL splitting and execution scope

splitSql scans PostgreSQL strings, quoted identifiers, dollar bodies and nested
comments before accepting a statement delimiter. Each emitted Statement carries
its original byte start. executionRange uses those ranges: a delimiter belongs to
its preceding statement; the following space/comments belong to the next range;
trailing whitespace after the final statement resolves to that statement.
Malformed SQL is rejected before scope resolution; this is lexical splitting,
not a full PostgreSQL semantic parser.

Each Statement also carries all recognized leading result-name comment ranges,
in source order and absolute UTF-8 byte coordinates. Line endings are excluded
from both the annotation match and its range, including CR in CRLF files. The
last matching annotation supplies the effective title as before. SqlEditor uses
the ranges to replace or remove metadata without scanning SQL syntax again.

sqlBytePosition walks UTF-8 character boundaries for server diagnostic positions.
The host retains the complete execution snapshot so offsets cannot target edited
SQL. Existing quoting, credential keys and atomic writeFile remain unchanged.

sqlJavascriptArray splits text on LF without trimming, then uses the existing
nlohmann JSON serializer for quotes, backslashes and control characters. Its
two-space-indented array is also valid JavaScript source. Ordinary UTF-8 stays
readable; U+2028/U+2029 are escaped for older JS parsers. Trailing empty lines and
CR bytes survive a consumer's array.join("\n"), including CRLF source. It does not
parse statements, so incomplete SQL and dollar-quoted bodies copy unchanged.
fltk_core.cpp tests formatting, exact reconstruction, Unicode and invalid UTF-8.
