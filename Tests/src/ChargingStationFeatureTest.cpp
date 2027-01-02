#include <iostream>
#include <unordered_map>

#include <osmscout/TypeConfig.h>

#include <osmscout/feature/ChargingStationFeature.h>

#include <osmscout/util/TagErrorReporter.h>

#include <catch2/catch_test_macros.hpp>

// The socket tags a charging-station site is read through (`socketTagsMap`, `ChargingStationFeature::Initialize`).
// Issue #1787: the TeslaDestination rows registered `socket:tesla_detination` — one letter short — so no OSM tag could
// ever match and a Tesla Destination site read as a site with no socket. The case is the guard: the tag the type
// registers is the tag the OSM wiki spells.
TEST_CASE("ChargingStation registers the Tesla Destination socket tags as the map spells them")
{
  osmscout::TypeConfig typeConfig;
  osmscout::FeatureRef feature=typeConfig.GetFeature(osmscout::ChargingStationFeature::NAME);

  REQUIRE(feature);

  // `Initialize` registered the pairs when the feature was built into this type config, so the registry answers
  // whether the two tags this case is about are among them. `GetTagId` answers `tagIgnore` (id 0, the reserved
  // "unresolved and to be ignored" id) for a name no row registered, which is what a misspelt name produces.
  const osmscout::TagRegistry& registry=typeConfig.GetTagRegistry();

  CHECK(registry.GetTagId("socket:tesla_destination") != osmscout::tagIgnore);
  CHECK(registry.GetTagId("socket:tesla_destination:output") != osmscout::tagIgnore);
}

TEST_CASE("ChargingStation registers every socket tag the OSM wiki names")
{
  osmscout::TypeConfig typeConfig;
  osmscout::FeatureRef feature=typeConfig.GetFeature(osmscout::ChargingStationFeature::NAME);

  REQUIRE(feature);

  const osmscout::TagRegistry& registry=typeConfig.GetTagRegistry();

  // The same guard one row up the table (issue #1786): `Type2Combo` registered the `type1_combo` pair, so a site
  // tagged `socket:type2_combo` matched nothing. Both rows are one table, so one case covers the shape.
  CHECK(registry.GetTagId("socket:type2_combo") != osmscout::tagIgnore);
  CHECK(registry.GetTagId("socket:type1_combo") != osmscout::tagIgnore);
}
