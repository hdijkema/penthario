# Ad-hoc DMG opening notice

The maintained plain-text notice identifies the absence of Developer ID and Apple
notarization, the Applications installation shortcut and possible first-launch
blocking. It links to Apple's official per-app opening guidance without changing
or recommending global security settings. package-macos.py copies it into the DMG
root only in ad-hoc mode; it is separate from application data and signed code.
