# Lossless recovery clock stamps

This private, GUI-free helper serializes the native signed file-clock tick count
as decimal text. Windows commonly supplies a 64-bit representation while Apple's
libc++ can supply a 128-bit representation. The template is limited to this concrete
variation; it is not an application integer-formatting API.

recoveryStamp takes the native integral value by copy and returns an owned string.
It divides the original value by ten and negates only a remainder in [-9,9], so
minimum signed values never overflow. Zero has one digit, negatives have a single
minus sign and no clock/precision conversion or narrowing is performed. Allocation
failure propagates to the existing recovery error boundary.

recovery.cpp uses it for the version-1 envelope baseline. Existing 64-bit decimal
stamps remain byte-identical; missing-file handling and the envelope format do not
change. Native scalar and wide-integer tests cover extrema, negative/zero values,
values beyond int64 and adjacent wide ticks. No files or user state are accessed.
