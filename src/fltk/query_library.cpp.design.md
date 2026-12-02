# Query file and metadata publication

Names and metadata are validated before mutations. SQL and JSON publication use
writeFile atomic replacement. save retains original SQL until metadata succeeds;
edit prepares metadata, renames, and publishes it once. Caught failures attempt
SQL/name rollback and explicitly report rollback failure. These guarantees cover
ordinary IO failures, not a cross-file power-loss transaction or concurrent writers.
Core tests cover name/category/width preservation, case collisions and Windows
sharing-lock failures where metadata is readable but cannot be replaced.
