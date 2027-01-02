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
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <osmscout/TypeConfig.h>
#include <osmscout/Way.h>
#include <osmscout/routing/RouteNode.h>
#include <osmscout/routing/RoutingProfile.h>
#include <osmscout/util/Distance.h>

#include "routing_profile_speed.h"

namespace {

  osmscout::TypeInfoRef MakeWayType(const osmscout::TypeConfigRef& typeConfig,
                                    const std::string& name,
                                    bool foot,
                                    bool bicycle,
                                    bool car)
  {
    auto type=std::make_shared<osmscout::TypeInfo>(name);
    type->CanBeWay(true);
    type->CanRouteFoot(foot);
    type->CanRouteBicycle(bicycle);
    type->CanRouteCar(car);
    typeConfig->RegisterType(type);
    return type;
  }

  struct SpeedTestTypes
  {
    osmscout::TypeConfigRef typeConfig;
    std::vector<osmscout::TypeInfoRef> bicycleRoutable;
    std::vector<osmscout::TypeInfoRef> footRoutable;
    std::vector<osmscout::TypeInfoRef> nonBicycleWayTypes;
    std::vector<osmscout::TypeInfoRef> nonFootWayTypes;
    std::vector<osmscout::TypeInfoRef> carRoutable;
    std::map<std::string,double> carSpeedMap;
  };

  SpeedTestTypes MakeSpeedTestTypes()
  {
    SpeedTestTypes types;
    types.typeConfig=std::make_shared<osmscout::TypeConfig>();

    // Way types with different routing flags: a per-type speed table creeping into either
    // parametrisation would show as a speed that differs from the flat one for at least one of
    // them.
    auto sharedPath=MakeWayType(types.typeConfig,"test_shared_path",true,true,false);
    auto cycleway=MakeWayType(types.typeConfig,"test_cycleway",false,true,false);
    auto road=MakeWayType(types.typeConfig,"test_road",true,true,true);
    auto footway=MakeWayType(types.typeConfig,"test_footway",true,false,false);
    auto motorway=MakeWayType(types.typeConfig,"test_motorway",false,false,true);
    auto ignored=MakeWayType(types.typeConfig,"test_ignored_bicycle",true,true,false);
    ignored->SetIgnore(true);

    types.bicycleRoutable={sharedPath,cycleway,road};
    types.footRoutable={sharedPath,road,footway};
    types.nonBicycleWayTypes={footway,motorway};
    types.nonFootWayTypes={cycleway,motorway};
    types.carRoutable={road,motorway};
    types.carSpeedMap={{"test_road",50.0},{"test_motorway",110.0}};

    return types;
  }

  // Hours the profile prices [type] over 10 km with, read back from the cost the router actually
  // minimises: GetVehicleMaxSpeed() is only the ceiling, not the per-type table.
  double CostHoursFor(const osmscout::FastestPathRoutingProfile& profile,
                      const osmscout::TypeInfoRef& type)
  {
    osmscout::Way way;
    way.SetType(type);
    return profile.GetCosts(way, osmscout::Distance::Of<osmscout::Kilometer>(10.0));
  }

  // Hours the profile prices one 1 km path through a route node at [type]'s table speed with: the
  // per-way cost accessor applies the vehicle ceiling separately from GetCosts(Distance) and
  // GetTime(Way).
  double NodeCostHoursFor(const osmscout::FastestPathRoutingProfile& profile,
                          const osmscout::TypeInfoRef& type)
  {
    osmscout::RouteNode node;
    node.objects.resize(1);
    node.objects[0].objectVariantIndex=0;
    node.paths.resize(1);
    node.paths[0].distance=osmscout::Distance::Of<osmscout::Kilometer>(1.0);
    node.paths[0].objectIndex=0;
    node.paths[0].flags=osmscout::RouteNode::usableByCar;

    std::vector<osmscout::ObjectVariantData> variants{
      osmscout::ObjectVariantData{type,
                                  0,
                                  static_cast<uint8_t>(osmscout::SolidGrade),
                                  false}};

    return profile.GetCosts(node, variants, 0, 0);
  }

}

TEST_CASE("Zero requests the vehicle's built-in speed")
{
  // 0 is the documented "use the routing engine's built-in profile" request, not a speed.
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(0.0, 120.0)==120.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(0.0, 30.0)==30.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(0.0, 10.0)==10.0);
}

TEST_CASE("A negative speed selects the built-in default")
{
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(-1.0, 120.0)==120.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(-300.0, 30.0)==30.0);
}

TEST_CASE("A non-finite speed selects the built-in default")
{
  // A NaN or an infinity is not a speed; neither can parametrize a profile.
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(std::numeric_limits<double>::quiet_NaN(), 120.0)==120.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(std::numeric_limits<double>::infinity(), 30.0)==30.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(-std::numeric_limits<double>::infinity(), 10.0)==10.0);
}

TEST_CASE("A speed just below 1 km/h selects the built-in default")
{
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(0.999, 120.0)==120.0);
}

TEST_CASE("A speed just above 300 km/h selects the built-in default")
{
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(300.001, 120.0)==120.0);
}

TEST_CASE("The band bounds 1 and 300 km/h are usable speeds")
{
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(1.0, 120.0)==1.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(300.0, 120.0)==300.0);
}

TEST_CASE("A usable speed is used as it was requested")
{
  // A lorry-limited car: the ceiling is the requested speed, not the built-in default.
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(90.0, 120.0)==90.0);
  // A slow cargo bike and a hiker: the flat speed of the vehicle's profile.
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(20.0, 30.0)==20.0);
  REQUIRE(naviveylin::ResolveProfileMaxSpeedKmh(4.0, 10.0)==4.0);
}

TEST_CASE("The avoid-unpaved grade table is the published 1.0/0.85/0.6/0.3/0.1")
{
  REQUIRE(naviveylin::kAvoidUnpavedGradeFactor[0]==1.0);
  REQUIRE(naviveylin::kAvoidUnpavedGradeFactor[1]==0.85);
  REQUIRE(naviveylin::kAvoidUnpavedGradeFactor[2]==0.6);
  REQUIRE(naviveylin::kAvoidUnpavedGradeFactor[3]==0.3);
  REQUIRE(naviveylin::kAvoidUnpavedGradeFactor[4]==0.1);
}

TEST_CASE("A degraded type keeps its base speed at grade 1")
{
  // highway_unclassified at 50 km/h: the solid grade keeps the whole type speed, so a profile with
  // avoidUnpaved prices grade 1 exactly like one without the flag.
  const auto speeds=naviveylin::AvoidUnpavedGradeSpeedsKmh(50.0);
  REQUIRE(speeds[0]==50.0);
}

TEST_CASE("The grade speeds of a type fall strictly from grade 1 to grade 5")
{
  // 50 km/h: 50, 42.5, 30, 15, 5 — every step is slower, so a kilometre of it costs more.
  const auto speeds=naviveylin::AvoidUnpavedGradeSpeedsKmh(50.0);
  REQUIRE(speeds[0] > speeds[1]);
  REQUIRE(speeds[1] > speeds[2]);
  REQUIRE(speeds[2] > speeds[3]);
  REQUIRE(speeds[3] > speeds[4]);
}

TEST_CASE("A degraded road keeps a floor speed instead of becoming unusable")
{
  // A 2 km/h type is below the floor on every grade, so each grade keeps the floor.
  const auto slow=naviveylin::AvoidUnpavedGradeSpeedsKmh(2.0);
  for (const auto& speed : slow) {
    REQUIRE(speed==naviveylin::kAvoidUnpavedMinSpeedKmh);
  }

  // 10 km/h: grade 5 would be 1 km/h, which the floor lifts to 3.
  const auto speeds=naviveylin::AvoidUnpavedGradeSpeedsKmh(10.0);
  REQUIRE(speeds[4]==naviveylin::kAvoidUnpavedMinSpeedKmh);
  REQUIRE(speeds[4] > 0.0);
}

TEST_CASE("The bicycle maximum speed is the flat speed of every bicycle-routable way type")
{
  // routing-max-speed scenario "The bicycle value is the flat speed": every bicycle-routable
  // way type is travelled at 20 km/h, regardless of its type.
  const auto types=MakeSpeedTestTypes();
  osmscout::FastestPathRoutingProfile profile(types.typeConfig);

  profile.ParametrizeForBicycle(*types.typeConfig, 20.0);

  REQUIRE(profile.GetVehicleMaxSpeed()==20.0);

  for (const auto& type : types.bicycleRoutable) {
    REQUIRE(10.0/CostHoursFor(profile, type)==Catch::Approx(20.0));
  }

  for (const auto& type : types.nonBicycleWayTypes) {
    osmscout::Way way;
    way.SetType(type);
    REQUIRE_FALSE(profile.CanUse(way));
  }
}

TEST_CASE("The pedestrian maximum speed is the flat speed of every foot-routable way type")
{
  // The pedestrian half of the same vehicle semantics: the configured value is the flat travel
  // speed applied to every routable way type.
  const auto types=MakeSpeedTestTypes();
  osmscout::FastestPathRoutingProfile profile(types.typeConfig);

  profile.ParametrizeForFoot(*types.typeConfig, 4.0);

  REQUIRE(profile.GetVehicleMaxSpeed()==4.0);

  for (const auto& type : types.footRoutable) {
    REQUIRE(10.0/CostHoursFor(profile, type)==Catch::Approx(4.0));
  }

  for (const auto& type : types.nonFootWayTypes) {
    osmscout::Way way;
    way.SetType(type);
    REQUIRE_FALSE(profile.CanUse(way));
  }
}

TEST_CASE("A car maximum speed below a faster road type caps its travel speed")
{
  // routing-max-speed scenario "A car value below a road type's speed caps it": the car value is a
  // ceiling, so the 110 km/h motorway is travelled at 90 km/h while a slower type keeps its table
  // speed.
  const auto types=MakeSpeedTestTypes();
  osmscout::FastestPathRoutingProfile profile(types.typeConfig);

  REQUIRE(profile.ParametrizeForCar(*types.typeConfig, types.carSpeedMap, 90.0));
  REQUIRE(profile.GetVehicleMaxSpeed()==90.0);

  const auto& road=types.carRoutable[0];
  const auto& motorway=types.carRoutable[1];

  REQUIRE(1.0/profile.GetCosts(osmscout::Distance::Of<osmscout::Kilometer>(1.0))==Catch::Approx(90.0));
  REQUIRE(10.0/CostHoursFor(profile, motorway)==Catch::Approx(90.0));
  REQUIRE(1.0/NodeCostHoursFor(profile, motorway)==Catch::Approx(90.0));
  REQUIRE(10.0/CostHoursFor(profile, road)==Catch::Approx(50.0));
}

TEST_CASE("A car maximum speed above the fastest road type leaves the table speed unchanged")
{
  // routing-max-speed scenario "A car value above the fastest road type has no effect": the ceiling
  // stays above every table speed, so the 110 km/h motorway is priced at 110 exactly as under a
  // ceiling above the whole table.
  const auto types=MakeSpeedTestTypes();

  osmscout::FastestPathRoutingProfile capped(types.typeConfig);
  REQUIRE(capped.ParametrizeForCar(*types.typeConfig, types.carSpeedMap, 120.0));
  osmscout::FastestPathRoutingProfile uncapped(types.typeConfig);
  REQUIRE(uncapped.ParametrizeForCar(*types.typeConfig, types.carSpeedMap, 300.0));

  REQUIRE(capped.GetVehicleMaxSpeed()==120.0);
  REQUIRE(uncapped.GetVehicleMaxSpeed()==300.0);

  const auto& motorway=types.carRoutable[1];

  REQUIRE(1.0/capped.GetCosts(osmscout::Distance::Of<osmscout::Kilometer>(1.0))==Catch::Approx(110.0));
  REQUIRE(capped.GetCosts(osmscout::Distance::Of<osmscout::Kilometer>(1.0))==
          Catch::Approx(uncapped.GetCosts(osmscout::Distance::Of<osmscout::Kilometer>(1.0))));
  REQUIRE(10.0/CostHoursFor(capped, motorway)==Catch::Approx(110.0));
  REQUIRE(CostHoursFor(capped, motorway)==Catch::Approx(CostHoursFor(uncapped, motorway)));
  REQUIRE(1.0/NodeCostHoursFor(capped, motorway)==Catch::Approx(110.0));
  REQUIRE(NodeCostHoursFor(capped, motorway)==Catch::Approx(NodeCostHoursFor(uncapped, motorway)));
}
