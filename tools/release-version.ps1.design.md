# Release metadata resolution

The side-effect-free helper returns Version/Tag/Archive/Publish for a published
release with a tag or an explicit manual version input. ReleaseAction must be
published; other release activities, pushes (including tag pushes) and PRs do not
qualify. Numeric X.Y.Z tags with an optional v prefix retain their original tag
spelling. Invalid versions or missing release tag context throw.

Manual branch requests use a v-prefixed tag; selected-tag requests must match.
An empty manual version returns build-only metadata. It neither contacts GitHub
nor creates/moves a tag or release. build.yml passes the event/action/ref context;
synthetic resolver tests cover eligibility and rejection paths.
