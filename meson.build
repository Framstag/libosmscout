project('libosmscout',
        'cpp',
        version: 'latest',
        meson_version: '>=1.9.0',
        default_options: ['cpp_std=c++20', 'buildtype=debugoptimized', 'warning_level=3'],
        license: 'LGPL')

libraryVersion='1.1.1'

# Additional programming languages

if build_machine.system()=='darwin'
  add_languages('objcpp', native: false, required: true)
  # Workarounds...
  add_project_arguments(['-fobjc-arc', '-std=c++20'], language: 'objcpp')
  add_project_link_arguments(['-dynamiclib'], language: 'objcpp')
endif

javaSupport = add_languages('java', native: false, required: false)

compiler = meson.get_compiler('cpp')

# Check for specific compiler options

if get_option('default_library')=='shared'
  if compiler.get_id()=='gcc' and compiler.version().version_compare('>=4.8.0')
    haveVisibility=true
  else
    haveVisibility=false
  endif
else
  haveVisibility=false
endif

if compiler.get_id()=='msvc'
  # Allow the compiler to fork itself for faster compiling
  # add_project_arguments('/MP', language: 'cpp')

  # Allow the compiler to create bigger object files
  add_project_arguments('/bigobj', language: 'cpp')

  # Do not warn regarding insecure function calls
  add_project_arguments('-D_CRT_SECURE_NO_DEPRECATE', language: 'cpp')
  add_project_arguments('-D_CRT_NONSTDC_NO_DEPRECATE', language: 'cpp')
  add_project_arguments('-D_USE_MATH_DEFINES', language: 'cpp')

  # Fast floatinglmg point processing
  add_project_arguments('/fp:fast', language: 'cpp')

  # Disable some over-eager compiler warnings
  add_project_arguments(['/wd4251', '/wd4456', '/wd4458'], language: 'cpp')

  if get_option('default_library')=='shared'
    # TODO: Should only be set for library builds, not executables
    add_project_arguments('-DDLL_EXPORT', language: 'cpp')
  endif
endif

if build_machine.system()=='windows' and compiler.get_id()=='gcc'
  add_project_arguments('-D_USE_MATH_DEFINES', language: 'cpp')
endif

# Check for headers
fcntlAvailable = compiler.has_header('fcntl.h')
statAvailable = compiler.has_header('sys/stat.h')

# Check for header symbols
sharedMutexAvailable = compiler.has_header_symbol('shared_mutex','shared_mutex', prefix: 'using namespace std;')

# Check for datatype sizes
sizeOfWChar = compiler.sizeof('wchar_t')

# Check for specific functions
mmapAvailable = compiler.has_function('mmap')
posixfadviceAvailable = compiler.has_function('posix_fadvise')
posixmadviceAvailable = compiler.has_function('posix_madvise')
fseeki64Available = compiler.has_function('_fseeki64')
ftelli64Available = compiler.has_function('_ftelli64')
fseekoAvailable = compiler.has_function('fseeko')

# Base
mathDep = compiler.find_library('m', required : false)
threadDep = dependency('threads')
if compiler.get_id()=='clang' or compiler.get_id()=='msvc'
  openmpDep = dependency('', required: false)
else
  openmpDep = dependency('openmp', required: false)
endif

# C++20 Execution support

tbbDep = dependency('', required: false)

stdExecutionAvailable = compiler.has_header('execution')
if stdExecutionAvailable
 tbbDep = compiler.find_library('tbb', required: false)

 stdExecutionAvailable = tbbDep.found()
endif

# Testing
catch2Dep = dependency('catch2', version: '>=3.0.0', required: false, fallback: ['catch2','catch2_dep'])
catch2MainDep = dependency('catch2-with-main', version: '>=3.0.0', required: false, fallback: ['catch2','catch2_with_main_dep'])

# Optional
marisaDep = dependency('marisa', required : false)

# Piper TTS (libpiper). Upstream ships neither a pkg-config nor a CMake config
# file, so locate the library (and the onnxruntime it depends on) and the header
# manually. Honour the PIPER_ROOT / PIPER_HOME environment variables plus a few
# common install locations (e.g. /opt/piper).
piperDep = dependency('', required: false)
if get_option('enablePiper')
  fs = import('fs')

  # Default install prefixes to probe, in addition to the user-provided piperRoot.
  # The Unix-style paths are only meaningful (and only absolute) on non-Windows
  # systems; on Windows they would be rejected as search directories.
  piperRoots = [get_option('piperRoot')]
  if host_machine.system() != 'windows'
    piperRoots += ['/opt/piper', '/usr/local']
  endif

  piperSearchDirs = []
  piperIncCandidates = []
  foreach root : piperRoots
    if root != '' and fs.is_absolute(root)
      piperSearchDirs += [root, root / 'lib', root / 'lib64']
      piperIncCandidates += [root / 'include', root]
    endif
  endforeach

  piperLib = compiler.find_library('piper', dirs: piperSearchDirs, required: false)
  # libpiper is linked against onnxruntime, which upstream ships alongside it but
  # which is usually not on the default library search path.
  onnxLib = compiler.find_library('onnxruntime', dirs: piperSearchDirs, required: false)

  piperIncArgs = []
  piperHeaderFound = compiler.has_header('piper.h', required: false)
  if not piperHeaderFound
    foreach incDir : piperIncCandidates
      if not piperHeaderFound and fs.is_file(incDir / 'piper.h')
        piperIncArgs = ['-I' + incDir]
        piperHeaderFound = true
      endif
    endforeach
  endif

  if piperLib.found() and piperHeaderFound
    piperLibs = [piperLib]
    if onnxLib.found()
      piperLibs += onnxLib
    endif
    piperDep = declare_dependency(dependencies: piperLibs,
                                  compile_args: piperIncArgs)
  endif
endif


# Import
zlibDep = dependency('zlib', required : false, fallback: ['zlib','zlib_dep'])
lzmaDep = dependency('liblzma', required : false, fallback: ['liblzma','lzma_dep'])

if get_option('enableXML')
  xml2Dep = dependency('libxml-2.0', version: '>= 2.6.0', required : false, fallback: ['libxml2','libxml-2.0_dep'])
else
  xml2Dep = dependency('', required: false)
endif

protobufDep = dependency('protobuf', required : false, fallback: ['protobuf','protobuf_dep'])
wsock32Dep=compiler.find_library('wsock32', required: false)

protocCmd = find_program('protoc', required: false)

# Check for external programs
swigExe = find_program('swig', required: false)

# Backends

# Agg
aggDep = dependency('libagg', required : false)
ftDep = dependency('freetype2', required: false)
aggftpicDep = compiler.find_library('aggfontfreetype_pic', required: false)
aggftDep = compiler.find_library('aggfontfreetype', required: false)

if ftDep.found() and aggftpicDep.found()
aggftAvailable = compiler.links('''
#include <agg2/agg_font_freetype.h>

agg::font_engine_freetype_int32 fontEngine;

int main() {
return 0;
}
''', dependencies: [aggDep, aggftpicDep, ftDep])
elif ftDep.found() and aggftDep.found()
aggftAvailable = compiler.links('''
#include <agg2/agg_font_freetype.h>

agg::font_engine_freetype_int32 fontEngine;

int main() {
return 0;
}
''', dependencies: [aggDep, aggftDep, ftDep])
else
  aggftAvailable = false
endif

# cairo
cairoDep = dependency('cairo', required : false)
pangoDep = dependency('pango', required : false)
pangocairoDep = dependency('pangocairo', required : false)
fontconfigDep = dependency('fontconfig', required : false)
pangoft2Dep = dependency('pangoft2', required : false)
pngDep = dependency('libpng', required: false, fallback: ['libpng','libpng_dep'])
gobjectDep = dependency('gobject-2.0',required: false)

# Skia
skiaDep = dependency('skia', required : false)
if not skiaDep.found()
  # Manual fallback: check for SkCanvas.h and libskia
  skiaHeader = compiler.has_header('core/SkCanvas.h')
  if skiaHeader
    skiaLib = compiler.find_library('skia', required: false)
    if skiaLib.found()
      skiaDep = declare_dependency(
        dependencies: skiaLib,
        include_directories: include_directories('/usr')
      )
    endif
  endif
endif

# Some Skia packages (e.g. MSYS2 mingw) install headers under
# <prefix>/include/skia/include/core/ (nested include/ dir).
# The pkg-config file may point to <prefix>/include/skia which
# misses the inner include/. Detect and fix.
if skiaDep.found() and not compiler.has_header('core/SkCanvas.h', dependencies: skiaDep)
  # Try to get the include dir from pkg-config and append /include
  incDir = ''
  if skiaDep.type_name() == 'pkgconfig'
    incDir = skiaDep.get_variable(pkgconfig : 'includedir', default_value : '')
  endif
  foreach candidate : [incDir + '/include', incDir]
    if candidate != '' and compiler.has_header('core/SkCanvas.h', args : '-I' + candidate)
      skiaDep = declare_dependency(
        dependencies: skiaDep,
        include_directories: include_directories(candidate)
      )
      break
    endif
  endforeach
endif

# Verify Skia actually works at runtime. Some packages are compiled with
# CPU instructions not available on every runner, which only shows up once
# real rendering code is executed.
if skiaDep.found()
  skiaRuntimeCheck = compiler.run('''
#include <core/SkBitmap.h>
#include <core/SkCanvas.h>
#include <core/SkColor.h>
#include <core/SkImageInfo.h>
#include <core/SkPaint.h>
#include <core/SkSurface.h>
int main() {
  auto info = SkImageInfo::Make(8, 8, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
  auto surface = SkSurfaces::Raster(info);
  if (!surface) { return 1; }
  SkPaint paint;
  paint.setColor(SK_ColorRED);
  surface->getCanvas()->drawPaint(paint);
  return 0;
}
''', name: 'Skia runtime check', dependencies: skiaDep)
  if not skiaRuntimeCheck.compiled() or skiaRuntimeCheck.returncode() != 0
    warning('Skia runtime check failed — disabling Skia backend')
    skiaDep = disabler()
  endif
endif

# DirectX
d2d1Dep = compiler.find_library('d2d1', required: false)
dwriteDep = compiler.find_library('dwrite', required: false)
winCodecsDep = compiler.find_library('Windowscodecs', required: false)
d2dlHeaderAvailable = compiler.has_header('d2d1.h')

# GdiPlus
gdiplusDep = compiler.find_library('gdiplus', required: false)

# Qt

qtMapDep=dependency('', required: false)
qtClientDep=dependency('', required: false)

qt5=import('qt5', required: false)
qt5MapDep=dependency('qt5', modules: [ 'Core', 'Gui', 'Widgets', 'Svg'], required: false)
haveQt5MapDep=qt5MapDep.found() and qt5MapDep.version().version_compare('>=5.6') and get_option('enableMapQt')
qt5ClientDep=dependency('qt5', modules: [ 'Core', 'Gui', 'Widgets', 'Svg', 'Qml', 'Quick', 'Network', 'Location', 'Multimedia'], required: false)
haveQt5ClientDep=haveQt5MapDep and qt5ClientDep.found() and qt5ClientDep.version().version_compare('>=5.6') and get_option('enableClientQt')

qt6 = import('qt6', required: false)
qt6MapDep = dependency('qt6', modules: [ 'Core', 'Core5Compat', 'Gui', 'Svg', 'Widgets'], required: false)
haveQt6MapDep=qt6MapDep.found() and qt6MapDep.version().version_compare('>=6.0') and get_option('enableMapQt')
qt6ClientDep = dependency('qt6', modules: [ 'Core', 'Core5Compat', 'Gui', 'Svg', 'Widgets', 'Qml', 'Quick', 'Network', 'Multimedia'], required: false)
haveQt6ClientDep=haveQt6MapDep and qt6ClientDep.found() and qt6ClientDep.version().version_compare('>=6.0') and get_option('enableClientQt')

buildMapQt=false
buildClientQt=false

if get_option('qtVersion') == 6 and haveQt6MapDep
    message('Qt6 version : @0@ (required >= 6.0)'.format(qt6MapDep.version()))
    buildMapQt=true
    qtMapDep=qt6MapDep
    qt=qt6

    if haveQt6ClientDep
      qtClientDep=qt6ClientDep
      buildClientQt=true
    endif
elif haveQt5MapDep
    message('Qt5 version : @0@ (required >= 5.6)'.format(qt5MapDep.version()))
    buildMapQt=true
    qtMapDep=qt5MapDep
    qt=qt5

    if haveQt5ClientDep
      qtClientDep=qt5ClientDep
      buildClientQt=true
    endif
endif

# OpenGL
openGLDep = dependency('gl', required: false)
glmDep = dependency('glm', required: false, fallback: ['glm', 'glm_dep'])
glewDep = dependency('glew', required: false, fallback: ['glew', 'glew_dep'])

if build_machine.system()=='darwin' or build_machine.system()=='linux'
  glfwDep=dependency('glfw3', required: false)
else
  glfwDep = compiler.find_library('glfw', required: false)
endif

# cpp-httplib
httpLibAvailable=compiler.has_header('httplib.h', required: false)

# nlohmann_json: a system installation is preferred, the copy vendored in
# dependencies/nlohmann_json is the fallback. Either way the headers are
# included as <nlohmann/json.hpp>.
jsonDep = dependency('nlohmann_json', required: false)
jsonVendored = not jsonDep.found()
if jsonVendored
  message('nlohmann_json: system installation not found, using vendored copy')
  jsonDep = declare_dependency(include_directories: include_directories('dependencies/nlohmann_json'))
  # public headers of the client library include <nlohmann/json_fwd.hpp>
  install_subdir('dependencies/nlohmann_json/nlohmann', install_dir: get_option('includedir'))
endif

# JNI support
jniDep = dependency('jni', version: '>= 17', required: false)

if openGLDep.found() and glmDep.found() and glewDep.found() and ftDep.found() and get_option('enableMapOpenGL')
  buildMapOpenGL=true
else
  buildMapOpenGL=false
endif

# Agg
if aggDep.found() and aggftAvailable and get_option('enableMapAgg')
  buildMapAgg=true
else
  buildMapAgg=false
endif

# Cairo
if cairoDep.found() and get_option('enableMapCairo')
  buildMapCairo=true
else
  buildMapCairo=false
endif

# DirectX
if d2d1Dep.found() and dwriteDep.found() and winCodecsDep.found() and d2dlHeaderAvailable and get_option('enableMapDirectX')
  buildMapDirectX=true
else
  buildMapDirectX=false
endif

# GDI
if build_machine.system()=='windows' and gdiplusDep.found()
  buildMapGDI=true
else
  buildMapGDI=false
endif

# GPX
if xml2Dep.found() and get_option('enableGpx')
    buildGpx=true
else
    buildGpx=false
endif

# import
if get_option('enableImport')
    buildImport=true
else
    buildImport=false
endif

if get_option('enableTests') and catch2Dep.found() and catch2MainDep.found()
    buildTests=true
else
    buildTests=false
endif

# iOSX
if build_machine.system()=='darwin'
  foundationDep = dependency('appleframeworks', modules : 'Foundation', required : false)
  coreGraphicsDep = dependency('appleframeworks', modules : 'CoreGraphics', required : false)
  coreTextDep = dependency('appleframeworks', modules : 'CoreText', required : false)
  cocoaDep = dependency('appleframeworks', modules : 'Cocoa', required : false)
  appKitDep = dependency('appleframeworks', modules : 'AppKit', required : false)
endif

if build_machine.system()=='darwin' and foundationDep.found() and coreGraphicsDep.found() and coreTextDep.found() and cocoaDep.found() and appKitDep.found() and get_option('enableMapIOSX')
  buildMapIOSX=true
else
  buildMapIOSX=false
endif

if get_option('enableMapSvg')
    buildMapSVG=true
else
    buildMapSVG=false
endif

# Skia
if skiaDep.found() and get_option('enableMapSkia')
  buildMapSkia=true
else
  buildMapSkia=false
endif

# Allways build the client lbrary since it does not have additional dependencies
buildClient=true

# Binding
if swigExe.found()
  buildBinding=true
else
  buildBinding=false
endif

# The Java client uses java.net.http, which is part of the JDK since version 11.
buildJava = false
if javaSupport and jniDep.found()
  javaCompiler = meson.get_compiler('java')
  if javaCompiler.version().version_compare('>=11')
    buildJava = true
    javaModule = import('java')
  else
    message('Java client library requires Java 11 or newer, found ' + javaCompiler.version())
  endif
endif

buildOSMScout2=buildGpx and buildMapQt and buildClientQt
buildStyleEditor=buildMapQt and buildClientQt

subdir('libosmscout')
subdir('libosmscout-map')

if buildGpx
    subdir('libosmscout-gpx')
endif

if buildMapAgg
  subdir('libosmscout-map-agg')
endif

if buildMapCairo
  subdir('libosmscout-map-cairo')
endif

if buildMapDirectX
  subdir('libosmscout-map-directx')
endif

if buildMapGDI
  subdir('libosmscout-map-gdi')
endif

if buildMapIOSX
  subdir('libosmscout-map-iosx')
endif

if buildMapOpenGL
  subdir('libosmscout-map-opengl')
endif

if buildMapQt
  subdir('libosmscout-map-qt')
endif

if buildMapSVG
    subdir('libosmscout-map-svg')
endif

if buildMapSkia
    subdir('libosmscout-map-skia')
endif

subdir('libosmscout-client')

if buildClientQt
  subdir('libosmscout-client-qt')
endif

if buildImport
    subdir('libosmscout-import')
    subdir('libosmscout-test')
    subdir('BasemapImport')
    subdir('Import')
endif

if get_option('buildDemos')
  subdir('Demos')
endif

subdir('DumpData')
subdir('PublicTransportMap')

if buildGpx
  subdir('WellScoutedRoute')
endif

if buildOSMScout2
  subdir('OSMScout2')
endif

if buildStyleEditor
  subdir('StyleEditor')
endif

if buildMapOpenGL and glfwDep.found() and ftDep.found()
  subdir('OSMScoutOpenGL')
endif

if buildTests
    subdir('Tests')
endif

if httpLibAvailable
  subdir('MCPServer')
endif

#if buildBinding
#  subdir('libosmscout-binding')
#endif

if buildJava
  subdir('libosmscout-client-java')
  # JavaScout now uses Maven — see JavaScout/pom.xml
  # subdir('JavaScout')
endif

run_target('cppcheck', command : ['scripts/cppcheck.sh',
  meson.current_build_dir(),
  join_paths(meson.current_build_dir(),'compile_commands.json')])

summary({
  'Build OS': build_machine.system(),
  'Build CPU': build_machine.cpu(),
  'Host OS': host_machine.system(),
  'Host CPU': build_machine.cpu(),
  'Target OS': target_machine.system(),
  'Target CPU': build_machine.cpu(),
  'Java support': javaSupport,
  }, section: 'OS')

summary({
  'Compiler id': compiler.get_id(),
  'Compiler arg. syntax': compiler.get_argument_syntax(),
  'OpenMP support': openmpDep.found(),
  'C++17 execution support': stdExecutionAvailable,
  }, section: 'C++ Compiler')

summary({
  'Piper TTS (libpiper)': piperDep.found(),
  }, section: 'Optional dependencies')


summary({
  'Meson backend': meson.backend(),
  'Is unity': meson.is_unity(),
  }, section: 'Build')

summary({
  'Meson version': meson.version(),
  'Project version': meson.project_version(),
  'Library version': libraryVersion,
  'Project license': meson.project_license(),
  }, section: 'Project')

summary({
    'Catch2 dependency': catch2Dep.version(),
    'Catch2 with main dependency': catch2MainDep.version(),
  }, section: 'Test dependencies')

summary({
  'Qt map dependency': qtMapDep.version(),
  'Qt client dependency': qtClientDep.version(),
  }, section: 'Qt dependencies')

if buildJava
  summary({
            'Compiler id': javaCompiler.get_id(),
            'Compiler version': javaCompiler.version(),
            'JNI dependency': jniDep,
          }, section: 'Java')
endif

summary({
  'libosmscout': true,
  'libosmscout-test': buildImport,
  'libosmscout-import': buildImport,
  'libosmscout-map': true,
  'libosmscout-map-agg': buildMapAgg,
  'libosmscout-map-cairo': buildMapCairo,
  'libosmscout-map-directx': buildMapDirectX,
  'libosmscout-map-gdi': buildMapGDI,
  'libosmscout-map-iosx': buildMapIOSX,
  'libosmscout-map-opengl': buildMapOpenGL,
  'libosmscout-map-qt': buildMapQt,
  'libosmscout-map-svg': buildMapSVG,
  'libosmscout-map-skia': buildMapSkia,
  'libosmscout-gpx': buildGpx,
  'libosmscout-client': buildClient,
  'libosmscout-client-qt': buildClientQt,
  'libosmscout-client-java': buildJava,
  'libosmscout-binding': buildBinding
}, section: 'Libraries')

summary({
  'BasemapImport': buildImport,
  'Import': buildImport,
  'Demos': get_option('buildDemos'),
  'DumpData': true,
  'OSMScout2': buildOSMScout2,
  'StyleEditor': buildStyleEditor,
  'Tests': buildTests
}, section: 'Apps')

