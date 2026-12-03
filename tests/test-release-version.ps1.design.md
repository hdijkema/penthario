# Release metadata contracts

The test calls the actual resolver without GitHub or repository mutations. It
qualifies published release tags and explicit manual numeric versions, preserving
optional-v spelling. Push/PR/tag-push and unpublished release activities cannot
publish. Missing tag context, invalid/unsafe versions and mismatched manual tags
must throw. Empty manual version remains a build-only request.
