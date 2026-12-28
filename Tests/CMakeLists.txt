#---- FavoriteLocationService
osmscout_test_project(NAME FavoriteLocationServiceTest SOURCES src/FavoriteLocationServiceTest.cpp TARGET OSMScout::Client)

#---- FavoriteStore
osmscout_test_project(NAME FavoriteStoreTest SOURCES src/FavoriteStoreTest.cpp TARGET OSMScout::Client)

#---- DatabasePathRegistry
osmscout_test_project(NAME DatabaseOpenTest SOURCES src/DatabaseOpenTest.cpp TARGET OSMScout::Client)

#---- Style load resilience
osmscout_test_project(NAME StyleLoadResilienceTest SOURCES src/StyleLoadResilienceTest.cpp TARGET OSMScout::Client)
set_tests_properties(StyleLoadResilienceTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- Style report condensation
osmscout_test_project(NAME StyleReportCondensationTest SOURCES src/StyleReportCondensationTest.cpp TARGET OSMScout::Client)
set_tests_properties(StyleReportCondensationTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- AccessParse
#---- AccessParse
osmscout_test_project(NAME AccessParseTest SOURCES src/AccessParseTest.cpp)

#---- AreaIndexLookup
osmscout_test_project(NAME AreaIndexLookupTest SOURCES src/AreaIndexLookupTest.cpp)
set_tests_properties(AreaIndexLookupTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- AsyncProcessing
osmscout_test_project(NAME AsyncProcessingTest SOURCES src/AsyncProcessingTest.cpp)

#---- AsyncWorker
osmscout_test_project(NAME AsyncWorkerTest SOURCES src/AsyncWorkerTest.cpp)

#---- Bearing
osmscout_test_project(NAME BearingTest SOURCES src/BearingTest.cpp)

#---- BitsAndBytesNeeded
osmscout_test_project(NAME BitsAndBytesNeededTest SOURCES src/BitsAndBytesNeededTest.cpp)

#---- ByteTest
osmscout_test_project(NAME ByteTest SOURCES src/ByteTest.cpp)

#---- CachePerformance
osmscout_test_project(NAME CachePerformanceTest SOURCES src/CachePerformanceTest.cpp COMMAND --size 1000)

#---- TypeResolutionPerformance
osmscout_test_project(NAME TypeResolutionPerformanceTest SOURCES src/TypeResolutionPerformanceTest.cpp COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../stylesheets/map.ost")

#---- TypeResolution
osmscout_test_project(NAME TypeResolutionTest SOURCES src/TypeResolutionTest.cpp)
set_tests_properties(TypeResolutionTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- TypeInfoSetStorage
osmscout_test_project(NAME TypeInfoSetStorageTest SOURCES src/TypeInfoSetStorageTest.cpp)

#---- TypeDescriptionCoverage
osmscout_test_project(NAME TypeDescriptionCoverageTest SOURCES src/TypeDescriptionCoverageTest.cpp)
set_tests_properties(TypeDescriptionCoverageTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- TypeConfigDescription
osmscout_test_project(NAME TypeConfigDescriptionTest SOURCES src/TypeConfigDescriptionTest.cpp)
set_tests_properties(TypeConfigDescriptionTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")

#---- CalculateResolution
osmscout_test_project(NAME CalculateResolutionTest SOURCES src/CalculateResolutionTest.cpp)

#---- CancelableFuture
osmscout_test_project(NAME CancelableFutureTest SOURCES src/CancelableFutureTest.cpp)

#---- CmdLineParsing
osmscout_test_project(NAME CmdLineParsingTest SOURCES src/CmdLineParsingTest.cpp)

#---- ColorParse
osmscout_test_project(NAME ColorParseTest SOURCES src/ColorParseTest.cpp)

#---- CoordinateEncoding
osmscout_test_project(NAME CoordinateEncodingTest SOURCES src/CoordinateEncodingTest.cpp COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/data/testregion")

#---- FileFormatVersion
osmscout_test_project(NAME FileFormatVersionTest SOURCES src/FileFormatVersionTest.cpp TARGET OSMScout::Client)
set_tests_properties(FileFormatVersionTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- MapDownloadService
osmscout_test_project(NAME MapDownloadServiceTest SOURCES src/MapDownloadServiceTest.cpp TARGET OSMScout::Client)
set_tests_properties(MapDownloadServiceTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- MapManager
osmscout_test_project(NAME MapManagerTest SOURCES src/MapManagerTest.cpp TARGET OSMScout::Client)

#---- Latch
osmscout_test_project(NAME LatchTest SOURCES src/LatchTest.cpp)

#---- LocationLookup
osmscout_test_project(NAME LocationLookupTest SOURCES src/LocationServiceTest.cpp src/SearchForLocationByStringTest.cpp src/SearchForLocationByFormTest.cpp src/SearchForPOIByFormTest.cpp src/LocationIndexRegionCacheTest.cpp src/LocationBoundaryRegionTest.cpp TARGET OSMScout::Test OSMScout::Import)
set_source_files_properties(src/SearchForLocationByStringTest.cpp src/SearchForLocationByFormTest.cpp src/SearchForPOIByFormTest.cpp src/LocationServiceTest.cpp src/LocationIndexRegionCacheTest.cpp src/LocationBoundaryRegionTest.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION TRUE)
set_tests_properties(LocationLookupTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(LocationLookupTest PROPERTIES UNITY_BUILD FALSE)

#---- LocationDescription
osmscout_test_project(NAME LocationDescriptionServiceTest SOURCES src/LocationDescriptionServiceTest.cpp)
set_tests_properties(LocationDescriptionServiceTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(LocationDescriptionServiceTest PROPERTIES UNITY_BUILD FALSE)

#---- DescriptionService
osmscout_test_project(NAME DescriptionServiceTest SOURCES src/DescriptionServiceTest.cpp)
set_tests_properties(DescriptionServiceTest PROPERTIES UNITY_BUILD FALSE)

#---- NumberSetPerformance
osmscout_test_project(NAME NumberSetPerformanceTest SOURCES src/NumberSetPerformanceTest.cpp)

#---- OpeningHours
osmscout_test_project(NAME OpeningHoursTest SOURCES src/OpeningHoursTest.cpp)

#---- ReaderScannerPerformance
osmscout_test_project(NAME ReaderScannerPerformanceTest SOURCES src/ReaderScannerPerformanceTest.cpp COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/data/testregion")

#---- MultiDBRouting
osmscout_test_project(NAME MultiDBRoutingTest SOURCES src/MultiDBRoutingTest.cpp COMMAND 50.412 14.534 50.424 14.6013 "${CMAKE_CURRENT_SOURCE_DIR}/data/testregion")

#---- WaypointRouting
osmscout_test_project(NAME WaypointRoutingTest SOURCES src/WaypointRoutingTest.cpp)
set_tests_properties(WaypointRoutingTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#---- NavigationAgent
osmscout_test_project(NAME NavigationAgentTest SOURCES src/NavigationAgentTest.cpp)

#---- ThreadedDatabase
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
	osmscout_test_project(NAME ThreadedDatabaseTest SOURCES src/ThreadedDatabaseTest.cpp TARGET OSMScout::Map COMMAND --threads 100 --iterations 1000 "${CMAKE_CURRENT_SOURCE_DIR}/data/testregion" "${CMAKE_CURRENT_SOURCE_DIR}/../stylesheets/standard.oss")
else()
	message("Skip ThreadedDatabase test, libosmscout-map is missing.")
endif()

#---- TextLookupTest
if(MARISA_FOUND)
	osmscout_demo_project(NAME TextLookupTest SOURCES src/TextLookupTest.cpp TARGET OSMScout::OSMScout OSMScout::OSMScout)

	add_test(NAME TextLookupTest-vysoka
		COMMAND TextLookupTest
		--expected-results 5
		"${CMAKE_CURRENT_SOURCE_DIR}/data/testregion"
		"vysoka"
		)

	add_test(NAME TextLookupTest-Vysoká
		COMMAND TextLookupTest
		--expected-results 5
		"${CMAKE_CURRENT_SOURCE_DIR}/data/testregion"
		"Vysoká"
		)

	add_test(NAME TextLookupTest-bosyne
		COMMAND TextLookupTest
		--expected-results 1
		"${CMAKE_CURRENT_SOURCE_DIR}/data/testregion"
		"bosyne"
		)
else()
	message("Skip TextLookupTest test, Marisa library is missing.")
endif()

#---- Thread
if(NOT MINGW AND NOT MSYS)
  osmscout_test_project(NAME ThreadTest SOURCES src/ThreadTest.cpp)
endif()

#---- DrawTextQt
if(${OSMSCOUT_BUILD_MAP_QT} AND TARGET OSMScout::MapQt)
	set(src_files src/DrawTextQt.cpp include/DrawWindow.h)
	qt_wrap_cpp(src_files include/DrawWindow.h)
	osmscout_test_project(NAME DrawTextQt SOURCES ${src_files} TARGET OSMScout::Map OSMScout::MapQt Qt::Widgets SKIPTEST)
else()
	message("Skip DrawTextQt test, libosmscout-map-qt is missing.")
endif()

#---- Geometry
osmscout_test_project(NAME GeometryTest SOURCES src/GeometryTest.cpp)

#---- HeaderCheck
osmscout_test_project(NAME HeaderCheckTest SOURCES src/HeaderCheckTest.cpp)

#---- HighwayMilestoneFeature
osmscout_test_project(NAME HighwayMilestoneFeatureTest SOURCES src/HighwayMilestoneFeatureTest.cpp)
set_tests_properties(HeaderCheckTest PROPERTIES ENVIRONMENT "SOURCE_ROOT=${CMAKE_SOURCE_DIR}")

#---- WaterIndex
if(${OSMSCOUT_BUILD_IMPORT} AND TARGET OSMScout::Import)
	osmscout_test_project(NAME WaterIndexTest SOURCES src/WaterIndexTest.cpp TARGET OSMScout::Import)

	osmscout_test_project(NAME JsonWriterTest SOURCES src/JsonWriterTest.cpp TARGET OSMScout::Import)

	osmscout_test_project(NAME DbJsonWriterTest SOURCES src/DbJsonWriterTest.cpp TARGET OSMScout::Import)
	set_tests_properties(DbJsonWriterTest PROPERTIES ENVIRONMENT "TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")

	osmscout_test_project(NAME OptimizeAreaWayIdsTest SOURCES src/OptimizeAreaWayIdsTest.cpp TARGET OSMScout::Import)

	osmscout_test_project(NAME BoundaryTypesTest SOURCES src/BoundaryTypesTest.cpp TARGET OSMScout::Import)
	set_tests_properties(BoundaryTypesTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

	add_test(NAME ClientUpdateCheckTest COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/mapgen/client-check-test.sh)

	# The basemap step needs a GNU userland (md5sum, GNU coreutils); it reports
	# itself as skipped where that is missing, so it is registered for Linux.
	if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
		add_test(NAME BasemapCheckTest COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/mapgen/basemap-check-test.sh)
	endif()
else()
	message("Skip WaterIndex test, libosmscout-import is missing.")
endif()

#---- Java client JNI signatures
# Host-side comparison of the Java native declarations with the JNI functions: a parameter read
# with the wrong type yields garbage instead of an error (see the magnification incident).
#
# Not registered on Windows: `bash` resolves to C:\Windows\System32\bash.exe there, the WSL
# launcher, and not to a shell, so the script never runs (same guard in Tests/meson.build).
if(TARGET osmscout_client_java AND NOT WIN32)
	add_test(NAME JniSignatureParityTest COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check-jni-signatures.sh)
endif()

#---- Self-appends of a sequence
# Host-side check that no append reads the element it stores out of the sequence it appends to: the
# sequence may move its storage while it grows, and a geometry then loses or gains a point (GCC
# reported the shape once, see the script).
#
# Not registered on Windows for the same reason as the check above: `bash` resolves to the WSL
# launcher there and not to a shell (same guard in Tests/meson.build).
if(NOT WIN32)
	add_test(NAME VectorSelfAppendTest COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check-vector-self-append.sh)
endif()

#---- WorkQueue
osmscout_test_project(NAME WorkQueueTest SOURCES src/WorkQueueTest.cpp)

#---- MapRotate
if(NOT MINGW AND NOT MSYS)
	if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
		osmscout_test_project(NAME MapRotateTest SOURCES src/MapRotateTest.cpp TARGET OSMScout::Map)
	else()
		message("Skip MapRotate test, libosmscout-map is missing.")
	endif()
endif()

#---- EncodeNumber
osmscout_test_project(NAME EncodeNumberTest SOURCES src/EncodeNumberTest.cpp)

#---- FeatureLabelTest
osmscout_test_project(NAME FeatureLabelTest SOURCES src/FeatureLabelTest.cpp)

#---- File
osmscout_test_project(NAME FileTest SOURCES src/FileTest.cpp)

#---- FileScannerWriter
osmscout_test_project(NAME FileScannerWriterTest SOURCES src/FileScannerWriterTest.cpp)

#---- ObjectVariantData
osmscout_test_project(NAME ObjectVariantDataTest SOURCES src/ObjectVariantDataTest.cpp)

#---- GeoCoordParse
osmscout_test_project(NAME GeoCoordParseTest SOURCES src/GeoCoordParseTest.cpp)

#---- NumberSet
osmscout_test_project(NAME NumberSetTest SOURCES src/NumberSetTest.cpp)

#---- SpeedAgent
osmscout_test_project(NAME SpeedAgentTest SOURCES src/SpeedAgentTest.cpp)

#---- ScanConversion
osmscout_test_project(NAME RoutePostprocessorTest SOURCES src/RoutePostprocessorTest.cpp)

#---- ScanConversion
osmscout_test_project(NAME ScanConversionTest SOURCES src/ScanConversionTest.cpp)

#---- ScreenMask
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME ScreenMaskTest SOURCES src/ScreenMaskTest.cpp TARGET OSMScout::Map)
else()
	message("Skip ScreenMask test, libosmscout-map is missing.")
endif()

#---- StringUtils
osmscout_test_project(NAME StringUtilsTest SOURCES src/StringUtilsTest.cpp)

#---- StringMatcher
osmscout_test_project(NAME StringMatcherTest SOURCES src/StringMatcherTest.cpp)

#---- SearchScope
osmscout_test_project(NAME SearchScopeTest SOURCES src/SearchScopeTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- SearchScopeExtent
# The derivation the scope filter rests on (issue #20): it loads the scope region's
# object, so the case and the unit under test are built together, against the
# client library that owns DBInstance, and the case imports its own fixture at
# start-up - which is why it carries its own main and unity build is off.
osmscout_test_project(NAME SearchScopeExtentTest
  SOURCES src/SearchScopeExtentTest.cpp ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src/search_scope_extent.cpp
  TARGET OSMScout::Client OSMScout::Test OSMScout::Import
  INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)
set_source_files_properties(src/SearchScopeExtentTest.cpp ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src/search_scope_extent.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION TRUE)
set_tests_properties(SearchScopeExtentTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(SearchScopeExtentTest PROPERTIES UNITY_BUILD FALSE)

#---- SearchBreaker
# The search-request lifecycle (one slot per surface, one generation per request, the
# abort predicate) is the single decision every search surface's cancellation rests on,
# so it is unit-tested here rather than only through the Kotlin seam tests, which go
# through a fake client and cannot see a supersede or a cancellation at all.
osmscout_test_project(NAME SearchBreakerTest SOURCES src/SearchBreakerTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RoutingProgressThrottle
osmscout_test_project(NAME RoutingProgressThrottleTest SOURCES src/RoutingProgressThrottleTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- FramePixelLayout
# The JNI render entry points hand the frame to two consumers that read different layouts
# (Bitmap.setPixels reads 0xAARRGGBB words, Bitmap.copyPixelsFromBuffer reads the bitmap's own
# byte order). Writing one layout into the other destination is a red/blue channel swap, so the
# helper is unit-tested here rather than only covered by the Kotlin-side seam tests, which go
# through a fake client and cannot see a byte order at all.
osmscout_test_project(NAME FramePixelLayoutTest SOURCES src/FramePixelLayoutTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RouteStepTime
osmscout_test_project(NAME RouteStepTimeTest SOURCES src/RouteStepTimeTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RouteStepModel
# The route step model and its producers: one step per described node, leg values, the completeness
# guard against the description kinds of core, and the live-guidance progress facts.
osmscout_test_project(NAME RouteStepModelTest SOURCES src/RouteStepModelTest.cpp TARGET OSMScout::Client)
set_tests_properties(RouteStepModelTest PROPERTIES ENVIRONMENT "SOURCE_ROOT=${CMAKE_SOURCE_DIR}")

#---- RouteStepCollision
# The new model must not shadow the Qt client's exported route step: a translation unit that
# includes both headers has to name the one it means.
# Skipped under CMake (project convention for Qt tests): the Windows loader cannot find the Qt
# DLLs in all CMake CI setups (MSYS: 0xc0000135). The compile-time checks of the test run while
# building the executable, which is what guards the shadowing; the meson build still runs it.
if(${OSMSCOUT_BUILD_CLIENT_QT} AND TARGET OSMScout::ClientQt)
  osmscout_test_project(NAME RouteStepCollisionTest SOURCES src/RouteStepCollisionTest.cpp TARGET OSMScout::Client OSMScout::ClientQt SKIPTEST)
else()
  message("Skip RouteStepCollision test, libosmscout-client-qt is missing.")
endif()

#---- QtRouteDataWaypoints
# The Qt route object carries the requested stops as plain snapshots; getWaypoint() turns one
# back into a LocationEntry so QML can display it or route to it again.
if(${OSMSCOUT_BUILD_CLIENT_QT} AND TARGET OSMScout::ClientQt)
  osmscout_test_project(NAME QtRouteDataWaypointsTest SOURCES src/QtRouteDataWaypointsTest.cpp TARGET OSMScout::Client OSMScout::ClientQt SKIPTEST)
else()
  message("Skip QtRouteDataWaypoints test, libosmscout-client-qt is missing.")
endif()

#---- RenderLabelBounds
# The Java render states the label line-wrapping bounds instead of inheriting them, so a long
# multi-word label is wrapped instead of running across the map. The four values come from a
# dependency-free helper (render_label_bounds.h) the test reads as well, and the difference from the
# library's non-binding default fit-to-width is pinned here, on a host with no map database.
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME RenderLabelBoundsTest SOURCES src/RenderLabelBoundsTest.cpp TARGET OSMScout::Map INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)
else()
  message("Skip RenderLabelBounds test, libosmscout-map is missing.")
endif()

#---- RouteFailureKind
# The kind a failed route calculation is reported with is decided by one dependency-free function;
# it is checked here rather than only through a route that needs a routing database, and the numbers
# this test pins are the ones RouteCallback.java declares.
osmscout_test_project(NAME RouteFailureKindTest SOURCES src/RouteFailureKindTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RouteLength
osmscout_test_project(NAME RouteLengthTest SOURCES src/RouteLengthTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RouteStart
osmscout_test_project(NAME RouteStartTest SOURCES src/RouteStartTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- RoutingProfileSpeed
osmscout_test_project(NAME RoutingProfileSpeedTest SOURCES src/RoutingProfileSpeedTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- TypeIconPixels
# The two decisions behind renderTypeIcon (the scale the artwork is fitted with and the word Java
# receives for one surface pixel) are arithmetic that a rendering test could not show as wrong: a
# wrong fit draws a small or clipped icon, a missing un-premultiplication draws a black fringe. They
# live in a dependency-free helper and are pinned here, on a host that has no map database.
osmscout_test_project(NAME TypeIconPixelsTest SOURCES src/TypeIconPixelsTest.cpp INCLUDES ${PROJECT_SOURCE_DIR}/libosmscout-client-java/src)

#---- StdByteTest
osmscout_test_project(NAME StdByteTest SOURCES src/StdByteTest.cpp)

#---- Signal
osmscout_test_project(NAME SignalTest SOURCES src/SignalTest.cpp)

#---- TilingTest
osmscout_test_project(NAME TilingTest SOURCES src/TilingTest.cpp)

#---- TimeParse
osmscout_test_project(NAME TimeParseTest SOURCES src/TimeParseTest.cpp)

#---- WStringStringConversion
osmscout_test_project(NAME WStringStringConversionTest SOURCES src/WStringStringConversionTest.cpp)

#---- TransPolygon
osmscout_test_project(NAME TransPolygonTest SOURCES src/TransPolygonTest.cpp)

#---- GeoBox
osmscout_test_project(NAME GeoBoxTest SOURCES src/GeoBoxTest.cpp)

#---- OSTAndOSSTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
	osmscout_test_project(NAME OSTAndOSSTest SOURCES src/OSTAndOSSTest.cpp TARGET OSMScout::Map SKIPTEST)

	set(STYLESHEETS
		standard.oss
		winter-sports.oss
		boundaries.oss
		railways.oss
		motorways.oss
		public-transport.oss
		cycle.oss)

	foreach(STYLESHEET ${STYLESHEETS})
		add_test(NAME CheckStyleSheet-${STYLESHEET}
			COMMAND OSTAndOSSTest
			--warning-as-error
			${CMAKE_CURRENT_SOURCE_DIR}/../stylesheets/map.ost
			${CMAKE_CURRENT_SOURCE_DIR}/../stylesheets/${STYLESHEET})
	endforeach()
else()
    message("Skip OSTAndOSS test, libosmscout-map is missing.")
endif()

#---- TileDataConversionTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
	osmscout_test_project(NAME TileDataConversionTest SOURCES src/TileDataConversionTest.cpp src/TestAllocationCounter.cpp TARGET OSMScout::OSMScout OSMScout::Map Catch2::Catch2WithMain)
	set_tests_properties(TileDataConversionTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

	# The comparison holds the previous conversion as its baseline and measures durations, so it is a
	# performance test: it is excluded from the sanitizer configuration the same way PerformanceTest is
	# (ctest --exclude-regex "PerformanceTest" matches this name as well).
	osmscout_test_project(NAME TileDataConversionPerformanceTest SOURCES src/TileDataConversionPerformanceTest.cpp TARGET OSMScout::OSMScout OSMScout::Map Catch2::Catch2WithMain)
	set_tests_properties(TileDataConversionPerformanceTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR}")
else()
    message("Skip TileDataConversionTest, libosmscout-map is missing.")
endif()

#---- PerformanceTest
if(${OSMSCOUT_BUILD_MAP})
	osmscout_demo_project(NAME PerformanceTest SOURCES src/PerformanceTest.cpp TARGET OSMScout::OSMScout OSMScout::Map)
	target_include_directories(PerformanceTest PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include/PerformanceTest)

	set(PERFORMANCE_TEST_DRIVERS noop none)

	if(${OSMSCOUT_BUILD_MAP_CAIRO})
		target_link_libraries(PerformanceTest OSMScout::MapCairo)
		set(HAVE_LIB_OSMSCOUTMAPCAIRO 1)
		set(PERFORMANCE_TEST_DRIVERS ${PERFORMANCE_TEST_DRIVERS} cairo)
	endif()
	if(${OSMSCOUT_BUILD_MAP_QT})
		target_link_libraries(PerformanceTest OSMScout::MapQt Qt::Widgets)
		set(HAVE_LIB_OSMSCOUTMAPQT 1)
		if(MSVC)
			visual_studio_qt_helper("PerformanceTest")
		endif()
		if(OSMSCOUT_INSTALL_QT_DLL AND TARGET Qt::windeployqt)
			add_custom_command(TARGET PerformanceTest
				POST_BUILD
				COMMAND set PATH=%PATH%$<SEMICOLON>${qt_install_prefix}/bin
				COMMAND Qt::windeployqt --dir "${CMAKE_BINARY_DIR}/windeployqt" "$<TARGET_FILE_DIR:PerformanceTest>/$<TARGET_FILE_NAME:PerformanceTest>"
				)
		endif()
		set(PERFORMANCE_TEST_DRIVERS ${PERFORMANCE_TEST_DRIVERS} Qt)
	endif()
	if(${OSMSCOUT_BUILD_MAP_AGG})
		target_link_libraries(PerformanceTest OSMScout::MapAGG)
		set(HAVE_LIB_OSMSCOUTMAPAGG 1)
		set(PERFORMANCE_TEST_DRIVERS ${PERFORMANCE_TEST_DRIVERS} agg)
	endif()
	if(${OSMSCOUT_BUILD_MAP_OPENGL} AND TARGET glfw)
		target_link_libraries(PerformanceTest OSMScout::MapOpenGL glfw)
		set(HAVE_LIB_OSMSCOUTMAPOPENGL 1)
		set(PERFORMANCE_TEST_DRIVERS ${PERFORMANCE_TEST_DRIVERS} opengl)
	endif()
	if(${OSMSCOUT_BUILD_MAP_GDI})
		target_link_libraries(PerformanceTest OSMScout::MapGDI)
		set(HAVE_LIB_OSMSCOUTMAPGDI 1)
		set(PERFORMANCE_TEST_DRIVERS ${PERFORMANCE_TEST_DRIVERS} gdi)
	endif()

	option(PERF_TEST_GPERFTOOLS_USAGE "Enable Gperftools in Performance test" ${GPERFTOOLS_USAGE})
	if(${PERF_TEST_GPERFTOOLS_USAGE})
		target_include_directories(PerformanceTest PRIVATE ${GPERFTOOLS_INCLUDE_DIRS})
		target_link_libraries(PerformanceTest ${GPERFTOOLS_LIBRARIES})
	endif()
	configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/PerformanceTestConfig.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/include/PerformanceTest/config.h)

	set(STYLESHEETS
		standard.oss
		winter-sports.oss
		boundaries.oss
		railways.oss
		motorways.oss
		public-transport.oss
		cycle.oss)

	foreach(DRIVER ${PERFORMANCE_TEST_DRIVERS})
		foreach(STYLESHEET ${STYLESHEETS})
			add_test(NAME PerformanceTest-${DRIVER}-${STYLESHEET}
				COMMAND PerformanceTest
				--debug
				--driver ${DRIVER}
				--icons "${CMAKE_CURRENT_SOURCE_DIR}/../libosmscout/data/icons/svg/standard"
				--font "${CMAKE_CURRENT_SOURCE_DIR}/../libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"
				--shaders "${CMAKE_CURRENT_SOURCE_DIR}/../libosmscout-map-opengl/data/shaders"
				"${CMAKE_CURRENT_SOURCE_DIR}/../Tests/data/testregion"
				"${CMAKE_CURRENT_SOURCE_DIR}/../stylesheets/${STYLESHEET}"
				50.3806 14.5418 50.3806 14.5418)
		endforeach()
	endforeach()

else()
	message("Skip PerformanceTest test, libosmscout-map is missing.")
endif()

#---- LabelLayouterTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
	osmscout_test_project(NAME LabelLayouterTest SOURCES src/LabelLayouterTest.cpp TARGET OSMScout::Map)
else()
	message("Skip LabelLayouterTest, libosmscout-map is missing.")
endif()

#---- LabelPathTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
	osmscout_test_project(NAME LabelPathTest SOURCES src/LabelPathTest.cpp TARGET OSMScout::Map)
else()
	message("Skip LabelPathTest, libosmscout-map is missing.")
endif()

#---- Base64
osmscout_test_project(NAME Base64Test SOURCES src/Base64Test.cpp)

#---- CoordBufferTest
osmscout_test_project(NAME CoordBufferTest SOURCES src/CoordBufferTest.cpp)

#---- ClientQtThreading
if(${OSMSCOUT_BUILD_CLIENT_QT} AND TARGET OSMScout::MapQt AND TARGET OSMScout::ClientQt)
	set(src_files src/ClientQtThreading.cpp)
	qt_wrap_cpp(src_files include/ClientQtThreading.h)
	osmscout_test_project(NAME ClientQtThreading SOURCES ${src_files} TARGET OSMScout::Map OSMScout::MapQt OSMScout::ClientQt Qt::Widgets SKIPTEST)
else()
	message("Skip ClientQtThreading test, libosmscout-client-qt is missing.")
endif()

#---- QtFileDownloader
if(${OSMSCOUT_BUILD_CLIENT_QT} AND TARGET OSMScout::MapQt AND TARGET OSMScout::ClientQt)
	set(src_files src/QtFileDownloaderTest.cpp)
	qt_wrap_cpp(src_files include/DownloaderTest.h)
	osmscout_test_project(NAME QtFileDownloaderTest SOURCES ${src_files} TARGET OSMScout::Map OSMScout::MapQt OSMScout::ClientQt Qt::Widgets SKIPTEST)
else()
	message("Skip QtFileDownloader test, libosmscout-client-qt is missing.")
endif()

#---- ScreenBox
osmscout_test_project(NAME ScreenBoxTest SOURCES src/ScreenBoxTest.cpp)

#---- SunriseSunsetTest
osmscout_test_project(NAME SunriseSunsetTest SOURCES src/SunriseSunsetTest.cpp)

#---- PolygonCenterTest
osmscout_test_project(NAME PolygonCenterTest SOURCES src/PolygonCenterTest.cpp)

#---- SymbolRendererSVG
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map AND TARGET OSMScout::MapSVG)
  osmscout_test_project(NAME SymbolRendererSVGTest SOURCES src/SymbolRendererSVGTest.cpp TARGET OSMScout::Map OSMScout::MapSVG)
else()
  message("Skip SymbolRendererSVG test, libosmscout-map-svg is missing.")
endif()

#---- MapPainterAreaBorderRender
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map AND TARGET OSMScout::MapSVG)
  osmscout_test_project(NAME MapPainterAreaBorderRenderTest SOURCES src/MapPainterAreaBorderRenderTest.cpp TARGET OSMScout::Map OSMScout::MapSVG)
else()
  message("Skip MapPainterAreaBorderRender test, libosmscout-map-svg is missing.")
endif()

#---- StyleConfigSymbols
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME StyleConfigSymbolsTest SOURCES src/StyleConfigSymbolsTest.cpp TARGET OSMScout::Map)
  set_tests_properties(StyleConfigSymbolsTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip StyleConfigSymbols test, libosmscout-map is missing.")
endif()

#---- StyleConfigLookupCost
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME StyleConfigLookupCostTest SOURCES src/StyleConfigLookupCostTest.cpp TARGET OSMScout::Map)
  set_tests_properties(StyleConfigLookupCostTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip StyleConfigLookupCost test, libosmscout-map is missing.")
endif()

#---- RoadStyleColors
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME RoadStyleColorsTest SOURCES src/RoadStyleColorsTest.cpp TARGET OSMScout::Map)
  set_tests_properties(RoadStyleColorsTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip RoadStyleColors test, libosmscout-map is missing.")
endif()

#---- PatternLookup
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME PatternLookupTest SOURCES src/PatternLookupTest.cpp TARGET OSMScout::Map)
  set_tests_properties(PatternLookupTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip PatternLookup test, libosmscout-map is missing.")
endif()

#---- FontNameResolution
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME FontNameResolutionTest SOURCES src/FontNameResolutionTest.cpp TARGET OSMScout::Map)
  set_tests_properties(FontNameResolutionTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip FontNameResolution test, libosmscout-map is missing.")
endif()

#---- RouteStyleColors
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME RouteStyleColorsTest SOURCES src/RouteStyleColorsTest.cpp TARGET OSMScout::Map)
  set_tests_properties(RouteStyleColorsTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip RouteStyleColors test, libosmscout-map is missing.")
endif()

#---- MercatorProjection
osmscout_test_project(NAME MercatorProjectionTest SOURCES src/MercatorProjectionTest.cpp)

#---- LaneEvaluation (manual evaluation tooling, not a CI test)
set(_lane_eval_sources
    src/LaneEvaluation.cpp
    src/LaneEvaluationCommon.cpp
    src/LaneEvaluationCompare.cpp)

add_executable(LaneEvaluation ${_lane_eval_sources})
set_target_properties(LaneEvaluation PROPERTIES FOLDER "Tests")
target_link_libraries(LaneEvaluation OSMScout::OSMScout nlohmann_json::nlohmann_json)
target_include_directories(LaneEvaluation PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(${OSMSCOUT_BUILD_MAP_CAIRO})
    target_link_libraries(LaneEvaluation OSMScout::Map OSMScout::MapCairo)
    target_compile_definitions(LaneEvaluation PRIVATE HAVE_MAP_CAIRO=1)
endif()

#---- MapPainterSkiaTest
if(${OSMSCOUT_BUILD_MAP_SKIA})
  osmscout_test_project(NAME MapPainterSkiaTest SOURCES src/MapPainterSkiaTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapSkia Catch2::Catch2WithMain)
endif()

#---- MapPainterRouteTest
if(${OSMSCOUT_BUILD_MAP_CAIRO})
  osmscout_test_project(NAME MapPainterRouteTest SOURCES src/MapPainterRouteTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapCairo Catch2::Catch2WithMain)
endif()

#---- MapPainterShieldTest
if(${OSMSCOUT_BUILD_MAP_CAIRO})
  osmscout_test_project(NAME MapPainterShieldTest SOURCES src/MapPainterShieldTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapCairo Catch2::Catch2WithMain)

  # The test configures the painter with the font file the repository ships and
  # prepares nothing itself: resolving that file to the face it holds is the job
  # of the backend
  target_compile_definitions(MapPainterShieldTest PRIVATE TEXT_METRICS_FONT_PATH="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf")
endif()

#---- MapPainterShieldQtTest (Qt DLL loader issue under Windows CMake CI: SKIPTEST, like TextMetricsQtTest)
if(${OSMSCOUT_BUILD_MAP_QT})
  osmscout_test_project(NAME MapPainterShieldQtTest SOURCES src/MapPainterShieldQtTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapQt Qt::Widgets Catch2::Catch2WithMain SKIPTEST)
endif()

#---- MapPainterFrameBuffersTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterFrameBuffersTest SOURCES src/MapPainterFrameBuffersTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterFrameBuffers test, libosmscout-map is missing.")
endif()

#---- MapPainterAreaPreparationTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterAreaPreparationTest SOURCES src/MapPainterAreaPreparationTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterAreaPreparation test, libosmscout-map is missing.")
endif()

#---- MapPainterAreaVisibilityCullTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterAreaVisibilityCullTest SOURCES src/MapPainterAreaVisibilityCullTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterAreaVisibilityCull test, libosmscout-map is missing.")
endif()

#---- OpenGLAreaVisibilityTest
#
# The decision of the OpenGL backend's area step is a free function, but the test needs a GL link to
# reach it, so it is registered under the same condition as the OpenGL driver of PerformanceTest.
if(${OSMSCOUT_BUILD_MAP_OPENGL} AND TARGET OSMScout::MapOpenGL AND TARGET glfw)
  osmscout_test_project(NAME OpenGLAreaVisibilityTest SOURCES src/OpenGLAreaVisibilityTest.cpp TARGET OSMScout::MapOpenGL glfw)
  # The one case that needs a painter takes the bundled font file and the shader directory of the
  # OpenGL backend, the same resources the OpenGL driver of PerformanceTest is started with.
  target_compile_definitions(OpenGLAreaVisibilityTest PRIVATE
    OPENGL_TEST_FONT_FILE="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf"
    OPENGL_TEST_SHADER_DIR="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/shaders")
else()
  message("Skip OpenGLAreaVisibilityTest test, libosmscout-map-opengl is missing.")
endif()

#---- PolygonTriangulationTest
#
# The triangulation the OpenGL backend uses makes no GL call itself, but the test links the OpenGL
# library to reach it, so it is registered under the same condition as that backend's other tests.
if(${OSMSCOUT_BUILD_MAP_OPENGL} AND TARGET OSMScout::MapOpenGL)
  osmscout_test_project(NAME PolygonTriangulationTest SOURCES src/PolygonTriangulationTest.cpp TARGET OSMScout::MapOpenGL)
else()
  message("Skip PolygonTriangulationTest, libosmscout-map-opengl is missing.")
endif()

#---- StyleConfigVisibilityBoundsTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME StyleConfigVisibilityBoundsTest SOURCES src/StyleConfigVisibilityBoundsTest.cpp TARGET OSMScout::Map)
else()
  message("Skip StyleConfigVisibilityBounds test, libosmscout-map is missing.")
endif()

#---- MapPainterWayCullingTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterWayCullingTest SOURCES src/MapPainterWayCullingTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterWayCulling test, libosmscout-map is missing.")
endif()

#---- MapPainterPointObjectCullingTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterPointObjectCullingTest SOURCES src/MapPainterPointObjectCullingTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterPointObjectCulling test, libosmscout-map is missing.")
endif()

#---- MapPainterIconSymbolPreferenceTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterIconSymbolPreferenceTest SOURCES src/MapPainterIconSymbolPreferenceTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterIconSymbolPreference test, libosmscout-map is missing.")
endif()

#---- MapPainterLabelCullingTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterLabelCullingTest SOURCES src/MapPainterLabelCullingTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterLabelCulling test, libosmscout-map is missing.")
endif()

#---- MapPainterLabelReuseTest
if(${OSMSCOUT_BUILD_MAP} AND TARGET OSMScout::Map)
  osmscout_test_project(NAME MapPainterLabelReuseTest SOURCES src/MapPainterLabelReuseTest.cpp TARGET OSMScout::Map)
else()
  message("Skip MapPainterLabelReuse test, libosmscout-map is missing.")
endif()

#---- TextMetricsTest
if(${OSMSCOUT_BUILD_MAP_SKIA})
  osmscout_test_project(NAME TextMetricsTest SOURCES src/TextMetricsTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapSkia Catch2::Catch2WithMain)
endif()

#---- TextMetricsCairoTest: cross-backend check Cairo (Pango) vs FreeType reference
if(HAVE_LIB_FREETYPE AND ${OSMSCOUT_BUILD_MAP_CAIRO})
  osmscout_test_project(NAME TextMetricsCairoTest SOURCES src/TextMetricsCairoTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapCairo Catch2::Catch2WithMain Freetype::Freetype INCLUDES ${PROJECT_SOURCE_DIR}/Demos/include ${CAIRO_INCLUDE_DIRS})
  target_compile_definitions(TextMetricsCairoTest PRIVATE TEXT_METRICS_FONT_PATH="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf" HAVE_LIB_FREETYPE)

  # Optional direct fontconfig usage: the test registers the bundled font
  # file as a fontconfig application font so that the fontconfig-based
  # font resolution of the cairo backend finds the exact font even on
  # systems without the font installed system-wide
  find_package(Fontconfig QUIET)
  if(TARGET Fontconfig::Fontconfig)
    # must stay plain: osmscout_test_project links via the plain signature
    target_link_libraries(TextMetricsCairoTest Fontconfig::Fontconfig)
    target_compile_definitions(TextMetricsCairoTest PRIVATE HAVE_LIB_FONTCONFIG)
  endif()
endif()

#---- TextMetricsCrossBackendTest: cross-backend (Cairo/Qt/Skia) dimensions + glyph offsets
if(${OSMSCOUT_BUILD_MAP_CAIRO} AND ${OSMSCOUT_BUILD_MAP_QT} AND ${OSMSCOUT_BUILD_MAP_SKIA})
  osmscout_test_project(NAME TextMetricsCrossBackendTest SOURCES src/TextMetricsCrossBackendTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapCairo OSMScout::MapQt OSMScout::MapSkia Qt::Widgets Catch2::Catch2WithMain SKIPTEST)
endif()

#---- TextMetricsSVGTest: SVG text metrics (pango and pango-less stack) vs the pango baseline
if(HAVE_LIB_FREETYPE AND ${OSMSCOUT_BUILD_MAP_SVG})
  osmscout_test_project(NAME TextMetricsSVGTest SOURCES src/TextMetricsSVGTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapSVG Catch2::Catch2WithMain Freetype::Freetype INCLUDES ${PROJECT_SOURCE_DIR}/Demos/include)
  target_compile_definitions(TextMetricsSVGTest PRIVATE TEXT_METRICS_FONT_PATH="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf" HAVE_LIB_FREETYPE)

  # Optional direct fontconfig usage: the test registers the bundled font
  # file as a fontconfig application font, so that the font resolution of both
  # text stacks (fontconfig for the pango-less stack, pangoft2 for pango)
  # finds the exact font even without the font installed system-wide
  find_package(Fontconfig QUIET)
  if(TARGET Fontconfig::Fontconfig)
    # must stay plain: osmscout_test_project links via the plain signature
    target_link_libraries(TextMetricsSVGTest Fontconfig::Fontconfig)
    target_compile_definitions(TextMetricsSVGTest PRIVATE HAVE_LIB_FONTCONFIG)
  endif()
endif()

#---- TextMetricsReferenceTest
if(HAVE_LIB_FREETYPE)
  osmscout_test_project(NAME TextMetricsReferenceTest SOURCES src/TextMetricsReferenceTest.cpp TARGET OSMScout::OSMScout Catch2::Catch2WithMain Freetype::Freetype INCLUDES ${PROJECT_SOURCE_DIR}/Demos/include)
  target_compile_definitions(TextMetricsReferenceTest PRIVATE TEXT_METRICS_FONT_PATH="${PROJECT_SOURCE_DIR}/libosmscout-map-opengl/data/fonts/LiberationSans-Regular.ttf" HAVE_LIB_FREETYPE)
endif()

#---- TextMetricsQtTest
# Skipped under CMake (project convention for Qt tests): the Windows loader
# cannot find the Qt DLLs in all CMake CI setups (MSYS: 0xc0000135). The
# meson build registers the test on non-Windows hosts only.
if(${OSMSCOUT_BUILD_MAP_QT})
  osmscout_test_project(NAME TextMetricsQtTest SOURCES src/TextMetricsQtTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapQt Qt::Widgets Catch2::Catch2WithMain SKIPTEST)
endif()

#---- SymbolRendererSkiaTest
if(${OSMSCOUT_BUILD_MAP_SKIA})
  osmscout_test_project(NAME SymbolRendererSkiaTest SOURCES src/SymbolRendererSkiaTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapSkia Catch2::Catch2WithMain)
endif()

#---- SVGIconSkiaTest
if(${OSMSCOUT_BUILD_MAP_SKIA})
  osmscout_test_project(NAME SVGIconSkiaTest SOURCES src/SVGIconSkiaTest.cpp TARGET OSMScout::OSMScout OSMScout::Map OSMScout::MapSkia Catch2::Catch2WithMain)
endif()

#---- MapPainterCairoPatternTest: the report of a pattern fill the backend cannot serve
if(${OSMSCOUT_BUILD_MAP_CAIRO} AND TARGET OSMScout::Map AND TARGET OSMScout::MapCairo)
  osmscout_test_project(NAME MapPainterCairoPatternTest SOURCES src/MapPainterCairoPatternTest.cpp TARGET OSMScout::Map OSMScout::MapCairo Catch2::Catch2WithMain)
  set_tests_properties(MapPainterCairoPatternTest PROPERTIES ENVIRONMENT "TESTS_TOP_DIR=${CMAKE_CURRENT_SOURCE_DIR};TESTS_TMP_DIR=${CMAKE_CURRENT_BINARY_DIR}")
else()
  message("Skip MapPainterCairoPattern test, libosmscout-map-cairo is missing.")
endif()

#---- SymbolRendererCairoTest
if(${OSMSCOUT_BUILD_MAP_CAIRO} AND TARGET OSMScout::Map AND TARGET OSMScout::MapCairo)
  osmscout_test_project(NAME SymbolRendererCairoTest SOURCES src/SymbolRendererCairoTest.cpp TARGET OSMScout::Map OSMScout::MapCairo Catch2::Catch2WithMain)
else()
  message("Skip SymbolRendererCairo test, libosmscout-map-cairo is missing.")
endif()

