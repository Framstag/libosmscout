/*
  WaypointRouting - tests routing through intermediate waypoints

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <osmscout/db/Database.h>
#include <osmscout/navigation/Agents.h>
#include <osmscout/navigation/PositionAgent.h>
#include <osmscout/navigation/RouteStateAgent.h>
#include <osmscout/routing/MultiDBRoutingService.h>
#include <osmscout/routing/RoutePostprocessor.h>

namespace {

std::filesystem::path TestDataDir()
{
  const char *topDir = std::getenv("TESTS_TOP_DIR");

  REQUIRE(topDir != nullptr);

  return std::filesystem::path(topDir) / "data" / "testregion";
}

void GetCarSpeedTable(std::map<std::string, double>& map)
{
  map["highway_motorway"] = 110.0;
  map["highway_motorway_trunk"] = 100.0;
  map["highway_motorway_primary"] = 70.0;
  map["highway_motorway_link"] = 60.0;
  map["highway_motorway_junction"] = 60.0;
  map["highway_trunk"] = 100.0;
  map["highway_trunk_link"] = 60.0;
  map["highway_primary"] = 70.0;
  map["highway_primary_link"] = 60.0;
  map["highway_secondary"] = 60.0;
  map["highway_secondary_link"] = 50.0;
  map["highway_tertiary"] = 55.0;
  map["highway_tertiary_link"] = 55.0;
  map["highway_unclassified"] = 50.0;
  map["highway_road"] = 50.0;
  map["highway_residential"] = 20.0;
  map["highway_roundabout"] = 40.0;
  map["highway_living_street"] = 10.0;
  map["highway_service"] = 30.0;
}

struct Fixture
{
  osmscout::DatabaseRef                database;
  osmscout::MultiDBRoutingServiceRef   router;
  osmscout::RoutePosition              start;
  osmscout::RoutePosition              target;
};

Fixture MakeFixture()
{
  Fixture fixture;

  osmscout::DatabaseParameter databaseParameter;
  fixture.database = std::make_shared<osmscout::Database>(databaseParameter);

  REQUIRE(fixture.database->Open(TestDataDir().string()));

  osmscout::RouterParameter routerParameter;
  fixture.router = std::make_shared<osmscout::MultiDBRoutingService>(
    routerParameter,
    std::vector<osmscout::DatabaseRef>{fixture.database});

  osmscout::MultiDBRoutingService::RoutingProfileBuilder profileBuilder =
    [](const osmscout::DatabaseRef& database) {
      auto profile = std::make_shared<osmscout::FastestPathRoutingProfile>(
        database->GetTypeConfig());
      std::map<std::string, double> speedMap;
      GetCarSpeedTable(speedMap);
      profile->ParametrizeForCar(*database->GetTypeConfig(), speedMap, 160.0);
      return profile;
    };

  REQUIRE(fixture.router->Open(profileBuilder));

  auto startResult = fixture.router->GetClosestRoutableNode(
    osmscout::GeoCoord(50.412, 14.534));
  REQUIRE(startResult.IsValid());

  auto targetResult = fixture.router->GetClosestRoutableNode(
    osmscout::GeoCoord(50.424, 14.6013));
  REQUIRE(targetResult.IsValid());

  fixture.start = startResult.GetRoutePosition();
  fixture.target = targetResult.GetRoutePosition();

  return fixture;
}

/**
 * Postprocess only what is needed to give the description nodes their
 * location and distance from the route start.
 */
void SetNodeLocations(osmscout::MultiDBRoutingService& router,
                      osmscout::RouteDescription& description)
{
  std::list<osmscout::RoutePostprocessor::PostprocessorRef> postprocessors;
  postprocessors.push_back(
    std::make_shared<osmscout::RoutePostprocessor::DistanceAndTimePostprocessor>());

  REQUIRE(router.PostProcessRouteDescription(description, postprocessors));
}

size_t SumOfSections(const osmscout::RoutingResult& result)
{
  size_t sum = 0;

  for (int length : result.GetSectionLenghts()) {
    sum += static_cast<size_t>(length);
  }

  return sum;
}

/**
 * An interior node of the direct route, expressed as a routing position.
 * The final node has no path object, so the second-to-last is the last
 * usable interior node.
 */
osmscout::RoutePosition MidwayPosition(osmscout::MultiDBRoutingService& router,
                                       const osmscout::RoutingResult& direct)
{
  auto descriptionResult = router.TransformRouteDataToRouteDescription(
    direct.GetRoute());

  REQUIRE(descriptionResult.Success());
  REQUIRE(descriptionResult.GetDescription());

  SetNodeLocations(router, *descriptionResult.GetDescription());

  auto& nodes = descriptionResult.GetDescription()->Nodes();

  REQUIRE(nodes.size() > 4);

  auto node = nodes.begin();
  std::advance(node, nodes.size() / 2);

  REQUIRE(node != nodes.end());
  REQUIRE(node->HasPathObject());
  REQUIRE(node->GetLocation().IsValid());

  return osmscout::RoutePosition(node->GetPathObject(),
                                 node->GetCurrentNodeIndex(),
                                 node->GetDatabaseId());
}

} // namespace

TEST_CASE("A route through an intermediate position records two sections")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto direct = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);
  REQUIRE(direct.Success());
  REQUIRE(direct.GetSectionLenghts().empty());

  osmscout::RoutePosition via = MidwayPosition(*fixture.router, direct);

  std::vector<osmscout::RoutePosition> positions{fixture.start, via, fixture.target};

  auto result = fixture.router->CalculateRoute(positions, std::nullopt, parameter);

  REQUIRE(result.Success());
  REQUIRE(result.GetSectionLenghts().size() == 2);
  REQUIRE(SumOfSections(result) == result.GetRoute().Entries().size());

  auto description = fixture.router->TransformRouteDataToRouteDescription(
    result.GetRoute());
  REQUIRE(description.Success());
  REQUIRE(description.GetDescription());

  SetNodeLocations(*fixture.router, *description.GetDescription());

  auto& nodes = description.GetDescription()->Nodes();
  REQUIRE(nodes.size() == result.GetRoute().Entries().size());

  auto viaNode = nodes.begin();
  std::advance(viaNode, result.GetSectionLenghts()[0]);
  REQUIRE(viaNode != nodes.end());

  auto descriptionResult = fixture.router->TransformRouteDataToRouteDescription(
    direct.GetRoute());
  REQUIRE(descriptionResult.Success());
  SetNodeLocations(*fixture.router, *descriptionResult.GetDescription());

  auto directNode = descriptionResult.GetDescription()->Nodes().begin();
  std::advance(directNode, descriptionResult.GetDescription()->Nodes().size() / 2);
  REQUIRE(directNode->GetLocation().IsValid());

  REQUIRE(osmscout::GetEllipsoidalDistance(viaNode->GetLocation(),
                                           directNode->GetLocation()) <
          osmscout::Meters(50));
}

TEST_CASE("A route through two intermediate positions keeps their order")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto direct = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);
  REQUIRE(direct.Success());

  auto descriptionResult = fixture.router->TransformRouteDataToRouteDescription(
    direct.GetRoute());
  REQUIRE(descriptionResult.Success());
  REQUIRE(descriptionResult.GetDescription());
  SetNodeLocations(*fixture.router, *descriptionResult.GetDescription());

  auto& nodes = descriptionResult.GetDescription()->Nodes();
  REQUIRE(nodes.size() > 6);

  auto firstNode = nodes.begin();
  std::advance(firstNode, nodes.size() / 3);
  auto secondNode = nodes.begin();
  std::advance(secondNode, 2 * nodes.size() / 3);

  REQUIRE(firstNode->HasPathObject());
  REQUIRE(secondNode->HasPathObject());

  osmscout::RoutePosition firstVia(firstNode->GetPathObject(),
                                   firstNode->GetCurrentNodeIndex(),
                                   firstNode->GetDatabaseId());
  osmscout::RoutePosition secondVia(secondNode->GetPathObject(),
                                    secondNode->GetCurrentNodeIndex(),
                                    secondNode->GetDatabaseId());

  std::vector<osmscout::RoutePosition> positions{fixture.start,
                                                 firstVia,
                                                 secondVia,
                                                 fixture.target};

  auto result = fixture.router->CalculateRoute(positions, std::nullopt, parameter);

  REQUIRE(result.Success());
  REQUIRE(result.GetSectionLenghts().size() == 3);
  REQUIRE(SumOfSections(result) == result.GetRoute().Entries().size());

  auto multiDescription = fixture.router->TransformRouteDataToRouteDescription(
    result.GetRoute());
  REQUIRE(multiDescription.Success());
  REQUIRE(multiDescription.GetDescription());
  SetNodeLocations(*fixture.router, *multiDescription.GetDescription());

  auto& multiNodes = multiDescription.GetDescription()->Nodes();

  auto firstViaNode = multiNodes.begin();
  std::advance(firstViaNode, result.GetSectionLenghts()[0]);
  REQUIRE(firstViaNode != multiNodes.end());
  REQUIRE(osmscout::GetEllipsoidalDistance(firstViaNode->GetLocation(),
                                           firstNode->GetLocation()) <
          osmscout::Meters(50));

  auto secondViaNode = multiNodes.begin();
  std::advance(secondViaNode,
               result.GetSectionLenghts()[0] + result.GetSectionLenghts()[1]);
  REQUIRE(secondViaNode != multiNodes.end());
  REQUIRE(osmscout::GetEllipsoidalDistance(secondViaNode->GetLocation(),
                                           secondNode->GetLocation()) <
          osmscout::Meters(50));
}

TEST_CASE("Consecutive duplicate positions are collapsed before routing")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto direct = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);
  REQUIRE(direct.Success());

  osmscout::RoutePosition via = MidwayPosition(*fixture.router, direct);

  std::vector<osmscout::RoutePosition> positions{fixture.start,
                                                 fixture.start,
                                                 via,
                                                 via,
                                                 fixture.target};

  auto result = fixture.router->CalculateRoute(positions, std::nullopt, parameter);

  REQUIRE(result.Success());
  // Three effective positions: start, one waypoint and target.
  REQUIRE(result.GetSectionLenghts().size() == 2);
  REQUIRE(SumOfSections(result) == result.GetRoute().Entries().size());
}

TEST_CASE("The GeoCoord multi-via overload resolves intermediate points")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto direct = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);
  REQUIRE(direct.Success());

  auto descriptionResult = fixture.router->TransformRouteDataToRouteDescription(
    direct.GetRoute());
  REQUIRE(descriptionResult.Success());
  REQUIRE(descriptionResult.GetDescription());

  SetNodeLocations(*fixture.router, *descriptionResult.GetDescription());

  auto& nodes = descriptionResult.GetDescription()->Nodes();
  auto viaNode = nodes.begin();
  std::advance(viaNode, nodes.size() / 2);
  REQUIRE(viaNode != nodes.end());
  REQUIRE(viaNode->GetLocation().IsValid());

  std::vector<osmscout::GeoCoord> coords{
    osmscout::GeoCoord(50.412, 14.534),
    viaNode->GetLocation(),
    osmscout::GeoCoord(50.424, 14.6013)
  };

  auto result = fixture.router->CalculateRoute(coords,
                                               osmscout::Kilometers(1),
                                               parameter);

  REQUIRE(result.Success());
  REQUIRE(result.GetSectionLenghts().size() == 2);
  REQUIRE(SumOfSections(result) == result.GetRoute().Entries().size());
}

TEST_CASE("An unresolvable waypoint is reported as NoViaNode")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  std::vector<osmscout::GeoCoord> coords{
    osmscout::GeoCoord(50.412, 14.534),
    osmscout::GeoCoord(0.0, 0.0),
    osmscout::GeoCoord(50.424, 14.6013)
  };

  auto result = fixture.router->CalculateRoute(coords,
                                               osmscout::Kilometers(1),
                                               parameter);

  REQUIRE_FALSE(result.Success());
  REQUIRE(result.GetError() == osmscout::RoutingError::NoViaNode);
}

TEST_CASE("A direct route carries no section lengths")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto result = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);

  REQUIRE(result.Success());
  REQUIRE(result.GetSectionLenghts().empty());
}

TEST_CASE("A multi-leg description drives the waypoint navigation state")
{
  Fixture fixture = MakeFixture();

  osmscout::RoutingParameter parameter;

  auto direct = fixture.router->CalculateRoute(fixture.start,
                                               fixture.target,
                                               std::nullopt,
                                               parameter);
  REQUIRE(direct.Success());

  auto result = fixture.router->CalculateRoute(
    std::vector<osmscout::RoutePosition>{fixture.start,
                                         MidwayPosition(*fixture.router, direct),
                                         fixture.target},
    std::nullopt,
    parameter);
  REQUIRE(result.Success());
  REQUIRE(result.GetSectionLenghts().size() == 2);

  auto descriptionResult = fixture.router->TransformRouteDataToRouteDescription(
    result.GetRoute());
  REQUIRE(descriptionResult.Success());
  REQUIRE(descriptionResult.GetDescription());

  std::list<osmscout::RoutePostprocessor::PostprocessorRef> postprocessors;
  postprocessors.push_back(
    std::make_shared<osmscout::RoutePostprocessor::DistanceAndTimePostprocessor>());
  postprocessors.push_back(
    std::make_shared<osmscout::RoutePostprocessor::SectionsPostprocessor>(
      result.GetSectionLenghts()));

  REQUIRE(fixture.router->PostProcessRouteDescription(*descriptionResult.GetDescription(),
                                                      postprocessors));

  osmscout::RouteDescriptionRef route = descriptionResult.GetDescription();

  size_t waypointMarkers = 0;
  for (const auto& node : route->Nodes()) {
    if (auto via = node.GetDescription<osmscout::RouteDescription::ViaDescription>();
        via && via->GetSectionNumber() >= 2) {
      waypointMarkers++;
    }
  }
  REQUIRE(waypointMarkers == 1);

  const osmscout::Timestamp t0(std::chrono::seconds(40000));

  osmscout::RouteStateAgent agent;
  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0,
                                                               route,
                                                               osmscout::vehicleCar));

  auto viaNode = route->Nodes().begin();
  std::advance(viaNode, result.GetSectionLenghts()[0]);
  REQUIRE(viaNode != route->Nodes().end());

  osmscout::PositionAgent::Position position;
  position.state = osmscout::PositionAgent::PositionState::OnRoute;
  position.coord = viaNode->GetLocation();
  position.routeNode = viaNode;
  position.abscissa = 0.0;

  auto messages = agent.Process(std::make_shared<osmscout::PositionAgent::PositionMessage>(
    t0 + std::chrono::seconds(1),
    route,
    position));

  size_t reachedStops = 0;
  for (const auto& message : messages) {
    auto reached = dynamic_cast<osmscout::WaypointReachedMessage*>(message.get());
    if (reached != nullptr) {
      reachedStops++;
      REQUIRE(reached->index == 0);
      REQUIRE(reached->coord == viaNode->GetLocation());
    }
  }
  REQUIRE(reachedStops == 1);

  // At the end of the route the destination is reached.
  auto lastNode = route->Nodes().end();
  --lastNode;
  auto beforeLast = lastNode;
  --beforeLast;

  position.coord = lastNode->GetLocation();
  position.routeNode = beforeLast;
  position.abscissa = 1.0;

  messages = agent.Process(std::make_shared<osmscout::PositionAgent::PositionMessage>(
    t0 + std::chrono::seconds(2),
    route,
    position));

  size_t targetsReached = 0;
  for (const auto& message : messages) {
    if (dynamic_cast<osmscout::TargetReachedMessage*>(message.get()) != nullptr) {
      targetsReached++;
    }
  }
  REQUIRE(targetsReached == 1);
}
