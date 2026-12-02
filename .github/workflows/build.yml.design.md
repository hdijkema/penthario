# Cross-platform release orchestration

Resolve numeric version/tag metadata once, then call Windows/Linux/macOS builds.
The macOS reusable job receives named Apple signing secrets through workflow_call.
No secret values are committed or printed. Ordinary builds have an empty version;
versioned release publication waits for all required platform jobs. This file
passes credentials, while macos.yml owns the temporary keychain and cleanup.
