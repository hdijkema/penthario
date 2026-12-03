#!/usr/bin/env python3
"""Validate the editable native JSON catalog, including duplicate source messages."""
import ast
from collections import Counter
from pathlib import Path
import json
import re


def unique_entries(pairs):
    """Reject duplicate keys before JSON decoding can silently overwrite them."""
    result = {}
    for key, value in pairs:
        assert key not in result, f"Duplicate catalog key: {key}"
        result[key] = value
    return result


root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / "translations/fltk-ui.json").read_text(encoding="utf-8"),
                     object_pairs_hook=unique_entries)
assert catalog, "Empty translation catalog"
placeholders = re.compile(r"%L?\d+|%n|%[-+ #0]*\d*(?:\.\d+)?[diuoxXfFeEgGcs]")
for source, translations in catalog.items():
    assert source and isinstance(translations, dict), source
    assert set(translations) == {"nl", "de"}, source
    for language, text in translations.items():
        assert isinstance(text, str) and text, f"{language}: {source}"
        assert Counter(placeholders.findall(source)) == Counter(placeholders.findall(text)), source
        assert source.count("\n") == text.count("\n"), source
# Literal message IDs at the GUI boundary must exist in the catalog. Concatenated
# C++ literals form one ID. Menu paths are constructed before native localization.
literal = r'"(?:\\.|[^"\\])*"'
message_call = re.compile(r'\b(?:tr|safeInput|safePassword|chooseAction)\(\s*((?:' + literal + r'\s*)+)')
menu_call = re.compile(r'\baction\(\s*(' + literal + r')')
raw_alert = re.compile(r'\b(?:fl_alert|fl_message)\(\s*(' + literal + r')')
missing = []
for path in sorted((root / "src/fltk").glob("*.cpp")):
    source = path.read_text(encoding="utf-8")
    for match in message_call.finditer(source):
        message = "".join(ast.literal_eval(token) for token in re.findall(literal, match[1]))
        if message and message not in catalog:
            missing.append(f"{path.name}: missing message {message!r}")
    if path.name == "window.cpp":
        for match in menu_call.finditer(source):
            for caption in ast.literal_eval(match[1]).split("/"):
                if caption and caption not in catalog:
                    missing.append(f"{path.name}: missing menu caption {caption!r}")
    for match in raw_alert.finditer(source):
        message = ast.literal_eval(match[1])
        if message != "%s":
            missing.append(f"{path.name}: untranslated native alert {message!r}")
assert not missing, "\n".join(missing)
print(f"{len(catalog)} catalog messages: Dutch/German values and literal GUI message IDs checked")
