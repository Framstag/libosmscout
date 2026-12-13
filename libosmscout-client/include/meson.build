# Public headers include <nlohmann/json_fwd.hpp>. Everything that uses the
# client include directory gets the vendored copy when there is no system one.
if jsonVendored
  osmscoutclientIncDir = include_directories('.', '../../dependencies/nlohmann_json')
else
  osmscoutclientIncDir = include_directories('.')
endif

osmscoutclientHeader = [
            'osmscoutclient/AdminRegionInfo.h',
            'osmscoutclient/AvailableMapEntry.h',
            'osmscoutclient/ClientImportExport.h',
            'osmscoutclient/DBInstance.h',
            'osmscoutclient/DBJob.h',
            'osmscoutclient/DBThread.h',
            'osmscoutclient/HttpClient.h',
            'osmscoutclient/LocationInfo.h',
            'osmscoutclient/MapDirectory.h',
            'osmscoutclient/MapDownloadService.h',
            'osmscoutclient/MapManager.h',
            'osmscoutclient/MapProvider.h',
            'osmscoutclient/OnlineTileProvider.h',
            'osmscoutclient/POILookupModule.h',
            'osmscoutclient/routing/RouteStep.h',
            'osmscoutclient/routing/RouteStepBuilder.h',
            'osmscoutclient/routing/RouteStepCollector.h',
            'osmscoutclient/Settings.h',
            'osmscoutclient/VoiceProvider.h'
          ]

if meson.version().version_compare('>=0.63.0')
    install_headers(osmscoutclientHeader,
                    preserve_path: true)
else
    install_headers(osmscoutclientHeader)
endif
