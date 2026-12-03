# Translation catalog/source checks

The standalone Python check owns no application state. JSON decoding rejects
duplicate source keys; every message must supply nonempty nl/de strings with
matching newlines and Qt/printf placeholders. The GUI source scan checks literal
tr/input/choice IDs (including adjacent C++ literals), main-menu path components
and direct unlocalized alert calls. Missing IDs fail with file/message details.

This targets the source forms actually used here; it does not parse arbitrary
C++ or classify every literal as UI/SQL/user data. Dynamic cases remain covered
by the native en/nl/de regression and the documented manual source audit. SQL
keywords/proper names may intentionally have identical translations.
