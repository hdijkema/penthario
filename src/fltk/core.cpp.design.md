# SQL splitting and execution scope

splitSql scans PostgreSQL strings, quoted identifiers, dollar bodies and nested
comments before accepting a statement delimiter. Each emitted Statement carries
its original byte start. executionRange uses those ranges: a delimiter belongs to
its preceding statement; the following space/comments belong to the next range;
trailing whitespace after the final statement resolves to that statement.
Malformed SQL is rejected before scope resolution; this is lexical splitting,
not a full PostgreSQL semantic parser.

sqlBytePosition walks UTF-8 character boundaries for server diagnostic positions.
The host retains the complete execution snapshot so offsets cannot target edited
SQL. Existing quoting, credential keys and atomic writeFile remain unchanged.
