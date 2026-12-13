# AGENTS.md — libosmscout

## Project Identity

- **What**: C++20 library for offline OSM map rendering, routing, and location lookup
- **Version**: 1.1.1
- **Homepage**: http://libosmscout.sourceforge.net/
- **Support**: Matrix `#libosmscout.matrix.org`, mailing list on SourceForge

## Repository Map

Each directory is a standalone CMake/Meson subproject:

| Directory | Purpose |
|-----------|---------|
| `libosmscout/` | **Core library** — types, db, routing, location, IO, util |
| `libosmscout-map/` | Abstract map rendering layer |
| `libosmscout-map-agg/` | AGG (Anti-Grain Geometry) renderer |
| `libosmscout-map-cairo/` | Cairo renderer |
| `libosmscout-map-opengl/` | OpenGL renderer |
| `libosmscout-map-svg/` | SVG output renderer |
| `libosmscout-map-qt/` | Qt renderer |
| `libosmscout-map-directx/` | DirectX renderer (Windows) |
| `libosmscout-map-gdi/` | GDI renderer (Windows) |
| `libosmscout-map-iosx/` | iOS renderer |
| `libosmscout-map-binding/` | Map binding layer |
| `libosmscout-import/` | OSM → native binary format import pipeline |
| `libosmscout-client/` | Client query libraries — `include/osmscoutclient/routing/RouteStep.h` is the public route step model (with `RouteStepCollector` and `RouteStepBuilder` next to it) |
| `libosmscout-client-qt/` | Qt client |
| `libosmscout-gpx/` | GPX data support |
| `libosmscout-binding/` | Java JNI bindings |
| `libosmscout-kotlin/` | Kotlin bindings |
| `libosmscout-extern/` | External dependency wrappers (glm, zlib, etc.) |
| `libosmscout-test/` | Test utilities, routing verification |
| `Demos/` | QML demo applications |
| `Tests/` | Test suite (Catch2-based) |
| `OSMScout2/` | Main desktop/mobile Qt app |
| `OSMScoutOpenGL/` | OpenGL-based app |
| `MCPServer/` | Map tile server (openapi2.json) |
| `Import/` | CLI import tool |
| `BasemapImport/` | Basemap-level import |
| `Android/` | Android apps (OsmScoutLib, OsmScoutViewer, OsmScoutBenchmark) |
| `Apple/` | macOS/iOS apps |
| `StyleEditor/` | Interactive style editor |
| `PublicTransportMap/` | Public transport demo |
| `WellScoutedRoute/` | Routing demo |
| `DumpData/` | Data debug/dump tool |
| `Java/` | Java examples (location lookup, routing, renderer, open db) |
| `stylesheets/` | `.oss` (styles) and `.ost` (type defs) style definitions, including the German and English description of every type and feature (`DESC` blocks, see `guidelines/TypeDescriptions.md`) |
| `Documentation/` | Build guides, style syntax docs, notes per platform; `MapRepository.md` documents the map repository pipeline (imports manifest, region index, basemap configuration, db.json metadata, regeneration script including the basemap step, container, client update check); `FavoritesFileFormat.md` documents the client favorites file (format versions, ordered groups, favorites and their attributes, star order, compatibility and the planned end of the pre-version read path) |
| `setup/` | (empty — reserved for dev setup scripts) |
| `scripts/` | cppcheck.sh, check-jni-signatures.sh, check-vector-self-append.sh (tree check for appends that read an element of the sequence they append to), etc.; `mapgen/` holds the map regeneration script (`mapgen.sh`), the basemap step (`mapgen-basemap.sh`), example configs (`imports.example.json`, `names.example.json`, `basemap.example.json`), nginx example, the client-check and basemap-check test harnesses, and the mapgen Dockerfile |
| `ci/` | Docker build configs |
| `packaging/` | Platform packaging |
| `webpage/` | Project website source |
| `subprojects/` | Meson subproject wraps (glm, glew, libxml2, zlib, liblzma, libpng, protobuf) |

## Build Systems

Two build systems maintained in parallel:

### CMake (primary)
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
- Root: `CMakeLists.txt`
- Each subproject has its own `CMakeLists.txt`
- Features gated by `OSMSCOUT_BUILD_*` options
- Qt version selectable via `QT_VERSION_PREFERRED` (6 or 5)
- macOS frameworks: `OSMSCOUT_BUILD_FRAMEWORKS`

### Meson (alternative)
```
meson setup build
meson compile -C build
```
- Root: `meson.build`
- Per-subproject `meson.build` files
- Supports shared/static via `default_library`

### Running Tests

CMake:
```bash
cd build && ctest -j 2 --output-on-failure
# With GUI tests (requires X server or xvfb):
cd build && xvfb-run ctest -j 2 --output-on-failure
# Single test:
cd build && ctest -R <TestName> --output-on-failure
```

Meson:
```bash
meson test --timeout-multiplier 2 -C build --print-errorlogs
```

Environment variables for tests:
- `QT_QPA_PLATFORM=offscreen` — required for running Qt-based tests without X server (e.g. in docker containers)
- `TESTS_TOP_DIR=<source>/Tests` — some tests need path to test data
- `TESTS_TMP_DIR=<build>/Tests` — some tests need writable temp dir

### Building with AddressSanitizer + UndefinedBehaviorSanitizer

```bash
cmake -B build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address -fsanitize=undefined" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address -fsanitize=undefined" \
  -DOSMSCOUT_BUILD_TOOL_OSMSCOUT2=OFF \
  -DOSMSCOUT_BUILD_TOOL_OSMSCOUTOPENGL=OFF \
  -DOSMSCOUT_BUILD_DEMOS=OFF \
  -DOSMSCOUT_BUILD_TOOL_STYLEEDITOR=OFF \
  -DOSMSCOUT_BUILD_BINDING_JAVA=OFF \
  -DCMAKE_UNITY_BUILD=ON -G "Ninja"

cmake --build build-asan
cd build-asan && ctest -j 2 --output-on-failure --exclude-regex "PerformanceTest"
```

Notes:
- PerformanceTest is excluded because UI libraries leak on exit; run separately with `ASAN_OPTIONS=detect_leaks=0`
- Works with both GCC and Clang
- CI runs this on every PR (see `.github/workflows/sanitize_on_ubuntu_26_04.yml`)
- **A sanitizer runtime has to be the only allocator interposer in the binaries of this build.** The
  configuration therefore turns the heap profiler (gperftools' tcmalloc) off when it sees a sanitizer
  in the flags; the configure output names the profiler and the reason. Two interposers in one binary
  make each of them free the other's pointers, which a hand run of the performance tool reports as
  `Attempt to free invalid pointer` of tcmalloc with the offending free in the first library that frees
  such a pointer - a false diagnosis, not a defect of the program. Check a configuration with
  `ldd build-asan/Tests/PerformanceTest* | grep tcmalloc` (no output is the wanted result); a sanitizer
  enabled through a toolchain file or a compiler wrapper is not detected, so check it by hand there.
  Pass `-DPERF_TEST_GPERFTOOLS_USAGE=ON` only deliberately. See
  `openspec/changes/fix-sanitizer-allocator-conflict`, and note that an existing build directory keeps
  its cached option until `cmake -U PERF_TEST_GPERFTOOLS_USAGE <dir>` is run.

### Dependencies
- **Conan**: `conanfile.txt` (loaded automatically when `conanbuildinfo.cmake` exists)
- **vcpkg**: Three profiles — `vcpkg_full.json`, `vcpkg_medium.json`, `vcpkg_minimum.json`
- **Subprojects** (Meson): wraps in `subprojects/`
- **System**: Standard OSM dependencies (libxml2, protobuf, libpng, zlib, etc.)
- **`nlohmann_json`**: header-only JSON library used by `libosmscout-import` (`db.json`), `libosmscout-client` (its public headers include `<nlohmann/json_fwd.hpp>`), the tests and the MCPServer. A system installation is preferred; when there is none, the copy vendored in `dependencies/nlohmann_json/` is used. Both build systems expose it the same way: the CMake target `nlohmann_json::nlohmann_json` (`cmake/nlohmann_json.cmake`) and the Meson `jsonDep` (root `meson.build`). Always include it as `<nlohmann/json.hpp>` / `<nlohmann/json_fwd.hpp>` and link that target, never a private copy.
- **`freetype`**: optional for `libosmscout-map` (the family name of a configured font file is read out of it) and for `libosmscout-map-cairo`, where it is also used to draw the face of a configured font file without Pango. Both are feature-gated (`OSMSCOUT_MAP_HAVE_LIB_FREETYPE`, `OSMSCOUT_MAP_CAIRO_HAVE_LIB_FREETYPE`), so a build without FreeType keeps a font name unchanged and passes it on as it is.
- **`fontconfig` and the FreeType font backend of cairo**: optional for `libosmscout-map-cairo` (`OSMSCOUT_MAP_CAIRO_HAVE_LIB_FONTCONFIG`, `OSMSCOUT_MAP_CAIRO_HAVE_LIB_CAIRO_FT`). Fontconfig is what Pango before 1.56 needs to serve a configured font file (Pango 1.56 and later adds the file to the font map of the painter), and `cairo-ft` is what the Pango-less variant draws such a file with. Without either, that variant falls back to resolving the family of the file.

## CI/CD

GitHub Actions in `.github/workflows/`:

| Workflow | Platform |
|----------|----------|
| `build_and_test_on_ubuntu_26_04.yml` | Linux (gcc/clang) |
| `build_and_test_on_osx.yml` | macOS |
| `build_and_test_on_ios.yml` | iOS |
| `build_and_test_on_msys.yml` | Windows/MinGW (UCRT64) |
| `build_and_test_on_vs2025.yml` | Windows/MSVC |
| `build_on_ubuntu_26_04_qt_android.yml` | Android NDK |
| `sanitize_on_ubuntu_26_04.yml` | Sanitizer builds |
| `sonar.yml` | SonarQube analysis |
| `mapgen_image.yml` | Map repository container images — build, smoke test, publish to GitHub Packages on main-branch commits, prune old builds |
| `release.yml` / `release_latest.yml` | Release automation |
| `webpage.yml` | Website build |

Note: `build_and_test_on_vs2025.yml` caches vcpkg-built dependencies as NuGet packages in the GitHub Packages feed (`nuget.pkg.github.com/Framstag`), versioned by vcpkg ABI hash. The cache self-heals after runner image/toolchain updates; the workflow needs `packages: write` permission for the `GITHUB_TOKEN`.

Note: the macOS jobs name their runner image version instead of a `-latest` alias — currently
`macos-26`, the GA arm64 macOS image (Xcode 26) — so that an image move is a reviewed change. The
macOS 14 image was retired on 2026-11-02 (`actions/runner-images#13518`), and a retired label fails
every job that names it. The iOS job passes `CMAKE_OSX_DEPLOYMENT_TARGET=15` because that is the
lowest deployment target Xcode 26 accepts; the shipped Apple projects declare lower values (see
`TODO.md`).

Note: the Linux jobs name their runner image version instead of a `-latest` alias — currently
`ubuntu-26.04`, the GA Ubuntu image — for the same reason as the macOS jobs. The Ubuntu 22.04 images
enter deprecation on 2026-09-17 and are unsupported from 2027-04-17
(`actions/runner-images#14254`), and the `ubuntu-latest` alias moves to 26.04 in November 2026
(`actions/runner-images#14748`). The Ubuntu 26.04 jobs install `libcatch2-dev` rather than the
`catch2` name, which that release keeps only as a transitional package, and the memory sanitizer job
installs `clang-21` from the release archive instead of adding the `apt.llvm.org` repository of an
older release.

Note: both `build_and_test_on_msys.yml` jobs run in the MSYS2 UCRT64 environment, which each
setup step names with `msystem: UCRT64`, and every package they install carries the
`mingw-w64-ucrt-x86_64-` prefix. The action defaults to MINGW64, which MSYS2 marks deprecated and
whose repository MSYS2 keeps dropping leaf packages from (glfw and skia went on 2026-11-18,
`MINGW-packages#33705` and `#33714`), so a MINGW64 install list aborts with
`error: target not found` before anything is configured. The package prefix follows from the
environment: `MINGW_PREFIX` is `/ucrt64`, and the `DXSDK_DIR`, font-configuration and test-`PATH`
steps read it rather than naming an environment. `suppress-deprecation-warnings` is therefore gone
from both jobs instead of acknowledging the deprecated environment.

Note: both `build_and_test_on_msys.yml` jobs provision the repository's Liberation font ("Provide the font the font-dependent tests measure against") and verify the font and locale environment ("Verify the font and locale environment") before the build, and both test steps declare the same locale (`LANG: en_US.utf8`, `LC_ALL=C`). The font-dependent tests configure the bundled font file as the font name; a backend that resolves a font by family serves the face of that file (see the `font-management` capability), which is what makes them measure the repository font on every host instead of the fonts a runner happens to provide.

## Code Conventions

### Language & Standards
- **C++20** with `CMAKE_CXX_EXTENSIONS OFF` (no GNU extensions)
- MSVC: `/bigobj`, `/fp:fast`, selected warning disables (`/wd4251`, `/wd4456`, `/wd4458`)
- macOS: ObjC++ ARC enabled for platform code
- Namespace: `osmscout` for all public API
- No STL replacement — standard C++ throughout

### File Layout (core library pattern)
```
libosmscout/
  include/osmscout/      ← Public headers
    db/  routing/  location/  io/  util/  feature/  system/
    elevation/  navigation/  async/  cli/  log/  ost/  poi/
    projection/  private/
  src/osmscout/           ← Implementation files (mirrors include layout)
```

### Style & Quality
- Formatting: `.uncrustify` config (Uncrustify)
- Static analysis: `.clang-tidy` config
- Spell check: `cspell.json`
- Unit tests: `Tests/` (Catch2-based)
- No mocking framework observed
- Avoid asserts that user input can trigger

### Style Files
- `.oss` — Style definitions (e.g., `standard.oss`, `cycle.oss`, `railways.oss`)
- `.ost` — Type definitions (e.g., `map.ost`, `contour_lines.ost`, `motorways.ost`), including the
  German and English description of each type and feature; the wording they follow, the syntax and
  the types that deliberately carry none are in `guidelines/TypeDescriptions.md`
- Located in `stylesheets/`

### Error Handling
- Moving toward Status-based error codes
- Legacy code may still use asserts

## C++ Coding Style

See [CodeStyles.md](guidelines/CodeStyles.md) for full guide derived from actual code.
See [FileFormatVersion.md](guidelines/FileFormatVersion.md) for when a type config / database file format version bump is required.
Covers naming, indentation, braces, classes, methods, pointers, enums,
include order, comments, formatting, header guards, templates, and error handling.
## Architecture Overview

```
                     +--------------------+
                     |  OSM XML / PBF     |
                     +--------+-----------+
                              |
                              v
                     +--------+-----------+
                     |  libosmscout-import |  ← OSM → native binary
                     +--------+-----------+
                              |
         +--------------------+--------------------+
         v                                         v
+--------+----------+                +-------------+---------+
|  libosmscout      |                | libosmscout-client    |
|  Core DB / types  |                | Query API             |
|  Routing          |                +-----------------------+
|  Location lookup  |
|  Geo math / IO    |
+--------+----------+
         |
         v
+--------+----------+
|  libosmscout-map   |  ← Abstract rendering API
+--------+----------+
         |
         +-----+------+------+------+-----+------+------+------+
         v      v      v      v      v     v      v      v      v
       AGG   Cairo  OpenGL   Qt    SVG  DirectX  GDI   iOSX  Binding
```

### Module Quick Reference (libosmscout core)

| Module | Description |
|--------|-------------|
| `db/` | Database I/O — type registry, tile storage, area/way/node indexes |
| `routing/` | Routing algorithm, data structures, cost functions |
| `location/` | Location lookup, reverse geocoding, address search |
| `io/` | Low-level file I/O — file readers/writers, compression, CRC-32 checksums (`osmscout::Crc32`, `osmscout::ComputeFileCrc32`) |
| `util/` | Geometry (GeoCoord, Pixel, Point), projections, math helpers |
| `feature/` | OSM feature definitions mapped to rendering |
| `system/` | Platform abstractions (clock, thread, memory mapped files) |
| `elevation/` | Elevation / SRTM data handling |
| `navigation/` | Turn-by-turn navigation instruction generation |
| `async/` | Async execution, parallel processing, cancellation |
| `cli/` | Command-line flag parsing utilities |
| `log/` | Logging framework |
| `ost/` | OSM Style Template processing |
| `poi/` | Points of interest handling |
| `projection/` | Map projection implementations (Mercator, etc.) |
| `private/` | Internal implementation details, not public API |

### Key Data Types
- `Node`, `Way`, `Area` — Core OSM geometry types
- `TypeConfig`, `TypeInfoSet` — Type system for OSM tags → renderable features
- `Tag` — Key/value tag pairs
- `GeoCoord` — Geographical coordinate
- `Pixel` — Raster screen coordinate
- `Route`, `RouteDescription` — Routing results
- `GroundTile`, `PublicTransport` — Specialized data
- `ObjectRef` — Generic reference to any OSM object

## Conventions for AI Agents

### Navigation
- **Headers first**: Public API contracts live in `include/osmscout/`. Start here.
- **Implementation**: `src/osmscout/` mirrors header layout
- **Rendering changes**: Find the right map backend in `libosmscout-map-{name}/`
- **Import pipeline**: Code in `libosmscout-import/`
- **Style/visual changes**: `stylesheets/` — `.oss` (rules), `.ost` (type mapping)
- **Tests**: `Tests/` for unit tests, `libosmscout-test/` for test utilities

### Common Patterns
- No DI framework — objects are constructed manually
- Most classes accept `osmscout::TypeConfigRef` for type information
- File I/O uses custom scanner/writer classes in `osmscout::io`
- Map rendering goes through `MapRenderer` interface per backend
- Styles are applied via `StyleConfig` which loads `.oss`/`.ost` files
- A pattern image is an icon image: an entry point that renders a stylesheet passes its image directories to both `MapParameter::SetIconPaths` and `MapParameter::SetPatternPaths` (the demos' `DrawMap.h`, `OSMScoutOpenGL`, the Qt client, Apple and both Android apps); a render without a pattern image source reports it instead of silently drawing the solid fill, and `StyleConfigSymbolsTest` resolves every pattern reference of the shipped stylesheets against the shipped `libosmscout/data/icons/14x14/standard`

### Pitfalls
- Two build systems (CMake + Meson) both must be updated for structural changes
- Assert violations on invalid user data are considered bugs
- Platform-specific code scattered across `#ifdef` and `system/` — check Android, Apple, Win32 guards
