# Historical GNU GMP port dependency (Project 285)

Project 286 replaces the missing third-party GNU GMP build with the independent
GMP32 implementation in `src/userland/gmp32`. The native build no longer reads
`third_party/gmp285/gmp.h` or `gmp.lib`. Project 285 host fixtures still test
against upstream GNU GMP when it is installed. GMP32 is not an upstream GNU GMP
port and does not promise its binary ABI. See `GMP286.md` for current build and
API details.
