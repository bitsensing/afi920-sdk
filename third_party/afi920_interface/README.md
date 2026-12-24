# Vendored AFI920 interface headers

Public SOME/IP and ISO 23150 C headers of the AFI920 interface v1.3.0,
copied from the bitsensing AFI920 interface definitions (commit 09fefa2).
Only the headers the SDK build includes are vendored, plus the PMOI
serializer `AFI920/bts_iso23150_pmoi.c` that `test_pmoi_parser` builds its
reference frames with; `src/CMakeLists.txt` adds
`third_party/afi920_interface/src/c` to the include path.
