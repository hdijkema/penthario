# Cross-platform release orchestration

Resolve numeric version/tag metadata once, then call Windows/Linux/macOS builds.
The macOS reusable job receives named Apple signing secrets through workflow_call.
No secret values are committed or printed. Ordinary builds have an empty version;
versioned release publication waits for all required platform jobs. This file
passes credentials, while macos.yml owns the temporary keychain and cleanup.

Automatic orchestration now subscribes only to release: published. Push/PR/tag
events are absent. workflow_dispatch remains an explicit retry/build-only path.
The resolver receives github.event.action and only qualifies published releases
with a numeric tag; final package attachment waits for all platform jobs. GitHub
draft creation/edits do not trigger Actions. A previously tagged workflow is not
changed by updating main; no tag/ref rewriting is part of this workflow.

The caller passes an explicit macOS signing mode: manual input, repository
MACOS_SIGNING_MODE variable, or ad-hoc default. Missing optional Apple secrets
therefore do not block an ad-hoc release. Developer ID remains explicitly selectable.
