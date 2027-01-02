testIncDir = include_directories('include')

testInstallDir = 'share/osmscout/tests'

# Host-side comparison of the Java native declarations of the client with the JNI functions that
# implement them: a parameter read with the wrong type yields garbage instead of an error (see the
# magnification incident). Registered for both build systems, see Tests/CMakeLists.txt.
#
# The script is executed through the interpreter in its shebang, and a Windows runner resolves the
# name `bash` to C:\Windows\System32\bash.exe, the WSL launcher, instead of the MSYS one, so the
# check never runs there (the MSYS/meson job failed on exactly that, see the guard in
# Tests/CMakeLists.txt for the same reason).
if host_machine.system() != 'windows'
  test('Check JNI signature parity', files('../scripts/check-jni-signatures.sh'))

  # Host-side check that no append reads the element it stores out of the sequence it appends to:
  # the sequence may move its storage while it grows, and a geometry then loses or gains a point
  # (GCC reported the shape once, see the script). Registered for both build systems, see
  # Tests/CMakeLists.txt.
  test('Check vector self append', files('../scripts/check-vector-self-append.sh'))
endif

FavoriteLocationServiceTest = executable('FavoriteLocationServiceTest',
             'src/FavoriteLocationServiceTest.cpp',
             include_directories: [testIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient],
             install: true,
             install_dir: testInstallDir)

test('Check FavoriteLocationService', FavoriteLocationServiceTest)

FavoriteStoreTest = executable('FavoriteStoreTest',
             'src/FavoriteStoreTest.cpp',
             include_directories: [testIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient],
             install: true,
             install_dir: testInstallDir)

test('Check FavoriteStore', FavoriteStoreTest)

DatabaseOpenTest = executable('DatabaseOpenTest',
             'src/DatabaseOpenTest.cpp',
             include_directories: [testIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient],
             install: true,
             install_dir: testInstallDir)

test('Check database path registration', DatabaseOpenTest)

StyleLoadResilienceTest = executable('StyleLoadResilienceTest',
             'src/StyleLoadResilienceTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient, osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check style load resilience', StyleLoadResilienceTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

StyleReportCondensationTest = executable('StyleReportCondensationTest',
             'src/StyleReportCondensationTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient, osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check style report condensation', StyleReportCondensationTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

AccessParseTest =  executable('AccessParseTest',
             'src/AccessParseTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of access rights', AccessParseTest)

AreaIndexLookupTest = executable('AreaIndexLookupTest',
             'src/AreaIndexLookupTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check area index lookup', AreaIndexLookupTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

TypeResolutionTest =  executable('TypeResolutionTest',
             'src/TypeResolutionTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check type resolution', TypeResolutionTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

TypeInfoSetStorageTest =  executable('TypeInfoSetStorageTest',
             'src/TypeInfoSetStorageTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check type set storage', TypeInfoSetStorageTest)

TypeDescriptionCoverageTest =  executable('TypeDescriptionCoverageTest',
             'src/TypeDescriptionCoverageTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check type description coverage', TypeDescriptionCoverageTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

TypeConfigDescriptionTest =  executable('TypeConfigDescriptionTest',
             'src/TypeConfigDescriptionTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

typeConfigDescriptionEnv = environment()
typeConfigDescriptionEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
typeConfigDescriptionEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check type config descriptions', TypeConfigDescriptionTest, env: typeConfigDescriptionEnv)

TypeResolutionPerformanceTest =  executable('TypeResolutionPerformanceTest',
             'src/TypeResolutionPerformanceTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

# A performance test that runs on a loaded machine: on the coverage build of a slow CI runner the
# default timeout of 30 seconds is not enough (measured: 7 s on an idle runner, more than 30 s on a
# loaded one).
test('Check type resolution performance', TypeResolutionPerformanceTest,
     args: [meson.current_source_dir() + '/../stylesheets/map.ost'],
     timeout: 120)

AsyncProcessingTest =  executable('AsyncProcessingTest',
             'src/AsyncProcessingTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check asynchronous processing', AsyncProcessingTest, timeout: 180)

AsyncWorkerTest =  executable('AsyncWorkerTest',
             'src/AsyncWorkerTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check asynchronous worker', AsyncWorkerTest)

Base64Test = executable('Base64Test',
                        'src/Base64Test.cpp',
                        include_directories: [testIncDir, osmscoutIncDir],
                        dependencies: [mathDep, catch2MainDep],
                        link_with: [osmscout],
                        install: true,
                        install_dir: testInstallDir)

test('Check Base64 code', Base64Test)

BearingTest = executable('BearingTest',
             'src/BearingTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check calculation of bearing', BearingTest)

BitsAndBytesNeededTest = executable('BitsAndBytesNeededTest',
             'src/BitsAndBytesNeededTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check encoding of numbers', BitsAndBytesNeededTest)

ByteTest = executable('ByteTest',
             'src/ByteTest.cpp',
             include_directories: [testIncDir],
             dependencies: [mathDep, catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check std_byte behaviour', ByteTest)

CachePerformanceTest = executable('CachePerformanceTest',
             'src/CachePerformanceTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check cache functionality with CachePerformance', CachePerformanceTest, args : ['--size', '1000'])

CalculateResolutionTest = executable('CalculateResolutionTest',
             'src/CalculateResolutionTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check position accuracy with coordinate bits', CalculateResolutionTest)

CancelableFutureTest = executable('CancelableFutureTest',
             'src/CancelableFutureTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check cancelable future', CancelableFutureTest)

if buildClientQt
  threadingMocs = qt.preprocess(moc_headers : ['include/ClientQtThreading.h'])

  ClientQtThreading = executable('ClientQtThreading',
                                 'src/ClientQtThreading.cpp',
                                 threadingMocs,
                                 include_directories: [testIncDir, osmscoutmapqtIncDir, osmscoutclientIncDir, osmscoutmapIncDir, osmscoutIncDir, osmscoutclientqtIncDir],
                                 dependencies: [jsonDep, mathDep, threadDep, openmpDep, qtClientDep],
                                 link_with: [osmscoutmapqt, osmscoutmap, osmscout, osmscoutclient, osmscoutclientqt],
                                 install: true,
                                 install_dir: testInstallDir)
endif

CmdLineParsingTest = executable('CmdLineParsingTest',
             'src/CmdLineParsingTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of command line args', CmdLineParsingTest)

ColorParseTest = executable('ColorParseTest',
             'src/ColorParseTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of colors', ColorParseTest)

CoordBufferTest = executable('CoordBufferTest',
                             'src/CoordBufferTest.cpp',
                             include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
                             dependencies: [mathDep, catch2MainDep],
                             link_with: [osmscoutmap, osmscout],
                             install: true,
                             install_dir: testInstallDir)

test('Check coordinate buffer conversions', CoordBufferTest)

CoordinateEncodingTest = executable('CoordinateEncodingTest',
             'src/CoordinateEncodingTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of ways.dat', CoordinateEncodingTest, args : [meson.current_source_dir() + '/data/testregion'])

if buildMapQt
    drawtextMocs = qt.preprocess(moc_headers : ['include/DrawWindow.h'])

    DrawTextQt = executable('DrawTextQt',
                 'src/DrawTextQt.cpp',
                 drawtextMocs,
                 include_directories: [testIncDir, osmscoutmapqtIncDir, osmscoutmapIncDir, osmscoutIncDir],
                 dependencies: [mathDep, openmpDep, qtMapDep],
                 link_with: [osmscoutmapqt, osmscoutmap, osmscout],
                 install: true,
                 install_dir: testInstallDir)
endif

EncodeNumberTest = executable('EncodeNumberTest',
             'src/EncodeNumberTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check encoding of numbers', EncodeNumberTest)

FeatureLabelTest = executable('FeatureLabelTest',
             'src/FeatureLabelTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check label formatting', FeatureLabelTest)

FileFormatVersionTest = executable('FileFormatVersionTest',
                               'src/FileFormatVersionTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutclientIncDir],
                               dependencies: [jsonDep, mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutclient],
                               install: true,
                               install_dir: testInstallDir)

test('Check FileFormatVersion APIs',
     FileFormatVersionTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

MapDownloadServiceTest = executable('MapDownloadServiceTest',
                               'src/MapDownloadServiceTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutclientIncDir],
                               dependencies: [jsonDep, mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutclient],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapDownloadService APIs',
     MapDownloadServiceTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

MapManagerTest = executable('MapManagerTest',
                               'src/MapManagerTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutclientIncDir],
                               dependencies: [jsonDep, mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutclient],
                               install: true,
                               install_dir: testInstallDir)

test('Check map manager', MapManagerTest)

FileScannerWriterTest = executable('FileScannerWriterTest',
                               'src/FileScannerWriterTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout],
                               install: true,
                               install_dir: testInstallDir)

test('Check File access implementation', FileScannerWriterTest)

ObjectVariantDataTest = executable('ObjectVariantDataTest',
                               'src/ObjectVariantDataTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout],
                               install: true,
                               install_dir: testInstallDir)

test('Check object variant data packing', ObjectVariantDataTest)

FileTest = executable('FileTest',
             'src/FileTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check File utilities', FileTest)

GeoBoxTest = executable('GeoBoxTest',
             'src/GeoBoxTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check handling of geo box intersection', GeoBoxTest)

GeoCoordParseTest = executable('GeoCoordParseTest',
             'src/GeoCoordParseTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of geo coordinates', GeoCoordParseTest)

GeometryTest = executable('GeometryTest',
             'src/GeometryTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check impl. of geometric functions', GeometryTest)

headerCheckEnv = environment()
headerCheckEnv.set('SOURCE_ROOT', meson.project_source_root())

HeaderCheckTest = executable('HeaderCheckTest',
             'src/HeaderCheckTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check use of \'<\'...\'>\' for includes', HeaderCheckTest, env: headerCheckEnv)

HighwayMilestoneFeatureTest = executable('HighwayMilestoneFeatureTest',
             'src/HighwayMilestoneFeatureTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check HighwayMilestone feature parsing and labeling', HighwayMilestoneFeatureTest)

ChargingStationFeatureTest = executable('ChargingStationFeatureTest',
             'src/ChargingStationFeatureTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check ChargingStation socket parsing', ChargingStationFeatureTest)

LabelLayouterTest = executable('LabelLayouterTest',
                               'src/LabelLayouterTest.cpp',
                               include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
                               dependencies: [mathDep, catch2MainDep],
                               link_with: [osmscoutmap, osmscout],
                               install: true,
                               install_dir: testInstallDir)

test('Check LabelLayouter code', LabelLayouterTest)

LabelPathTest = executable('LabelPathTest',
                           'src/LabelPathTest.cpp',
                           include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
                           dependencies: [mathDep, catch2MainDep],
                           link_with: [osmscoutmap, osmscout],
                           install: true,
                           install_dir: testInstallDir)

test('Check LabelPath code', LabelPathTest)

LatchTest = executable('LatchTest',
             'src/LatchTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check latch consistency', LatchTest)

if buildImport
    LocationServiceTest = executable('LocationServiceTest',
                 [
                   'src/LocationServiceTest.cpp',
                   'src/SearchForLocationByStringTest.cpp',
                   'src/SearchForLocationByFormTest.cpp',
                   'src/SearchForPOIByFormTest.cpp',
                   'src/LocationIndexRegionCacheTest.cpp',
                   'src/LocationBoundaryRegionTest.cpp'
                 ],
                 include_directories: [testIncDir, osmscouttestIncDir, osmscoutimportIncDir, osmscoutIncDir],
                 dependencies: [mathDep, openmpDep, catch2Dep],
                 link_with: [osmscouttest, osmscoutimport, osmscout],
                 install: true,
                 install_dir: testInstallDir)

    ostandossEnv = environment()
    ostandossEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
    test('Check LocationService', LocationServiceTest, env: ostandossEnv)

    # The derivation behind the scope filter (issue #20): it loads the scope
    # region's object, so it imports its own fixture at start-up and is compiled
    # from the client-java source beside its case, against the client library that
    # owns DBInstance.
    SearchScopeExtentTest = executable('SearchScopeExtentTest',
                 [
                   'src/SearchScopeExtentTest.cpp',
                   '../libosmscout-client-java/src/search_scope_extent.cpp'
                 ],
                 include_directories: [testIncDir, osmscouttestIncDir, osmscoutimportIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutclientIncDir, include_directories('../libosmscout-client-java/src')],
                 dependencies: [jsonDep, mathDep, openmpDep, catch2Dep],
                 link_with: [osmscoutclient, osmscoutmap, osmscouttest, osmscoutimport, osmscout],
                 install: true,
                 install_dir: testInstallDir)

    test('Check search scope extent', SearchScopeExtentTest, env: ostandossEnv)

LocationDescriptionServiceTest = executable('LocationDescriptionServiceTest',
                                           'src/LocationDescriptionServiceTest.cpp',
                                           include_directories: [osmscoutIncDir],
                                           dependencies: [mathDep, openmpDep, catch2MainDep],
                                           link_with: [osmscout],
                                           install: true,
                                           install_dir: testInstallDir)

test('Check HighwayMilestone location description', LocationDescriptionServiceTest)

DescriptionServiceTest = executable('DescriptionServiceTest',
                                    'src/DescriptionServiceTest.cpp',
                                    include_directories: [osmscoutIncDir],
                                    dependencies: [mathDep, openmpDep, catch2MainDep],
                                    link_with: [osmscout],
                                    install: true,
                                    install_dir: testInstallDir)

test('Check object description service', DescriptionServiceTest)
endif

MapRotateTest = executable('MapRotateTest',
             'src/MapRotateTest.cpp',
             include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

if (compiler.get_id()=='gcc' and target_machine.system()=='windows')
  warning('Test "Check rotation of maps" does not run under MSYS because of missing locale support')
else
  test('Check rotation of maps', MapRotateTest)
endif

MercatorProjectionTest = executable('MercatorProjectionTest',
             'src/MercatorProjectionTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check MercatorProjection', MercatorProjectionTest)

MultiDBRoutingTest = executable('MultiDBRoutingTest',
             'src/MultiDBRoutingTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check routing', MultiDBRoutingTest, args : ['50.412', '14.534', '50.424', '14.6013', meson.current_source_dir() + '/data/testregion'])

NavigationAgentTest = executable('NavigationAgentTest',
             'src/NavigationAgentTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check navigation agents', NavigationAgentTest)

NumberSetPerformanceTest = executable('NumberSetPerformanceTest',
                                  'src/NumberSetPerformanceTest.cpp',
                                  include_directories: [osmscoutIncDir],
                                  dependencies: [mathDep, openmpDep],
                                  link_with: [osmscout],
                                  install: true,
                                  install_dir: testInstallDir)

test('Check number set performance', NumberSetPerformanceTest, timeout: 180)

NumberSetTest = executable('NumberSetTest',
             'src/NumberSetTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check correctness of NumberSet class', NumberSetTest)

SpeedAgentTest = executable('SpeedAgentTest',
             'src/SpeedAgentTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check speed agent', SpeedAgentTest)

OpeningHoursTest = executable('OpeningHoursTest',
             'src/OpeningHoursTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check parsing of opening hours', OpeningHoursTest)

OSTAndOSSTest = executable('OSTAndOSSTest',
             'src/OSTAndOSSTest.cpp',
             include_directories: [osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

stylesheets = [
  'standard.oss',
  'winter-sports.oss',
  'boundaries.oss',
  'railways.oss',
  'motorways.oss',
  'public-transport.oss',
  'cycle.oss'
]

foreach stylesheet : stylesheets
  test('Check OSS/T file '+stylesheet,
       OSTAndOSSTest,
       args : ['--warning-as-error',
               meson.current_source_dir() + '/../stylesheets/map.ost',
               meson.current_source_dir() + '/../stylesheets/' + stylesheet])
endforeach

TileDataConversionTest = executable('TileDataConversionTest',
             ['src/TileDataConversionTest.cpp', 'src/TestAllocationCounter.cpp'],
             include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, catch2MainDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check tile data conversion', TileDataConversionTest,
     env: ['TESTS_TOP_DIR='+meson.current_source_dir()])

# Compares the conversion with the conversion it replaces, so it measures durations and is a
# performance test: the sanitizer job excludes the tests whose name contains 'PerformanceTest'.
TileDataConversionPerformanceTest = executable('TileDataConversionPerformanceTest',
             'src/TileDataConversionPerformanceTest.cpp',
             include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, catch2MainDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

# The comparison is not registered in a build instrumented for coverage. The instrumentation slows
# the conversion under test - it lives in libosmscout-map - far more than the hash map baseline it is
# compared with - that one lives in the standard library and is not instrumented - so the comparison
# reports the instrumentation instead of the conversion (measured in the coverage build of the sonar
# job: a share of 4.0 to 5.8 instead of the expected well below one).
if not get_option('b_coverage')
  test('Check tile data conversion performance', TileDataConversionPerformanceTest,
       env: ['TESTS_TOP_DIR='+meson.current_source_dir()])
endif

if buildMapCairo or buildMapQt or buildMapAgg or buildMapOpenGL
  includes = [osmscoutIncDir, osmscoutmapIncDir]
  deps = [mathDep, openmpDep]
  links = [osmscout, osmscoutmap]

  if get_option('buildDemos')
    includes += demosIncDir
  endif

  if buildMapCairo
    includes += osmscoutmapcairoIncDir
    deps += pangocairoDep
    links += osmscoutmapcairo
  endif

  if buildMapQt
    includes += osmscoutmapqtIncDir
    deps += [qtMapDep]
    links += osmscoutmapqt
  endif

  if buildMapAgg
    includes += osmscoutmapaggIncDir
    deps += [mathDep, threadDep, aggDep, ftDep]
    links += osmscoutmapagg

    if aggftpicDep.found()
      deps += aggftpicDep
    else
      deps += aggftDep
    endif
  endif

  if buildMapOpenGL
    includes += osmscoutmapopenglIncDir
    deps += openGLDep
    deps += glfwDep
    deps += glmDep
    deps += glewDep
    links += osmscoutmapopengl
  endif

  if buildMapGDI
    includes += osmscoutmapgdiIncDir
    deps += gdiplusDep
    links += osmscoutmapgdi
  endif

  if get_option('buildDemos')
    performanceTestDeps = deps
    performanceTestIncludes = includes + [testIncDir]
    performanceTestArgs = ['-fPIC']

    PerformanceTest = executable('PerformanceTest',
                                 'src/PerformanceTest.cpp',
                                 cpp_args: performanceTestArgs,
                                 include_directories: performanceTestIncludes,
                                 dependencies: performanceTestDeps,
                                 link_with: links,
                                 install: true)

    performanceTestDrivers = ['noop', 'none']

    if buildMapCairo
      performanceTestDrivers += 'cairo'
    endif

    if buildMapQt
      performanceTestDrivers += 'Qt'
    endif

    if buildMapAgg
      performanceTestDrivers += 'agg'
    endif

    if buildMapOpenGL and glfwDep.found() and ftDep.found() and host_machine.system() != 'darwin'
      # macOS CI runners cannot create an OpenGL context (NSGL); the CMake osx
      # workflow excludes these tests via ctest regex, meson has no exclude mechanism
      performanceTestDrivers += 'opengl'
    endif

    if buildMapGDI
      performanceTestDrivers += 'gdi'
    endif

    foreach driver : performanceTestDrivers
      testEnv = []
      if driver == 'Qt'
        # Qt tests need a platform plugin; offscreen works without X server (see AGENTS.md)
        testEnv += 'QT_QPA_PLATFORM=offscreen'
      endif
      foreach stylesheet : stylesheets
        test('PerformanceTest-'+driver+'-'+stylesheet,
             PerformanceTest,
             args : ['--debug',
                     '--driver', driver,
                     '--icons', meson.current_source_dir() + '/../libosmscout/data/icons/svg/standard',
                     '--font', meson.current_source_dir() + '/../libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf',
                     '--shaders', meson.current_source_dir() + '/../libosmscout-map-opengl/data/shaders',
                     meson.current_source_dir() + '/data/testregion',
                     meson.current_source_dir() + '/../stylesheets/' + stylesheet,
                     '50.3806', '14.5418', '50.3806', '14.5418'],
             env: testEnv,
             timeout: 300)
      endforeach
    endforeach
  endif
endif

PolygonCenterTest = executable('PolygonCenterTest',
                           'src/PolygonCenterTest.cpp',
                           include_directories: [testIncDir, osmscoutIncDir],
                           dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
                           link_with: [osmscout],
                           install: true,
                           install_dir: testInstallDir)

test('Check PolygonCenter utility', PolygonCenterTest)

if buildClientQt
  testMocs = qt.preprocess(moc_headers : ['include/DownloaderTest.h'])

  QtFileDownloaderTest = executable('QtFileDownloaderTest',
                                'src/QtFileDownloaderTest.cpp',
                                testMocs,
                                include_directories: [testIncDir, osmscoutmapqtIncDir, osmscoutmapIncDir, osmscoutIncDir, osmscoutclientIncDir, osmscoutclientqtIncDir],
                                dependencies: [jsonDep, mathDep, threadDep, openmpDep, qtClientDep],
                                link_with: [osmscoutmapqt, osmscoutmap, osmscout, osmscoutclient, osmscoutclientqt],
                                install: true,
                                install_dir: testInstallDir)
endif

ReaderScannerPerformanceTest = executable('ReaderScannerPerformanceTest',
             'src/ReaderScannerPerformanceTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check reader scanner performance', ReaderScannerPerformanceTest, args : [meson.current_source_dir() + '/data/testregion'])

RoutePostprocessorTest = executable('RoutePostprocessorTest',
                            'src/RoutePostprocessorTest.cpp',
                            include_directories: [testIncDir, osmscoutIncDir],
                            dependencies: [mathDep, openmpDep, catch2MainDep],
                            link_with: [osmscout],
                            install: true,
                            install_dir: testInstallDir)

test('Check route postprocessor', RoutePostprocessorTest)

ScanConversionTest = executable('ScanConversionTest',
             'src/ScanConversionTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check scan conversion code', ScanConversionTest)

ScreenBoxTest = executable('ScreenBoxTest',
             'src/ScreenBoxTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check ScreenBox functionality', ScreenBoxTest)

ScreenMaskTest = executable('ScreenMaskTest',
                       'src/ScreenMaskTest.cpp',
                       include_directories: [testIncDir, osmscoutmapIncDir, osmscoutIncDir],
                       dependencies: [mathDep, openmpDep, catch2MainDep],
                       link_with: [osmscoutmap, osmscout],
                       install: true,
                       install_dir: testInstallDir)

test('Check ScreenMask functionality', ScreenMaskTest)

SignalTest = executable('SignalTest',
                    'src/SignalTest.cpp',
                    include_directories: [testIncDir, osmscoutIncDir],
                    dependencies: [catch2MainDep],
                    link_with: [osmscout],
                    install: true,
                    install_dir: testInstallDir)

test('Check signal', SignalTest)

StdByteTest = executable('StdByteTest',
             'src/StdByteTest.cpp',
             include_directories: [testIncDir],
             dependencies: [mathDep, catch2MainDep],
             install: true,
             install_dir: testInstallDir)

StringUtilsTest = executable('StringUtilsTest',
             'src/StringUtilsTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check string utils', StringUtilsTest)

StringMatcherTest = executable('StringMatcherTest',
             'src/StringMatcherTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check string matcher', StringMatcherTest)

SearchScopeTest = executable('SearchScopeTest',
             'src/SearchScopeTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check search scope', SearchScopeTest)

SearchBreakerTest = executable('SearchBreakerTest',
             'src/SearchBreakerTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check search breaker', SearchBreakerTest)

RoutingProgressThrottleTest = executable('RoutingProgressThrottleTest',
             'src/RoutingProgressThrottleTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check routing progress throttle', RoutingProgressThrottleTest)

FramePixelLayoutTest = executable('FramePixelLayoutTest',
             'src/FramePixelLayoutTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check frame pixel layout', FramePixelLayoutTest)

RouteStepTimeTest = executable('RouteStepTimeTest',
             'src/RouteStepTimeTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check route step time', RouteStepTimeTest)

routeStepModelEnv = environment()
routeStepModelEnv.set('SOURCE_ROOT', meson.project_source_root())

RouteStepModelTest = executable('RouteStepModelTest',
             'src/RouteStepModelTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir, osmscoutclientIncDir],
             dependencies: [jsonDep, mathDep, catch2MainDep],
             link_with: [osmscoutclient, osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check route step model', RouteStepModelTest, env: routeStepModelEnv)

if buildClientQt
  RouteStepCollisionTest = executable('RouteStepCollisionTest',
               'src/RouteStepCollisionTest.cpp',
               include_directories: [testIncDir, osmscoutIncDir, osmscoutclientIncDir,
                                     osmscoutclientqtIncDir, osmscoutmapqtIncDir],
               dependencies: [jsonDep, mathDep, catch2MainDep, qtClientDep],
               link_with: [osmscoutclient, osmscout, osmscoutclientqt],
               install: true,
               install_dir: testInstallDir)

  test('Check route step model does not shadow the Qt route step', RouteStepCollisionTest)
endif

RenderLabelBoundsTest = executable('RenderLabelBoundsTest',
             'src/RenderLabelBoundsTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src'), osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check render label bounds', RenderLabelBoundsTest)

RouteFailureKindTest = executable('RouteFailureKindTest',
             'src/RouteFailureKindTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check route failure kind', RouteFailureKindTest)

RouteLengthTest = executable('RouteLengthTest',
             'src/RouteLengthTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check route length', RouteLengthTest)

RouteStartTest = executable('RouteStartTest',
             'src/RouteStartTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check route start', RouteStartTest)

RouteTargetTest = executable('RouteTargetTest',
             'src/RouteTargetTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check route target', RouteTargetTest)

RoutingProfileSpeedTest = executable('RoutingProfileSpeedTest',
             'src/RoutingProfileSpeedTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check routing profile speed', RoutingProfileSpeedTest)

TypeIconPixelsTest = executable('TypeIconPixelsTest',
             'src/TypeIconPixelsTest.cpp',
             include_directories: [testIncDir, include_directories('../libosmscout-client-java/src')],
             dependencies: [catch2MainDep],
             install: true,
             install_dir: testInstallDir)

test('Check type icon pixels', TypeIconPixelsTest)

if buildMapSVG
  SymbolRendererSVGTest = executable('SymbolRendererSVGTest',
                               'src/SymbolRendererSVGTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutmapsvgIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap, osmscoutmapsvg],
                               install: true,
                               install_dir: testInstallDir)

  test('Check SymbolRenderer SVG backend', SymbolRendererSVGTest)

  # The SVG painter's header includes the pango stack, so the test lists the dependencies the
  # library itself links (the CMake target propagates them, a meson link_with does not)
  areaBorderRenderDeps = [mathDep, openmpDep, catch2MainDep]

  if pangoft2Dep.found()
    areaBorderRenderDeps += pangoft2Dep
  endif

  if ftDep.found()
    areaBorderRenderDeps += ftDep
  endif

  if fontconfigDep.found()
    areaBorderRenderDeps += fontconfigDep
  endif

  MapPainterAreaBorderRenderTest = executable('MapPainterAreaBorderRenderTest',
                               'src/MapPainterAreaBorderRenderTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutmapsvgIncDir],
                               dependencies: areaBorderRenderDeps,
                               link_with: [osmscout, osmscoutmap, osmscoutmapsvg],
                               install: true,
                               install_dir: testInstallDir)

  test('Check MapPainterAreaBorderRender compilation', MapPainterAreaBorderRenderTest)
endif

if buildMapCairo
  SymbolRendererCairoTest = executable('SymbolRendererCairoTest',
                               'src/SymbolRendererCairoTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutmapcairoIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep, cairoDep],
                               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
                               install: true,
                               install_dir: testInstallDir)

  test('Check SymbolRenderer Cairo backend', SymbolRendererCairoTest)

  MapPainterCairoPatternTest = executable('MapPainterCairoPatternTest',
                               'src/MapPainterCairoPatternTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir, osmscoutmapcairoIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep, cairoDep, pangocairoDep],
                               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
                               install: true,
                               install_dir: testInstallDir)

  mapPainterCairoPatternEnv = environment()
  mapPainterCairoPatternEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
  mapPainterCairoPatternEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

  test('Check Cairo pattern report', MapPainterCairoPatternTest, env: mapPainterCairoPatternEnv)
endif

StyleConfigSymbolsTest = executable('StyleConfigSymbolsTest',
                               'src/StyleConfigSymbolsTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

styleConfigSymbolsEnv = environment()
styleConfigSymbolsEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
styleConfigSymbolsEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check StyleConfig symbol enumeration', StyleConfigSymbolsTest, env: styleConfigSymbolsEnv)

StyleConfigLookupCostTest = executable('StyleConfigLookupCostTest',
                               'src/StyleConfigLookupCostTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

styleConfigLookupCostEnv = environment()
styleConfigLookupCostEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
styleConfigLookupCostEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check StyleConfig lookup cost and result', StyleConfigLookupCostTest, env: styleConfigLookupCostEnv)

FontNameResolutionTest = executable('FontNameResolutionTest',
                                     'src/FontNameResolutionTest.cpp',
                                     include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                                     dependencies: [mathDep, openmpDep, catch2MainDep],
                                     link_with: [osmscout, osmscoutmap],
                                     install: true,
                                     install_dir: testInstallDir)

fontNameResolutionEnv = environment()
fontNameResolutionEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
fontNameResolutionEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check the resolution of a configured font name', FontNameResolutionTest, env: fontNameResolutionEnv)

PatternLookupTest = executable('PatternLookupTest',
                               'src/PatternLookupTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

patternLookupEnv = environment()
patternLookupEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
patternLookupEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check pattern image lookup', PatternLookupTest, env: patternLookupEnv)

RouteStyleColorsTest = executable('RouteStyleColorsTest',
                               'src/RouteStyleColorsTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

routeStyleColorsEnv = environment()
routeStyleColorsEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
routeStyleColorsEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check route style colours', RouteStyleColorsTest, env: routeStyleColorsEnv)

RoadStyleColorsTest = executable('RoadStyleColorsTest',
                               'src/RoadStyleColorsTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

roadStyleColorsEnv = environment()
roadStyleColorsEnv.set('TESTS_TOP_DIR', meson.current_source_dir())
roadStyleColorsEnv.set('TESTS_TMP_DIR', meson.current_build_dir())

test('Check road style colours', RoadStyleColorsTest, env: roadStyleColorsEnv)

MapPainterFrameBuffersTest = executable('MapPainterFrameBuffersTest',
                               'src/MapPainterFrameBuffersTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterFrameBuffers compilation', MapPainterFrameBuffersTest)

MapPainterAreaPreparationTest = executable('MapPainterAreaPreparationTest',
                               'src/MapPainterAreaPreparationTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterAreaPreparation compilation', MapPainterAreaPreparationTest)

MapPainterAreaVisibilityCullTest = executable('MapPainterAreaVisibilityCullTest',
                               'src/MapPainterAreaVisibilityCullTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterAreaVisibilityCull compilation', MapPainterAreaVisibilityCullTest)

StyleConfigVisibilityBoundsTest = executable('StyleConfigVisibilityBoundsTest',
                               'src/StyleConfigVisibilityBoundsTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check StyleConfigVisibilityBounds compilation', StyleConfigVisibilityBoundsTest)

MapPainterWayCullingTest = executable('MapPainterWayCullingTest',
                               'src/MapPainterWayCullingTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterWayCulling compilation', MapPainterWayCullingTest)

MapPainterPointObjectCullingTest = executable('MapPainterPointObjectCullingTest',
                               'src/MapPainterPointObjectCullingTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterPointObjectCulling compilation', MapPainterPointObjectCullingTest)

MapPainterLabelCullingTest = executable('MapPainterLabelCullingTest',
                               'src/MapPainterLabelCullingTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterLabelCulling compilation', MapPainterLabelCullingTest)

MapPainterIconSymbolPreferenceTest = executable('MapPainterIconSymbolPreferenceTest',
                               'src/MapPainterIconSymbolPreferenceTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterIconSymbolPreference compilation', MapPainterIconSymbolPreferenceTest)

MapPainterLabelReuseTest = executable('MapPainterLabelReuseTest',
                               'src/MapPainterLabelReuseTest.cpp',
                               include_directories: [testIncDir, osmscoutIncDir, osmscoutmapIncDir],
                               dependencies: [mathDep, openmpDep, catch2MainDep],
                               link_with: [osmscout, osmscoutmap],
                               install: true,
                               install_dir: testInstallDir)

test('Check MapPainterLabelReuse compilation', MapPainterLabelReuseTest)

SunriseSunsetTest = executable('SunriseSunsetTest',
                           'src/SunriseSunsetTest.cpp',
                           include_directories: [testIncDir, osmscoutIncDir],
                           dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
                           link_with: [osmscout],
                           install: true,
                           install_dir: testInstallDir)

test('Check SunriseSunset utility', SunriseSunsetTest)

if marisaDep.found()
  TextLookupTest = executable('TextLookupTest',
                              'src/TextLookupTest.cpp',
                              include_directories: [osmscoutIncDir],
                              dependencies: [mathDep],
                              link_with: [osmscout],
                              install: true,
                              install_dir: testInstallDir)

  test('Check text lookup - vysoka', TextLookupTest, args : [
         '--expected-results', '5',
         meson.current_source_dir() + '/data/testregion',
         'vysoka'])

  test('Check text lookup - Vysoká', TextLookupTest, args : [
         '--expected-results', '5',
         meson.current_source_dir() + '/data/testregion',
         'Vysoká'])

  test('Check text lookup - bosyne', TextLookupTest, args : [
         '--expected-results', '1',
         meson.current_source_dir() + '/data/testregion',
         'bosyne'])
endif

ThreadedDatabaseTest = executable('ThreadedDatabaseTest',
             'src/ThreadedDatabaseTest.cpp',
             include_directories: [osmscoutmapIncDir, osmscoutIncDir],
             dependencies: [mathDep, threadDep, openmpDep],
             link_with: [osmscoutmap, osmscout],
             install: true,
             install_dir: testInstallDir)

# Drives the database from 100 threads, so it is slow on a loaded machine: on the coverage build of
# a CI runner the default timeout of 30 seconds is not enough (measured: 17.5 s on an idle runner,
# more than 30 s on a loaded one).
test('Check threaded database', ThreadedDatabaseTest, args : [
        '--threads', '100',
        '--iterations', '1000',
        meson.current_source_dir() + '/data/testregion',
        meson.current_source_dir() + '/../stylesheets/standard.oss'],
        timeout: 120)

ThreadTest = executable('ThreadTest',
                    'src/ThreadTest.cpp',
                    include_directories: [testIncDir, osmscoutIncDir],
                    dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
                    link_with: [osmscout],
                    install: true,
                    install_dir: testInstallDir)

if (compiler.get_id()=='gcc' and target_machine.system()=='windows')
    warning('Test "Check Thread utilities" does not run under MSYS because of partial support for thread local')
else
    test('Check Thread utilities', ThreadTest)
endif

TilingTest = executable('TilingTest',
                        'src/TilingTest.cpp',
                        include_directories: [testIncDir, osmscoutIncDir],
                        dependencies: [mathDep, threadDep, openmpDep, catch2MainDep],
                        link_with: [osmscout],
                        install: true,
                        install_dir: testInstallDir)

test('Check tiling calculation code', TilingTest)

TimeParseTest =  executable('TimeParseTest',
                        'src/TimeParseTest.cpp',
                        include_directories: [testIncDir, osmscoutIncDir],
                        dependencies: [mathDep, openmpDep, catch2MainDep],
                        link_with: [osmscout],
                        install: true,
                        install_dir: testInstallDir)

test('Check parsing of time string', TimeParseTest)

TransPolygonTest = executable('TransPolygonTest',
             'src/TransPolygonTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check polygon transformation code', TransPolygonTest)

if buildImport
  WaterIndexTest = executable('WaterIndexTest',
               'src/WaterIndexTest.cpp',
               include_directories: [testIncDir, osmscoutIncDir, osmscoutimportIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep],
               link_with: [osmscout, osmscoutimport],
               install: true,
               install_dir: testInstallDir)

  test('Check water index import code', WaterIndexTest)

  OptimizeAreaWayIdsTest = executable('OptimizeAreaWayIdsTest',
               'src/OptimizeAreaWayIdsTest.cpp',
               include_directories: [testIncDir, osmscoutIncDir, osmscoutimportIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep],
               link_with: [osmscout, osmscoutimport],
               install: true,
               install_dir: testInstallDir)

  test('Check the area and way id optimization', OptimizeAreaWayIdsTest)

  BoundaryTypesTest = executable('BoundaryTypesTest',
               'src/BoundaryTypesTest.cpp',
               include_directories: [testIncDir, osmscoutIncDir, osmscoutimportIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep],
               link_with: [osmscout, osmscoutimport],
               install: true,
               install_dir: testInstallDir)

  boundaryTypesEnv = environment()
  boundaryTypesEnv.set('TESTS_TOP_DIR', meson.current_source_dir())

  test('Check the boundary types', BoundaryTypesTest, env: boundaryTypesEnv)

  JsonWriterTest = executable('JsonWriterTest',
               ['src/JsonWriterTest.cpp'],
               include_directories: [testIncDir, osmscoutIncDir, osmscoutimportIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep],
               link_with: [osmscout, osmscoutimport],
               install: true,
               install_dir: testInstallDir)

  test('Check JSON writer', JsonWriterTest)

  DbJsonWriterTest = executable('DbJsonWriterTest',
               ['src/DbJsonWriterTest.cpp'],
               include_directories: [testIncDir, osmscoutIncDir, osmscoutimportIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep],
               link_with: [osmscout, osmscoutimport],
               install: true,
               install_dir: testInstallDir)

  test('Check db.json writer', DbJsonWriterTest)

  if host_machine.system() != 'windows'
    # The contract scripts need a POSIX shell, python3 and cygpath support;
    # Windows (cmd/msvc) runners cannot execute them.
    test('Check client update check contract', find_program('../scripts/mapgen/client-check-test.sh'))
  endif

  if host_machine.system() == 'linux'
    # The basemap step builds a GNU userland pipeline (md5sum, GNU coreutils);
    # elsewhere the script reports itself as skipped. It runs in the image CI
    # job as well, which is the environment the pipeline actually runs in.
    test('Check basemap generation contract', find_program('../scripts/mapgen/basemap-check-test.sh'))
  endif
endif

WorkQueueTest = executable('WorkQueueTest',
             'src/WorkQueueTest.cpp',
             include_directories: [osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check implementation of work queue', WorkQueueTest, timeout: 180)

WStringStringConversionTest = executable('WStringStringConversionTest',
             'src/WStringStringConversionTest.cpp',
             include_directories: [testIncDir, osmscoutIncDir],
             dependencies: [mathDep, openmpDep, catch2MainDep],
             link_with: [osmscout],
             install: true,
             install_dir: testInstallDir)

test('Check WString<=>String conversion code', WStringStringConversionTest)

if buildMapCairo
  LaneEvaluation = executable('LaneEvaluation',
               ['src/LaneEvaluation.cpp',
                'src/LaneEvaluationCommon.cpp',
                'src/LaneEvaluationCompare.cpp'],
               include_directories: [testIncDir, osmscoutmapcairoIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, pangocairoDep, jsonDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
               cpp_args: ['-DHAVE_MAP_CAIRO=1'],
               install: true,
               install_dir: testInstallDir)
else
  LaneEvaluation = executable('LaneEvaluation',
               ['src/LaneEvaluation.cpp',
                'src/LaneEvaluationCommon.cpp',
                'src/LaneEvaluationCompare.cpp'],
               include_directories: [testIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, jsonDep],
               link_with: [osmscout],
               install: true,
               install_dir: testInstallDir)
endif

if buildMapCairo
  MapPainterRouteTest = executable('MapPainterRouteTest',
               'src/MapPainterRouteTest.cpp',
               include_directories: [testIncDir, osmscoutmapcairoIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, pangocairoDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
               install: true,
               install_dir: testInstallDir)

  test('Check MapPainterRoute compilation', MapPainterRouteTest)

  mapPainterShieldTestIncludes = [testIncDir, osmscoutmapcairoIncDir, osmscoutmapIncDir, osmscoutIncDir]
  mapPainterShieldTestDeps = [mathDep, openmpDep, catch2MainDep, pangocairoDep]
  mapPainterShieldTestArgs = []

  # The test configures the painter with the font file the repository ships and
  # prepares nothing itself: resolving that file to the face it holds is the job
  # of the backend
  mapPainterShieldTestArgs += ['-DTEXT_METRICS_FONT_PATH="' + meson.project_source_root() + '/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"']

  MapPainterShieldTest = executable('MapPainterShieldTest',
               'src/MapPainterShieldTest.cpp',
               include_directories: mapPainterShieldTestIncludes,
               dependencies: mapPainterShieldTestDeps,
               cpp_args: mapPainterShieldTestArgs,
               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
               install: true,
               install_dir: testInstallDir)

  test('Check MapPainterShield compilation', MapPainterShieldTest)
endif

if buildMapOpenGL and glfwDep.found()
  # The decision is a free function, but the test needs the GLFW link of the OpenGL backend to reach
  # it, so it is registered under the same condition as the OpenGL driver of PerformanceTest. GLFW is
  # the one dependency the OpenGL backend itself does not require, so a configuration without it must
  # skip the test instead of compiling it against a header that is only on the default include path.
  OpenGLAreaVisibilityTest = executable('OpenGLAreaVisibilityTest',
               'src/OpenGLAreaVisibilityTest.cpp',
               include_directories: [testIncDir, osmscoutmapopenglIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, openGLDep, glfwDep, glmDep, glewDep, pngDep, ftDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapopengl],
               # The one case that needs a painter takes the bundled font file and the shader
               # directory of the OpenGL backend.
               cpp_args: ['-DOPENGL_TEST_FONT_FILE="' + meson.project_source_root() + '/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"',
                          '-DOPENGL_TEST_SHADER_DIR="' + meson.project_source_root() + '/libosmscout-map-opengl/data/shaders"'],
               install: true,
               install_dir: testInstallDir)

  test('Check OpenGL area visibility', OpenGLAreaVisibilityTest)
endif

if buildMapOpenGL
  # The triangulation the OpenGL backend uses makes no GL call itself, but the test links the OpenGL
  # library to reach it. Unlike the visibility test this one needs no GLFW and no GL context.
  PolygonTriangulationTest = executable('PolygonTriangulationTest',
               'src/PolygonTriangulationTest.cpp',
               include_directories: [testIncDir, osmscoutmapopenglIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, openGLDep, glmDep, glewDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapopengl],
               install: true,
               install_dir: testInstallDir)

  test('Check polygon triangulation', PolygonTriangulationTest)
endif

if buildMapQt
  MapPainterShieldQtTest = executable('MapPainterShieldQtTest',
               'src/MapPainterShieldQtTest.cpp',
               include_directories: [testIncDir, osmscoutmapqtIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, qtMapDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapqt],
               install: true,
               install_dir: testInstallDir)

  if host_machine.system() != 'windows'
    test('Check MapPainterShieldQt compilation', MapPainterShieldQtTest)
  endif
endif

if buildMapSkia
  MapPainterSkiaTest = executable('MapPainterSkiaTest',
               'src/MapPainterSkiaTest.cpp',
               include_directories: [testIncDir, osmscoutmapskiaIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, skiaDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapskia],
               install: true,
               install_dir: testInstallDir)

  test('Check MapPainterSkia compilation', MapPainterSkiaTest)

  TextMetricsTest = executable('TextMetricsTest',
               'src/TextMetricsTest.cpp',
               include_directories: [testIncDir, osmscoutmapskiaIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, skiaDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapskia],
               install: true,
               install_dir: testInstallDir)

  test('Check TextMetrics compilation', TextMetricsTest)
endif

if ftDep.found()
  TextMetricsReferenceTest = executable('TextMetricsReferenceTest',
               'src/TextMetricsReferenceTest.cpp',
               include_directories: [testIncDir, include_directories('../Demos/include')],
               dependencies: [mathDep, openmpDep, catch2MainDep, ftDep],
               link_with: [osmscout],
               cpp_args: ['-DHAVE_LIB_FREETYPE', '-DTEXT_METRICS_FONT_PATH="' + meson.project_source_root() + '/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"'],
               install: true,
               install_dir: testInstallDir)

  test('Check TextMetricsReference compilation', TextMetricsReferenceTest)
endif

if ftDep.found() and buildMapCairo
  textMetricsCairoDeps = [mathDep, openmpDep, catch2MainDep, ftDep, pangocairoDep]
  textMetricsCairoArgs = ['-DHAVE_LIB_FREETYPE', '-DTEXT_METRICS_FONT_PATH="' + meson.project_source_root() + '/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"']

  # register the test font file as fontconfig application font (see test source)
  if fontconfigDep.found()
    textMetricsCairoDeps += fontconfigDep
    textMetricsCairoArgs += '-DHAVE_LIB_FONTCONFIG'
  endif

  TextMetricsCairoTest = executable('TextMetricsCairoTest',
               'src/TextMetricsCairoTest.cpp',
               include_directories: [testIncDir, osmscoutmapcairoIncDir, osmscoutmapIncDir, osmscoutIncDir, include_directories('../Demos/include')],
               dependencies: textMetricsCairoDeps,
               link_with: [osmscout, osmscoutmap, osmscoutmapcairo],
               cpp_args: textMetricsCairoArgs,
               install: true,
               install_dir: testInstallDir)

  test('Check TextMetricsCairo compilation', TextMetricsCairoTest)
endif

if ftDep.found() and buildMapSVG
  textMetricsSVGDeps = [mathDep, openmpDep, catch2MainDep, ftDep, pangoft2Dep]
  textMetricsSVGArgs = ['-DHAVE_LIB_FREETYPE', '-DTEXT_METRICS_FONT_PATH="' + meson.project_source_root() + '/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"']

  # register the test font file as fontconfig application font (see test source)
  if fontconfigDep.found()
    textMetricsSVGDeps += fontconfigDep
    textMetricsSVGArgs += '-DHAVE_LIB_FONTCONFIG'
  endif

  TextMetricsSVGTest = executable('TextMetricsSVGTest',
               'src/TextMetricsSVGTest.cpp',
               include_directories: [testIncDir, osmscoutmapsvgIncDir, osmscoutmapIncDir, osmscoutIncDir, include_directories('../Demos/include')],
               dependencies: textMetricsSVGDeps,
               link_with: [osmscout, osmscoutmap, osmscoutmapsvg],
               cpp_args: textMetricsSVGArgs,
               install: true,
               install_dir: testInstallDir)

  test('Check TextMetricsSVG compilation', TextMetricsSVGTest)
endif

if buildMapCairo and buildMapQt and buildMapSkia
  TextMetricsCrossBackendTest = executable('TextMetricsCrossBackendTest',
               'src/TextMetricsCrossBackendTest.cpp',
               include_directories: [testIncDir, osmscoutmapcairoIncDir, osmscoutmapqtIncDir, osmscoutmapskiaIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, qtMapDep, skiaDep, pangocairoDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapcairo, osmscoutmapqt, osmscoutmapskia],
               install: true,
               install_dir: testInstallDir)

  if host_machine.system() != 'windows'
    test('Check TextMetricsCrossBackend compilation', TextMetricsCrossBackendTest)
  endif
endif

if buildMapQt
  TextMetricsQtTest = executable('TextMetricsQtTest',
               'src/TextMetricsQtTest.cpp',
               include_directories: [testIncDir, osmscoutmapqtIncDir, osmscoutmapIncDir, osmscoutIncDir],
               dependencies: [mathDep, openmpDep, catch2MainDep, qtMapDep],
               link_with: [osmscout, osmscoutmap, osmscoutmapqt],
               install: true,
               install_dir: testInstallDir)

  # Qt DLLs are not on the test PATH under Windows (loader error 0xc0000135),
  # matching the CMake SKIPTEST convention. The test runs on other platforms.
  if host_machine.system() != 'windows'
    test('Check TextMetricsQt compilation', TextMetricsQtTest)
  endif
endif


