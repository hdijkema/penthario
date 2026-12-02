# Workspace recovery contract

WorkspaceRecovery owns a writer thread for one explicit settings path. submit
accepts a copied JSON workspace, coalescing any snapshot not yet being written.
flush waits for publication and throws on an IO failure; error copies that failure
for nonmodal GUI reporting. Destruction drains pending work and joins.

restore returns a validated checkpoint only if its normal-settings file timestamp
matches. A newer normal save supersedes the recovery copy. The previous generation
is tried when the primary is damaged; two unreadable copies are preserved and
reported, not silently replaced. Recovery restores SQL/targets, never connections,
transactions or query execution. Passwords and results are not included.
