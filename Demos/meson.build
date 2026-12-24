subdir('src')
demoIncDir = include_directories('include')

demoInstallDir = 'share/osmscout/demos'

Coverage = executable('Coverage',
                      'src/Coverage.cpp',
                      include_directories: [osmscoutIncDir],
                      dependencies: [mathDep, openmpDep],
                      link_with: [osmscout],
                      install: true,
                      install_dir: demoInstallDir)

DumpOSS = executable('DumpOSS',
                      'src/DumpOSS.cpp',
                      include_directories: [osmscoutIncDir, osmscoutmapIncDir],
                      dependencies: [mathDep, openmpDep],
                      link_with: [osmscout, osmscoutmap],
                      install: true,
                      install_dir: demoInstallDir)

if marisaDep.found()
  LookupText = executable('LookupText',
                          'src/LookupText.cpp',
                          include_directories: [osmscoutIncDir, osmscoutmapIncDir],
                          dependencies: [mathDep, openmpDep],
                          link_with: [osmscout, osmscoutmap],
                          install: true,
                          install_dir: demoInstallDir)
endif

LocationLookupDeps = [mathDep, openmpDep]
if marisaDep.found()
  LocationLookupDeps += marisaDep
endif

LocationLookup = executable('LocationLookup',
                            'src/LocationLookup.cpp',
                            include_directories: [osmscoutIncDir],
                            dependencies: LocationLookupDeps,
                            link_with: [osmscout],
                            install: true,
                            install_dir: demoInstallDir)

LocationLookupForm = executable('LocationLookupForm',
                            'src/LocationLookupForm.cpp',
                            include_directories: [osmscoutIncDir],
                            dependencies: [mathDep, openmpDep],
                            link_with: [osmscout],
                            install: true,
                            install_dir: demoInstallDir)

Navigation = executable('Navigation',
                        'src/Navigation.cpp',
                        include_directories: [osmscoutIncDir],
                        dependencies: [mathDep, openmpDep],
                        link_with: [osmscout],
                        install: true,
                        install_dir: demoInstallDir)

NavigationSimulator = executable('NavigationSimulator',
                        'src/NavigationSimulator.cpp',
                        include_directories: [osmscoutIncDir, osmscoutmapIncDir],
                        dependencies: [mathDep, openmpDep],
                        link_with: [osmscout, osmscoutmap],
                        install: true,
                        install_dir: demoInstallDir)

POILookupForm = executable('POILookupForm',
                            'src/POILookupForm.cpp',
                            include_directories: [osmscoutIncDir],
                            dependencies: [mathDep, openmpDep],
                            link_with: [osmscout],
                            install: true,
                            install_dir: demoInstallDir)

LocationDescription = executable('LocationDescription',
                                 'src/LocationDescription.cpp',
                                 include_directories: [osmscoutIncDir],
                                 dependencies: [mathDep, openmpDep],
                                 link_with: [osmscout],
                                 install: true,
                                 install_dir: demoInstallDir)

ReverseLocationLookup = executable('ReverseLocationLookup',
                                   'src/ReverseLocationLookup.cpp',
                                   include_directories: [osmscoutIncDir],
                                   dependencies: [mathDep, openmpDep],
                                   link_with: [osmscout],
                                   install: true,
                                   install_dir: demoInstallDir)

ResourceConsumption = executable('ResourceConsumption',
                                 'src/ResourceConsumption.cpp',
                                 include_directories: [osmscoutmapIncDir, osmscoutIncDir],
                                 dependencies: [mathDep, openmpDep],
                                 link_with: [osmscout, osmscoutmap],
                                 install: true,
                                 install_dir: demoInstallDir)

if buildMapQt
    ResourceConsumptionQt = executable('ResourceConsumptionQt',
                                    'src/ResourceConsumptionQt.cpp',
                                     cpp_args: ['-fPIC'],
                                     include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir],
                                     dependencies: [mathDep, openmpDep, qtMapDep],
                                     link_with: [osmscout, osmscoutmap, osmscoutmapqt],
                                     install: true,
                                     install_dir: demoInstallDir)
endif

if buildMapQt
    RoutingAnimation = executable('RoutingAnimation',
                                  'src/RoutingAnimation.cpp',
                                  cpp_args: ['-fPIC'],
                                  include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir],
                                  dependencies: [mathDep, openmpDep, qtMapDep],
                                  link_with: [osmscout, osmscoutmap, osmscoutmapqt],
                                  install: true,
                                  install_dir: demoInstallDir)
endif

if buildClientQt
    demoMocs = qt.preprocess('qt-demo',
                              moc_headers : ['include/QtDemoApp.h'],
                              qresources: ['demo.qrc', '../OSMScout2/res.qrc'])

    ElevationProfileChart = executable('ElevationProfileChart',
                                  ['src/ElevationProfileChart.cpp',
                                   'src/QtDemoApp.cpp'],
                                  demoMocs,
                                  cpp_args: ['-fPIC'],
                                  include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir, demoIncDir],
                                  dependencies: [jsonDep, mathDep, openmpDep, qtClientDep],
                                  link_with: [osmscout, osmscoutmap, osmscoutmapqt, osmscoutclientqt],
                                  override_options : ['unity=off'], # generated code for qt resources use static variables with the same name
                                  install: true,
                                  install_dir: demoInstallDir)

  if buildGpx
    navDemoMocs = qt.preprocess(moc_headers : [
                                    'include/PositionSimulator.h',
                                    '../OSMScout2/src/Theme.h'
                                   ])

    NavigationSimulation = executable('NavigationSimulation',
                                ['src/NavigationSimulation.cpp',
                                 'src/QtDemoApp.cpp',
                                 'src/PositionSimulator.cpp',
                                 '../OSMScout2/src/Theme.cpp'],
                                [demoMocs, navDemoMocs],
                                cpp_args: ['-fPIC'],
                                include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir, osmscoutgpxIncDir, demoIncDir, include_directories('../OSMScout2/src')],
                                dependencies: [jsonDep, mathDep, openmpDep, qtClientDep],
                                link_with: [osmscout, osmscoutmap, osmscoutmapqt, osmscoutclientqt, osmscoutgpx],
                                override_options : ['unity=off'], # generated code for qt resources use static variables with the same name
                                install: true,
                                install_dir: demoInstallDir)
  endif


    routingParamsDemoMocs = qt.preprocess(moc_headers : [
                                  '../OSMScout2/src/Theme.h'
                                 ])

    RoutingParameters = executable('RoutingParameters',
                                  ['src/RoutingParameters.cpp',
                                   'src/QtDemoApp.cpp',
                                   '../OSMScout2/src/Theme.cpp'],
                                  [demoMocs, routingParamsDemoMocs],
                                  cpp_args: ['-fPIC'],
                                  include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir, demoIncDir, include_directories('../OSMScout2/src')],
                                  dependencies: [jsonDep, mathDep, openmpDep, qtClientDep],
                                  link_with: [osmscout, osmscoutmap, osmscoutmapqt, osmscoutclientqt],
                                  override_options : ['unity=off'], # generated code for qt resources use static variables with the same name
                                  install: true,
                                  install_dir: demoInstallDir)

    QtWidgetsDemoApp = executable('QtWidgetsDemoApp',
                                  ['src/QtWidgetsDemoApp.cpp'],
                                  cpp_args: ['-fPIC'],
                                  include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir],
                                  dependencies: [jsonDep, qtClientDep],
                                  link_with: [osmscout, osmscoutmap, osmscoutmapqt, osmscoutclientqt],
                                  install: true,
                                  install_dir: demoInstallDir)

    if piperDep.found()
      Piper = executable('Piper',
                         ['src/Piper.cpp'],
                         cpp_args: ['-fPIC'],
                         include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir],
                         dependencies: [jsonDep, mathDep, qtClientDep, piperDep],
                         link_with: [osmscout, osmscoutmap, osmscoutmapqt, osmscoutclientqt],
                         install: true,
                         install_dir: demoInstallDir)
    endif
endif

Routing = executable('Routing',
                     'src/Routing.cpp',
                     include_directories: [osmscoutIncDir],
                     dependencies: [mathDep, openmpDep],
                     link_with: [osmscout],
                     install: true,
                     install_dir: demoInstallDir)

# The diagnostic that prints a route's description nodes beside the published step model, so a
# manoeuvre that words no signposted destination can be told from a record that sits on another
# node. It links the client library for the step collector the app itself reads.
if buildClient
  RouteSteps = executable('RouteSteps',
                          'src/RouteSteps.cpp',
                          include_directories: [osmscoutIncDir, osmscoutclientIncDir],
                          dependencies: [mathDep, openmpDep],
                          link_with: [osmscout, osmscoutclient],
                          install: true,
                          install_dir: demoInstallDir)
endif

LookupPOI = executable('LookupPOI',
                       'src/LookupPOI.cpp',
                       include_directories: [osmscoutIncDir],
                       dependencies: [mathDep, openmpDep],
                       link_with: [osmscout],
                       install: true,
                       install_dir: demoInstallDir)

# ---- DrawMapAll
if buildMapAgg or buildMapCairo or buildMapQt or buildMapSVG or buildMapOpenGL or buildMapDirectX or buildMapGDI or buildMapIOSX or buildMapSkia

  drawMapAllSrc = ['src/DrawMapAll.cpp']
  drawMapAllDep = [mathDep, openmpDep]
  drawMapAllLink = [osmscout, osmscoutmap]
  drawMapAllIncDirs = []
  drawMapAllDef = []
  drawMapAllNeedPng = false

  if buildMapAgg
    drawMapAllLink += osmscoutmapagg
    drawMapAllIncDirs += [osmscoutmapaggIncDir]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_AGG']
    drawMapAllNeedPng = true
  endif

  if buildMapCairo
    drawMapAllLink += osmscoutmapcairo
    drawMapAllIncDirs += [osmscoutmapcairoIncDir]
    drawMapAllDep += [cairoDep, pangocairoDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_CAIRO']
  endif
  if buildMapOpenGL and glfwDep.found() and ftDep.found() and glewDep.found()
    drawMapAllLink += osmscoutmapopengl
    drawMapAllIncDirs += [osmscoutmapopenglIncDir]
    drawMapAllDep += [openGLDep, ftDep, glfwDep, threadDep, glmDep, glewDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_OPENGL']
    drawMapAllNeedPng = true
  endif

  if buildMapQt
    drawMapAllLink += osmscoutmapqt
    drawMapAllIncDirs += [osmscoutmapqtIncDir]
    drawMapAllDep += qtMapDep
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_QT']
  endif

  if buildMapSVG
    drawMapAllLink += osmscoutmapsvg
    drawMapAllIncDirs += [osmscoutmapsvgIncDir]
    drawMapAllDep += pangoDep
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_SVG']
  endif

  if buildMapSkia
    drawMapAllLink += osmscoutmapskia
    drawMapAllIncDirs += [osmscoutmapskiaIncDir]
    drawMapAllDep += [skiaDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_SKIA']
  endif

  if buildMapIOSX
    drawMapAllSrc += 'src/DrawMapAllOSX.mm'
    drawMapAllLink += osmscoutmapiosx
    drawMapAllIncDirs += [osmscoutmapiosxIncDir]
    drawMapAllDep += [foundationDep, coreGraphicsDep, cocoaDep, appKitDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_IOSX']
  endif

  if buildMapDirectX
    drawMapAllLink += osmscoutmapdirectx
    drawMapAllIncDirs += [osmscoutmapdirectxIncDir]
    drawMapAllDep += [d2d1Dep, dwriteDep, winCodecsDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_DIRECTX']
  endif

  if buildMapGDI
    drawMapAllLink += osmscoutmapgdi
    drawMapAllIncDirs += [osmscoutmapgdiIncDir]
    drawMapAllDep += [gdiplusDep]
    drawMapAllDef += ['-DHAVE_OSMSCOUT_MAP_GDI']
  endif

  if drawMapAllNeedPng
    drawMapAllDep += pngDep
  endif

  DrawMapAll = executable('DrawMapAll',
    drawMapAllSrc,
    cpp_args: drawMapAllDef + ['-fPIC'],
    include_directories: [osmscoutIncDir, demoIncDir, osmscoutmapIncDir] + drawMapAllIncDirs,
    dependencies: drawMapAllDep,
    link_with: drawMapAllLink,
    install: true,
    install_dir: demoInstallDir)
endif

# ---- TextMetricsAll
if buildMapAgg or buildMapCairo or buildMapQt or buildMapSVG or buildMapSkia

  textMetricsAllSrc = ['src/TextMetricsAll.cpp']
  textMetricsAllDep = [mathDep, openmpDep]
  textMetricsAllLink = [osmscout, osmscoutmap]
  textMetricsAllIncDirs = []
  textMetricsAllDef = []
  textMetricsAllNeedPng = false

  if ftDep.found()
    textMetricsAllDep += ftDep
    textMetricsAllDef += ['-DHAVE_LIB_FREETYPE']
  endif

  if buildMapAgg
    textMetricsAllLink += osmscoutmapagg
    textMetricsAllIncDirs += [osmscoutmapaggIncDir]
    textMetricsAllDef += ['-DHAVE_OSMSCOUT_MAP_AGG']
    textMetricsAllNeedPng = true
  endif

  if buildMapCairo
    textMetricsAllLink += osmscoutmapcairo
    textMetricsAllIncDirs += [osmscoutmapcairoIncDir]
    textMetricsAllDep += [cairoDep, pangocairoDep]
    textMetricsAllDef += ['-DHAVE_OSMSCOUT_MAP_CAIRO']
  endif

  if buildMapQt
    textMetricsAllLink += osmscoutmapqt
    textMetricsAllIncDirs += [osmscoutmapqtIncDir]
    textMetricsAllDep += qtMapDep
    textMetricsAllDef += ['-DHAVE_OSMSCOUT_MAP_QT']
  endif

  if buildMapSVG
    textMetricsAllLink += osmscoutmapsvg
    textMetricsAllIncDirs += [osmscoutmapsvgIncDir]
    textMetricsAllDep += pangoDep
    textMetricsAllDef += ['-DHAVE_OSMSCOUT_MAP_SVG']
  endif

  if buildMapSkia
    textMetricsAllLink += osmscoutmapskia
    textMetricsAllIncDirs += [osmscoutmapskiaIncDir]
    textMetricsAllDep += [skiaDep]
    textMetricsAllDef += ['-DHAVE_OSMSCOUT_MAP_SKIA']
  endif

  if textMetricsAllNeedPng
    textMetricsAllDep += pngDep
  endif

  TextMetricsAll = executable('TextMetricsAll',
    textMetricsAllSrc,
    cpp_args: textMetricsAllDef + ['-fPIC'],
    include_directories: [osmscoutIncDir, demoIncDir, osmscoutmapIncDir] + textMetricsAllIncDirs,
    dependencies: textMetricsAllDep,
    link_with: textMetricsAllLink,
    install: true,
    install_dir: demoInstallDir)
endif

# ---- SymbolsAll
if buildMapCairo or buildMapSVG

  symbolsAllSrc = ['src/SymbolsAll.cpp']
  symbolsAllDep = [mathDep, openmpDep]
  symbolsAllLink = [osmscout, osmscoutmap]
  symbolsAllIncDirs = []
  symbolsAllDef = []

  if buildMapCairo
    symbolsAllLink += osmscoutmapcairo
    symbolsAllIncDirs += [osmscoutmapcairoIncDir]
    symbolsAllDep += [cairoDep, pangocairoDep]
    symbolsAllDef += ['-DHAVE_OSMSCOUT_MAP_CAIRO']
  endif

  if buildMapSVG
    symbolsAllLink += osmscoutmapsvg
    symbolsAllIncDirs += [osmscoutmapsvgIncDir]
    symbolsAllDep += pangoDep
    symbolsAllDef += ['-DHAVE_OSMSCOUT_MAP_SVG']
  endif

  SymbolsAll = executable('SymbolsAll',
    symbolsAllSrc,
    cpp_args: symbolsAllDef + ['-fPIC'],
    include_directories: [osmscoutIncDir, demoIncDir, osmscoutmapIncDir] + symbolsAllIncDirs,
    dependencies: symbolsAllDep,
    link_with: symbolsAllLink,
    install: true,
    install_dir: demoInstallDir)
endif

Srtm = executable('Srtm',
                  'src/Srtm.cpp',
                  include_directories: [osmscoutIncDir],
                  dependencies: [mathDep, openmpDep],
                  link_with: [osmscout],
                  install: true,
                  install_dir: demoInstallDir)

if buildMapSVG
    DrawMapSVG = executable('DrawMapSVG',
                            'src/DrawMapSVG.cpp',
                            include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapsvgIncDir, demoIncDir],
                            dependencies: [mathDep, openmpDep, pangoDep],
                            link_with: [osmscout, osmscoutmap, osmscoutmapsvg],
                            install: true,
                            install_dir: demoInstallDir)
endif

if buildMapAgg
  DrawMapAgg = executable('DrawMapAgg',
                          'src/DrawMapAgg.cpp',
                          include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapaggIncDir, demoIncDir],
                          dependencies: [mathDep, openmpDep, aggDep, ftDep],
                          link_with: [osmscout, osmscoutmap, osmscoutmapagg],
                          install: true,
                          install_dir: demoInstallDir)

  Tiler = executable('Tiler',
                     'src/Tiler.cpp',
                     include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapaggIncDir],
                     dependencies: [mathDep, openmpDep, aggDep, ftDep],
                     link_with: [osmscout, osmscoutmap, osmscoutmapagg],
                     install: true,
                     install_dir: demoInstallDir)
endif

if buildMapCairo
  DrawMapCairo = executable('DrawMapCairo',
                            'src/DrawMapCairo.cpp',
                            include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapcairoIncDir, demoIncDir],
                            dependencies: [mathDep, openmpDep, cairoDep, pangoDep, pangocairoDep],
                            link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
                            install: true,
                            install_dir: demoInstallDir)
endif

if buildMapSkia
  DrawMapSkia = executable('DrawMapSkia',
                          'src/DrawMapSkia.cpp',
                          include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapskiaIncDir, demoIncDir],
                          dependencies: [mathDep, openmpDep, skiaDep],
                          link_with: [osmscout, osmscoutmap, osmscoutmapskia],
                          install: true,
                          install_dir: demoInstallDir)
endif

if buildMapQt
    DrawMapQt = executable('DrawMapQt',
                           'src/DrawMapQt.cpp',
                           cpp_args: ['-fPIC'],
                           include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapqtIncDir, demoIncDir],
                           dependencies: [mathDep, openmpDep, qtMapDep],
                           link_with: [osmscout, osmscoutmap, osmscoutmapqt],
                           install: true,
                           install_dir: demoInstallDir)
endif

if buildMapOpenGL and glfwDep.found() and ftDep.found() and glewDep.found()
  DrawMapOpenGL = executable('DrawMapOpenGL',
                         'src/DrawMapOpenGL.cpp',
                         cpp_args: ['-fPIC'],
                         include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapopenglIncDir, demoIncDir],
                         dependencies: [mathDep, openmpDep, openGLDep, ftDep, glfwDep, threadDep, glmDep, glewDep],
                         link_with: [osmscout, osmscoutmap, osmscoutmapopengl],
                         install: true,
                         install_dir: demoInstallDir)
endif

if buildMapDirectX
  DrawMapDirectX = executable('DrawMapDirectX',
                              'src/DrawMapDirectX.cpp',
                              include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapdirectxIncDir, demoIncDir],
                              dependencies: [mathDep, openmpDep, d2d1Dep, dwriteDep, winCodecsDep],
                              link_with: [osmscout, osmscoutmap, osmscoutmapdirectx],
                              win_subsystem: 'windows',
                              install: true,
                              install_dir: demoInstallDir)
endif

if buildMapGDI
    DrawMapGDI = executable('DrawMapGDI',
                            'src/DrawMapGDI.cpp',
                            include_directories: [osmscoutIncDir, osmscoutmapIncDir, osmscoutmapgdiIncDir, demoIncDir],
                            dependencies: [mathDep, openmpDep, gdiplusDep],
                            link_with: [osmscout, osmscoutmap, osmscoutmapgdi],
                            win_subsystem: 'windows',
                            install: true,
                            install_dir: demoInstallDir)
endif

if buildGpx
  GpxPipe = executable('GpxPipe',
                       'src/GpxPipe.cpp',
                       include_directories: [osmscoutIncDir, osmscoutgpxIncDir],
                       dependencies: [mathDep, openmpDep],
                       link_with: [osmscout, osmscoutgpx],
                       install: true,
                       install_dir: demoInstallDir)
endif

if buildGpx
  ElevationProfile = executable('ElevationProfile',
                                'src/ElevationProfile.cpp',
                                include_directories: [osmscoutIncDir, osmscoutgpxIncDir],
                                dependencies: [mathDep, openmpDep],
                                link_with: [osmscout, osmscoutgpx],
                                install: true,
                                install_dir: demoInstallDir)
endif
