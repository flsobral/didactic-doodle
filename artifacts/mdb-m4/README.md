# M4 local artifact handoff

M4 staged eight versioned static MDB packages and two separate JVM artifacts.
Generated binaries and clean-consumer logs live in the ignored
`build/mdb-m4/` directory; this directory contains the reviewable package
provenance, checksums, and consumer report. Nothing was uploaded or published.

The static archives contain the installed Board, Magic, and Doodle public
headers, static libraries, and relocatable CMake package exports. Skia, SDL2,
libpng, zlib-ng, FreeType, and platform libraries remain external. Their exact
archive identities and metadata checksums are recorded in
`package-manifest.json`. Package archive paths in that manifest are relative to
`build/mdb-m4/`; `SHA256SUMS` paths are relative to the repository root.

To stage from the same local M2/M3 worktrees and TotalCross dependency checkout:

```sh
python3 scripts/package-mdb-static.py \
  --m2-root /Users/flsobral/repos/didactic-doodle-mdb-luna-m2 \
  --m3-root /Users/flsobral/repos/didactic-doodle-mdb-luna-m3 \
  --depot-root /Users/flsobral/repos/totalcross-depot-tools-mdb-luna-m2
```

After extracting each archive and building the fresh consumer profile, validate
the staged handoff and its local JAR/projection evidence with:

```sh
python3 scripts/finalize-mdb-m4-report.py
shasum -a 256 -c artifacts/mdb-m4/SHA256SUMS
```

The consumer report records architecture and minimum OS/API evidence, link-map
hashes, consumer binary checksums, and whether runtime execution was available.
Linux x86_64, AArch64, and ARMv7 consumers ran in the exact TotalCross v1.0.7
profiles; Win32 x86 is a Release `/MT` cross-link. Android and iOS are
compile/link checks. The desktop JAR passed its Java smoke, and the portable
projection matched all eight classes. The wrong-architecture check confirms a
64-bit macOS CMake consumer rejects the Win32 I386 package during package
discovery.
