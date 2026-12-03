# Windows executable identity

CMake configures the application icon and VERSIONINFO from the same project
version used by About and release packaging. Fixed numeric versions have four
components; display strings retain major.minor.patch. The English/Unicode string
table supplies Explorer file/product version and product identity. This is native
Windows resource metadata, with no runtime settings or database access.

The Release build is checked through the resulting executable's VersionInfo.
