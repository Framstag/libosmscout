/*
  This source is part of the libosmscout library
  Copyright (C) 2026  Tim Teulings

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307  USA
*/

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <osmscout/TypeConfig.h>
#include <osmscout/projection/MercatorProjection.h>
#include <osmscoutmap/PatternLookup.h>
#include <osmscoutmap/StyleConfig.h>

namespace {

  std::string GetEnv(const char* name,
                     const std::string& fallback)
  {
    const char * value=std::getenv(name);

    return value!=nullptr ? std::string(value) : fallback;
  }

  osmscout::TypeConfigRef LoadTypeConfig()
  {
    std::filesystem::path ost=std::filesystem::path(GetEnv("TESTS_TOP_DIR","..")) / ".." / "stylesheets" / "map.ost";

    auto                  typeConfig=std::make_shared<osmscout::TypeConfig>();

    if (!typeConfig->LoadFromOSTFile(ost.string())) {
      FAIL("Cannot load type config file '" << ost.string() << "'");
    }

    return typeConfig;
  }
}

TEST_CASE("StyleConfig enumerates symbols of a stylesheet", "[StyleConfig]")
{
  std::filesystem::path oss=std::filesystem::path(GetEnv("TESTS_TOP_DIR",
                                                         "..")) / ".." / "stylesheets" / "motorways.oss";

  osmscout::StyleConfig styleConfig(LoadTypeConfig());

  REQUIRE(styleConfig.Load(oss.string()));

  std::vector<std::string> names=styleConfig.GetSymbolNames();

  REQUIRE(names.size()==3);
  REQUIRE(names==std::vector<std::string>({"highway_services",
                                           "place_city",
                                           "place_town"}));
}

TEST_CASE("StyleConfig returns empty symbol list for stylesheet without symbols", "[StyleConfig]")
{
  std::filesystem::path tmp=std::filesystem::path(GetEnv("TESTS_TMP_DIR",
                                                         std::filesystem::temp_directory_path().string()));
  std::filesystem::path oss=tmp / "StyleConfigSymbolsEmpty.oss";

  {
    std::ofstream file(oss);

    file << "OSS" << std::endl;
    file << "END" << std::endl;
  }

  osmscout::StyleConfig styleConfig(LoadTypeConfig());

  REQUIRE(styleConfig.Load(oss.string()));
  REQUIRE(styleConfig.GetSymbolNames().empty());
}

TEST_CASE("StyleConfig reads the reference of the centering of icons and texts", "[StyleConfig]")
{
  std::filesystem::path tmp=std::filesystem::path(GetEnv("TESTS_TMP_DIR",
                                                         std::filesystem::temp_directory_path().string()));
  std::filesystem::path oss=tmp / "StyleConfigRefCenter.oss";

  {
    std::ofstream file(oss);

    file << "OSS" << std::endl;
    file << "  STYLE" << std::endl;
    file << "    [TYPE place_city] {" << std::endl;
    file << "      NODE.TEXT { label: Name.name; position: 1; }" << std::endl;
    file << "      NODE.ICON { name: city; position: 2; refCenter: true; }" << std::endl;
    file << "    }" << std::endl;
    file << "    [TYPE place_town] {" << std::endl;
    file << "      NODE.ICON { name: town; position: 1; }" << std::endl;
    file << "      NODE.TEXT { label: Name.name; position: 2; refCenter: true; }" << std::endl;
    file << "    }" << std::endl;
    file << "END" << std::endl;
  }

  auto                  typeConfig=LoadTypeConfig();
  osmscout::StyleConfig styleConfig(typeConfig);

  REQUIRE(styleConfig.Load(oss.string()));

  osmscout::MercatorProjection projection;

  REQUIRE(projection.Set(osmscout::GeoCoord(40.4,49.9),
                         osmscout::Magnification(osmscout::Magnification::magCity),
                         96,
                         400,
                         400));

  for (bool isIconReference : {true, false}) {
    osmscout::FeatureValueBuffer buffer;

    buffer.SetType(typeConfig->GetTypeInfo(isIconReference ? "place_city" : "place_town"));

    auto                                iconStyle=styleConfig.GetNodeIconStyle(buffer,projection);
    std::vector<osmscout::TextStyleRef> textStyles;

    styleConfig.GetNodeTextStyles(buffer,projection,textStyles);

    REQUIRE(iconStyle);
    REQUIRE(textStyles.size()==1);
    REQUIRE(iconStyle->IsRefCenter()==isIconReference);
    REQUIRE(textStyles.front()->IsRefCenter()==!isIconReference);
  }
}

TEST_CASE("StyleConfig enumerates patterns of a stylesheet", "[StyleConfig]")
{
  std::filesystem::path tmp=std::filesystem::path(GetEnv("TESTS_TMP_DIR",
                                                         std::filesystem::temp_directory_path().string()));
  std::filesystem::path oss=tmp / "StyleConfigPatterns.oss";

  {
    std::ofstream file(oss);

    file << "OSS" << std::endl;
    file << "  STYLE" << std::endl;
    file << "    [MAG close-] {" << std::endl;
    file << "      [TYPE landuse_cemetery] AREA { color: #dce8c8; pattern: \"landuse_cemetery\"; patternMinMag: detail; }" << std::endl;
    file << "      [TYPE leisure_garden] AREA { color: #aed1a0; pattern: \"leisure_garden\"; patternMinMag: cityOver; }" << std::endl;
    file << "    }" << std::endl;
    file << "END" << std::endl;
  }

  osmscout::StyleConfig styleConfig(LoadTypeConfig());

  REQUIRE(styleConfig.Load(oss.string()));

  std::vector<std::string> names=styleConfig.GetPatternNames();

  REQUIRE(names.size()==2);
  REQUIRE(names==std::vector<std::string>({"landuse_cemetery",
                                           "leisure_garden"}));
}

TEST_CASE("StyleConfig returns empty pattern list for stylesheet without patterns", "[StyleConfig]")
{
  std::filesystem::path tmp=std::filesystem::path(GetEnv("TESTS_TMP_DIR",
                                                         std::filesystem::temp_directory_path().string()));
  std::filesystem::path oss=tmp / "StyleConfigPatternsEmpty.oss";

  {
    std::ofstream file(oss);

    file << "OSS" << std::endl;
    file << "END" << std::endl;
  }

  osmscout::StyleConfig styleConfig(LoadTypeConfig());

  REQUIRE(styleConfig.Load(oss.string()));
  REQUIRE(styleConfig.GetPatternNames().empty());
}

TEST_CASE("Shipped stylesheets resolve every pattern reference to a shipped image", "[StyleConfig]")
{
  std::filesystem::path styleDir=std::filesystem::path(GetEnv("TESTS_TOP_DIR",
                                                             "..")) / ".." / "stylesheets";
  std::filesystem::path imageDir=std::filesystem::path(GetEnv("TESTS_TOP_DIR",
                                                             "..")) / ".." / "libosmscout" / "data" / "icons" / "14x14" / "standard";

  REQUIRE(std::filesystem::is_directory(styleDir));
  REQUIRE(std::filesystem::is_directory(imageDir));

  // The set of stylesheets that ship with the library, so a new one is covered as well
  std::vector<std::string> stylesheets;

  for (const auto& entry : std::filesystem::directory_iterator(styleDir)) {
    if (entry.is_regular_file() &&
        entry.path().extension()==".oss") {
      stylesheets.push_back(entry.path().filename().string());
    }
  }

  REQUIRE(!stylesheets.empty());

  std::sort(stylesheets.begin(),
            stylesheets.end());

  std::vector<std::string> unresolved;
  size_t                   patternCount=0;

  for (const auto& name : stylesheets) {
    osmscout::StyleConfig styleConfig(LoadTypeConfig());

    INFO("stylesheet " << name);

    REQUIRE(styleConfig.Load((styleDir / name).string()));

    for (const auto& patternName : styleConfig.GetPatternNames()) {
      std::string filename;

      patternCount++;

      if (osmscout::PatternLookup::Resolve({imageDir.string()},
                                           patternName,
                                           ".png",
                                           filename)!=osmscout::PatternLookup::Status::Found) {
        unresolved.push_back(name + ": " + patternName);
      }
    }
  }

  // The check has to see patterns, else it would pass vacuously
  REQUIRE(patternCount>0);

  std::string unresolvedList;

  for (const auto& entry : unresolved) {
    unresolvedList+=entry + "; ";
  }

  INFO("unresolved pattern references: " << unresolvedList);
  INFO("patterns checked: " << patternCount);

  REQUIRE(unresolved.empty());
}
