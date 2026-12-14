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

#include <chrono>
#include <cstdint>
#include <iterator>
#include <list>
#include <memory>
#include <vector>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <osmscout/GeoCoord.h>
#include <osmscout/ObjectRef.h>
#include <osmscout/TypeConfig.h>
#include <osmscout/Way.h>
#include <osmscout/navigation/Agents.h>
#include <osmscout/navigation/DataAgent.h>
#include <osmscout/navigation/PositionAgent.h>
#include <osmscout/navigation/RouteInstructionAgent.h>
#include <osmscout/navigation/RouteStateAgent.h>
#include <osmscout/routing/RouteDescription.h>
#include <osmscout/util/Bearing.h>
#include <osmscout/util/Distance.h>
#include <osmscout/util/GeoBox.h>
#include <osmscout/util/Geometry.h>
#include <osmscout/util/Time.h>

/*
 * Tests for how the navigation agents handle progress along the route
 * (spec turn-by-turn-instructions, javascout-navigation): the position agent reports the abscissa
 * of the snapped position and keeps its place on the route when the snap search fails, and the
 * route instruction agent publishes the next instruction for a position that is off route or has
 * no fresh GPS fix.
 *
 * The tests drive the agents directly with synthetic messages, a synthetic route and synthetic
 * routable objects, so they need neither a database nor a GPS device.
 */

namespace {

  using osmscout::GeoCoord;
  using osmscout::NavigationMessageRef;
  using osmscout::Timestamp;

  // The route of the fixtures runs west to east at a fixed latitude, so that a
  // position on the route is described by a fraction of the segment length.
  constexpr double               ROUTE_LAT = 51.5;
  constexpr double               NODE_0_LON = 7.40;
  constexpr double               NODE_1_LON = 7.41;
  constexpr double               NODE_2_LON = 7.42;

  constexpr osmscout::DatabaseId DATABASE_ID = 1;
  constexpr osmscout::FileOffset WAY_OFFSET = 1;

  // Progress values as the position agent reports them: the fraction of the current route
  // segment the snapped position lies at, so a builder can be checked against a named value.
  constexpr double QUARTER_SEGMENT = 0.25;
  constexpr double HALF_SEGMENT = 0.5;

  /** The distance a builder without the progress argument reports for the next instruction. */
  constexpr double COORD_ONLY_DISTANCE = 50.0;

  Timestamp At(uint64_t seconds)
  {
    return Timestamp(std::chrono::seconds(seconds));
  }

  /**
   * A position `meters` away from `coord` in the given bearing.
   */
  GeoCoord Move(const GeoCoord& coord, double bearingDegrees, double meters)
  {
    return osmscout::GetEllipsoidalDistance(coord,
                                            osmscout::Bearing::Degrees(bearingDegrees),
                                            osmscout::Meters(meters));
  }

  /**
   * A position on the route between the two given longitudes, given as a fraction of that span.
   */
  GeoCoord OnRoute(double fromLon, double toLon, double fraction)
  {
    return GeoCoord(ROUTE_LAT, fromLon + fraction * (toLon - fromLon));
  }

  /**
   * The synthetic route, the way it travels on and the routable objects the agents
   * resolve against. The route has three nodes and the way is the straight line through all
   * three, so a position off the line is off route as well.
   */
  struct Fixture
  {
    osmscout::TypeConfigRef       typeConfig;
    osmscout::WayRef              way;
    osmscout::RouteDescriptionRef route;
    osmscout::RoutableObjectsRef  routableObjects;
    Timestamp                     t0{At(10000)};
  };

  Fixture MakeFixture()
  {
    Fixture fixture;

    fixture.typeConfig = std::make_shared<osmscout::TypeConfig>();

    auto wayType = std::make_shared<osmscout::TypeInfo>("test_way");

    wayType->CanBeWay(true);
    fixture.typeConfig->RegisterType(wayType);

    fixture.way = std::make_shared<osmscout::Way>();
    fixture.way->nodes.push_back(osmscout::Point(1, GeoCoord(ROUTE_LAT, NODE_0_LON)));
    fixture.way->nodes.push_back(osmscout::Point(2, GeoCoord(ROUTE_LAT, NODE_2_LON)));
    // A leg to the north, so that the way's bounding box reaches over a position that
    // is off the route: the nearest-object search only considers ways whose bounding
    // box intersects its lookup area.
    fixture.way->nodes.push_back(osmscout::Point(3, GeoCoord(ROUTE_LAT + 0.002, NODE_2_LON)));

    osmscout::FeatureValueBuffer wayFeatures;

    wayFeatures.SetType(wayType);
    fixture.way->SetFeatures(wayFeatures);

    const osmscout::ObjectFileRef              pathToNext(WAY_OFFSET, osmscout::refWay);
    const std::vector<osmscout::ObjectFileRef> noObjects;

    fixture.route = std::make_shared<osmscout::RouteDescription>();
    fixture.route->AddNode(DATABASE_ID, 0, noObjects, pathToNext, 1);
    fixture.route->AddNode(DATABASE_ID, 1, noObjects, pathToNext, 2);
    fixture.route->AddNode(DATABASE_ID, 2, noObjects, osmscout::ObjectFileRef(), 0);

    size_t index = 0;

    for (auto& node : fixture.route->Nodes()) {
      switch (index) {
      case 0:
        node.SetLocation(GeoCoord(ROUTE_LAT, NODE_0_LON));
        node.SetDistance(osmscout::Meters(0));
        break;
      case 1:
        node.SetLocation(GeoCoord(ROUTE_LAT, NODE_1_LON));
        node.SetDistance(osmscout::Meters(700));
        break;
      default:
        node.SetLocation(GeoCoord(ROUTE_LAT, NODE_2_LON));
        node.SetDistance(osmscout::Meters(1400));
        break;
      }
      index++;
    }

    fixture.routableObjects = std::make_shared<osmscout::RoutableObjects>();
    fixture.routableObjects->dbMap[DATABASE_ID].typeConfig = fixture.typeConfig;
    fixture.routableObjects->dbMap[DATABASE_ID].ways[WAY_OFFSET] = fixture.way;
    fixture.routableObjects->bbox =osmscout::GeoBox(GeoCoord(51.45, 7.35), GeoCoord(51.55, 7.45));

    return fixture;
  }

  /**
   * The index of a route node iterator within the route, or -1 when the iterator
   * does not point into that route at all.
   */
  int NodeIndex(const osmscout::RouteDescriptionRef& route,
                const osmscout::RouteDescription::NodeIterator& node)
  {
    int index = 0;

    for (auto current = route->Nodes().begin(); current != route->Nodes().end(); current++) {
      if (current == node) {
        return index;
      }
      index++;
    }

    return -1;
  }

  std::shared_ptr<osmscout::PositionAgent::PositionMessage> FindPosition(
    const std::list<NavigationMessageRef>& messages)
  {
    for (const auto& message : messages) {
      if (dynamic_cast<osmscout::PositionAgent::PositionMessage*>(message.get()) != nullptr) {
        return std::static_pointer_cast<osmscout::PositionAgent::PositionMessage>(message);
      }
    }

    return nullptr;
  }

  NavigationMessageRef MakePositionMessage(const Timestamp& timestamp,
                                           const osmscout::RouteDescriptionRef& route,
                                           osmscout::PositionAgent::PositionState state,
                                           const GeoCoord& coord,
                                           const osmscout::RouteDescription::NodeIterator& routeNode,
                                           double progress=0.0)
  {
    osmscout::PositionAgent::Position position;

    position.state = state;
    position.coord = coord;
    position.routeNode = routeNode;
    position.abscissa = progress;

    return std::make_shared<osmscout::PositionAgent::PositionMessage>(timestamp, route, position);
  }

  // ---------------------------------------------------------------------------
  // Route instruction agent
  // ---------------------------------------------------------------------------

  struct TestInstruction
  {
    double distance;

    osmscout::Distance GetDistance() const
    {
      return osmscout::Meters(distance);
    }
  };

  /**
   * A builder that only counts calls: the tests are about *whether* the agent asks for
   * an instruction, not about the instruction's content.
   */
  class TestInstructionBuilder
  {
  public:

    std::list<TestInstruction> GenerateRouteInstructions(
      const osmscout::RouteDescription::NodeIterator& /*first*/,
      const osmscout::RouteDescription::NodeIterator& /*last*/) const
    {
      // A distance past the route node's distance, so that the agent does not drop it.
      return {TestInstruction{100.0}};
    }

    TestInstruction GenerateNextRouteInstruction(
      const osmscout::RouteDescription::NodeIterator& /*previous*/,
      const osmscout::RouteDescription::NodeIterator& /*last*/,
      const GeoCoord& /*coord*/) const
    {
      return TestInstruction{COORD_ONLY_DISTANCE};
    }
  };

  size_t CountNextInstructions(const std::list<NavigationMessageRef>& messages)
  {
    size_t count = 0;

    for (const auto& message : messages) {
      if (dynamic_cast<osmscout::NextRouteInstructionsMessage<TestInstruction>*>(message.get()) !=
          nullptr) {
        count++;
      }
    }

    return count;
  }

  /**
   * A builder that consumes the position's progress along its current route segment, as a
   * builder that derives remaining distances from along-route progress does. It reports the
   * progress it was given as the instruction's distance, so a test can read it back from the
   * published message.
   */
  class ProgressAwareInstructionBuilder
  {
  public:

    std::list<TestInstruction> GenerateRouteInstructions(
      const osmscout::RouteDescription::NodeIterator& /*first*/,
      const osmscout::RouteDescription::NodeIterator& /*last*/) const
    {
      return {TestInstruction{100.0}};
    }

    TestInstruction GenerateNextRouteInstruction(
      const osmscout::RouteDescription::NodeIterator& /*previous*/,
      const osmscout::RouteDescription::NodeIterator& /*last*/,
      const GeoCoord& /*coord*/,
      double progress) const
    {
      return TestInstruction{progress};
    }
  };

  /** The distance of the next instruction in the messages, or -1 when there is none. */
  double NextInstructionDistance(const std::list<NavigationMessageRef>& messages)
  {
    for (const auto& message : messages) {
      auto * next = dynamic_cast<osmscout::NextRouteInstructionsMessage<TestInstruction>*>(
        message.get());

      if (next != nullptr) {
        return next->nextRouteInstruction.distance;
      }
    }

    return -1.0;
  }
}

TEST_CASE("Position agent reports the abscissa of the snapped position")
{
  Fixture                 fixture = MakeFixture();
  osmscout::PositionAgent agent;

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(fixture.t0,
                                                               fixture.route,
                                                               osmscout::vehicleCar));
  agent.Process(std::make_shared<osmscout::GPSUpdateMessage>(fixture.t0 + std::chrono::seconds(1),
                                                             OnRoute(NODE_1_LON, NODE_2_LON, 0.25),
                                                             -1.0,
                                                             osmscout::Meters(20)));

  auto messages = agent.Process(std::make_shared<osmscout::RoutableObjectsMessage>(
                                  fixture.t0 + std::chrono::seconds(2),
                                  fixture.routableObjects));

  auto position = FindPosition(messages);

  REQUIRE(position != nullptr);
  REQUIRE(position->position.state == osmscout::PositionAgent::PositionState::OnRoute);
  REQUIRE(position->position.abscissa == Catch::Approx(0.25).margin(0.01));
  REQUIRE(NodeIndex(fixture.route, position->position.routeNode) == 1);
  REQUIRE(position->position.databaseId == DATABASE_ID);
  REQUIRE(position->position.way == fixture.way);

  // Progress along the same segment increases the abscissa.
  auto later = agent.Process(std::make_shared<osmscout::GPSUpdateMessage>(
                               fixture.t0 + std::chrono::seconds(3),
                               OnRoute(NODE_1_LON, NODE_2_LON, 0.5),
                               -1.0,
                               osmscout::Meters(20)));

  auto laterPosition = FindPosition(later);

  REQUIRE(laterPosition != nullptr);
  REQUIRE(laterPosition->position.state == osmscout::PositionAgent::PositionState::OnRoute);
  REQUIRE(laterPosition->position.abscissa == Catch::Approx(0.5).margin(0.01));
  REQUIRE(laterPosition->position.abscissa > position->position.abscissa);
}

TEST_CASE("Position agent keeps its place on the route when the snap search fails")
{
  Fixture                 fixture = MakeFixture();
  osmscout::PositionAgent agent;

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(fixture.t0,
                                                               fixture.route,
                                                               osmscout::vehicleCar));

  // On route, in the second segment: the route node of the position is node 1,
  // so a reset to the route start is visible as a change to node 0.
  const GeoCoord onRoute = OnRoute(NODE_1_LON, NODE_2_LON, 0.25);

  agent.Process(std::make_shared<osmscout::GPSUpdateMessage>(fixture.t0 + std::chrono::seconds(1),
                                                             onRoute,
                                                             -1.0,
                                                             osmscout::Meters(20)));

  auto onRouteMessages = agent.Process(std::make_shared<osmscout::RoutableObjectsMessage>(
                                         fixture.t0 + std::chrono::seconds(2),
                                         fixture.routableObjects));

  auto onRoutePosition = FindPosition(onRouteMessages);

  REQUIRE(onRoutePosition != nullptr);
  REQUIRE(onRoutePosition->position.state == osmscout::PositionAgent::PositionState::OnRoute);
  REQUIRE(NodeIndex(fixture.route, onRoutePosition->position.routeNode) == 1);

  // 45 m north of the route: beyond the snap distance the agent compares against (the
  // tolerance is expressed in longitude degrees, which is about 32 m of latitude at this
  // latitude), and still within reach of the way, which extends to the north.
  auto messages = agent.Process(std::make_shared<osmscout::GPSUpdateMessage>(
                                  fixture.t0 + std::chrono::seconds(3),
                                  Move(onRoute, 0.0, 45.0),
                                  -1.0,
                                  osmscout::Meters(20)));

  auto position = FindPosition(messages);

  REQUIRE(position != nullptr);
  REQUIRE(position->position.state == osmscout::PositionAgent::PositionState::OffRoute);

  // The position stays where it was on the route instead of jumping back to the start,
  // and it carries no abscissa for the segment it is no longer on.
  REQUIRE(NodeIndex(fixture.route, position->position.routeNode) == 1);
  REQUIRE(position->position.routeNode != fixture.route->Nodes().begin());
  REQUIRE(position->position.abscissa == Catch::Approx(0.0));

  // The off-route position is still resolved to the way it is closest to.
  REQUIRE(position->position.way == fixture.way);
}

TEST_CASE("Route instruction agent publishes the next instruction without an on-route position")
{
  Fixture                                                                  fixture = MakeFixture();
  osmscout::RouteInstructionAgent<TestInstruction, TestInstructionBuilder> agent;

  const osmscout::RouteDescription::NodeIterator                           routeStart = fixture.route->Nodes().begin();
  const GeoCoord                                                           coord = OnRoute(NODE_0_LON, NODE_1_LON, 0.5);

  // Cold start on route: the route change publishes the instruction list and the next
  // instruction, the on-route state publishes the next instruction again.
  auto onRoute = agent.Process(MakePositionMessage(fixture.t0,
                                                   fixture.route,
                                                   osmscout::PositionAgent::PositionState::OnRoute,
                                                   coord,
                                                   routeStart));

  REQUIRE(CountNextInstructions(onRoute) == 2);

  // Off route: the UI must not freeze on the last instruction of the route.
  auto offRoute = agent.Process(MakePositionMessage(
                                  fixture.t0 + std::chrono::seconds(1),
                                  fixture.route,
                                  osmscout::PositionAgent::PositionState::OffRoute,
                                  coord,
                                  routeStart));

  REQUIRE(CountNextInstructions(offRoute) == 1);

  // No fresh GPS fix: the position is estimated, the next instruction stays computable.
  auto noGpsSignal = agent.Process(MakePositionMessage(
                                     fixture.t0 + std::chrono::seconds(2),
                                     fixture.route,
                                     osmscout::PositionAgent::PositionState::NoGpsSignal,
                                     coord,
                                     routeStart));

  REQUIRE(CountNextInstructions(noGpsSignal) == 1);

  // An uninitialised position has nothing to say about the route.
  auto uninitialised = agent.Process(MakePositionMessage(
                                       fixture.t0 + std::chrono::seconds(3),
                                       fixture.route,
                                       osmscout::PositionAgent::PositionState::Uninitialised,
                                       coord,
                                       routeStart));

  REQUIRE(uninitialised.empty());
}

TEST_CASE("Route instruction agent offers the position's progress to a progress-aware builder")
{
  Fixture                                                                           fixture = MakeFixture();
  osmscout::RouteInstructionAgent<TestInstruction, ProgressAwareInstructionBuilder> agent;

  const osmscout::RouteDescription::NodeIterator                                    routeStart =
    fixture.route->Nodes().begin();
  const GeoCoord                                                                    coord = OnRoute(NODE_0_LON,
                                                                                                    NODE_1_LON,
                                                                                                    0.5);

  // A quarter of the segment, as the position agent reports it for a fix a quarter of the
  // way from the route node to the node after it.
  auto quarter = agent.Process(MakePositionMessage(fixture.t0,
                                                   fixture.route,
                                                   osmscout::PositionAgent::PositionState::OnRoute,
                                                   coord,
                                                   routeStart,
                                                   QUARTER_SEGMENT));

  REQUIRE(NextInstructionDistance(quarter) == Catch::Approx(QUARTER_SEGMENT));

  // Further progress on the same segment reaches the builder as a larger value.
  auto half = agent.Process(MakePositionMessage(fixture.t0 + std::chrono::seconds(1),
                                                fixture.route,
                                                osmscout::PositionAgent::PositionState::OnRoute,
                                                coord,
                                                routeStart,
                                                HALF_SEGMENT));

  REQUIRE(NextInstructionDistance(half) == Catch::Approx(HALF_SEGMENT));
}

TEST_CASE("Route instruction agent still uses a builder without the progress argument")
{
  Fixture                                                                  fixture = MakeFixture();
  osmscout::RouteInstructionAgent<TestInstruction, TestInstructionBuilder> agent;

  const osmscout::RouteDescription::NodeIterator                           routeStart = fixture.route->Nodes().begin();
  const GeoCoord                                                           coord = OnRoute(NODE_0_LON, NODE_1_LON, 0.5);

  // The position reports progress, but this builder only implements the coordinate-based
  // call: it must still be used, and its own instruction must be published.
  auto messages = agent.Process(MakePositionMessage(fixture.t0,
                                                    fixture.route,
                                                    osmscout::PositionAgent::PositionState::OnRoute,
                                                    coord,
                                                    routeStart,
                                                    HALF_SEGMENT));

  REQUIRE(CountNextInstructions(messages) == 2);
  REQUIRE(NextInstructionDistance(messages) == Catch::Approx(COORD_ONLY_DISTANCE));
}

namespace {

using osmscout::RouteDescriptionRef;

/**
 * A seven node route with a stop at node 2 (200 m) and node 4 (400 m). The markers have the
 * shape SectionsPostprocessor produces: section 1 starts at the route start, section 2 at the
 * first stop, section 3 at the second, and the target carries no marker.
 */
RouteDescriptionRef MakeWaypointRoute()
{
  auto route = std::make_shared<osmscout::RouteDescription>();

  for (size_t i = 0; i < 7; i++) {
    route->AddNode(DATABASE_ID, i, {}, osmscout::ObjectFileRef(), i + 1);
  }

  size_t index = 0;
  for (auto& node : route->Nodes()) {
    node.SetLocation(GeoCoord(ROUTE_LAT, NODE_0_LON + 0.005 * static_cast<double>(index)));
    node.SetDistance(osmscout::Meters(100.0 * static_cast<double>(index)));
    index++;
  }

  auto addVia = [&route](size_t nodeIndex, int sectionNumber) {
    auto node = route->Nodes().begin();
    std::advance(node, nodeIndex);
    node->AddDescription(
      std::make_shared<osmscout::RouteDescription::ViaDescription>(sectionNumber, 0));
  };

  addVia(0, 1);
  addVia(2, 2);
  addVia(4, 3);

  return route;
}

GeoCoord NodeCoord(const RouteDescriptionRef& route, size_t index)
{
  auto node = route->Nodes().begin();
  std::advance(node, index);
  return node->GetLocation();
}

osmscout::RouteDescription::NodeIterator NodeAt(const RouteDescriptionRef& route, size_t index)
{
  auto node = route->Nodes().begin();
  std::advance(node, index);
  return node;
}

size_t CountWaypoints(const std::list<NavigationMessageRef>& messages)
{
  size_t count = 0;

  for (const auto& message : messages) {
    if (dynamic_cast<osmscout::WaypointReachedMessage*>(message.get()) != nullptr) {
      count++;
    }
  }

  return count;
}

std::shared_ptr<osmscout::WaypointReachedMessage> WaypointAt(
  const std::list<NavigationMessageRef>& messages,
  size_t ordinal)
{
  size_t seen = 0;

  for (const auto& message : messages) {
    if (dynamic_cast<osmscout::WaypointReachedMessage*>(message.get()) != nullptr) {
      if (seen == ordinal) {
        return std::static_pointer_cast<osmscout::WaypointReachedMessage>(message);
      }
      seen++;
    }
  }

  return nullptr;
}

std::shared_ptr<osmscout::TargetReachedMessage> FindTarget(
  const std::list<NavigationMessageRef>& messages)
{
  for (const auto& message : messages) {
    if (dynamic_cast<osmscout::TargetReachedMessage*>(message.get()) != nullptr) {
      return std::static_pointer_cast<osmscout::TargetReachedMessage>(message);
    }
  }

  return nullptr;
}

std::shared_ptr<osmscout::RerouteRequestMessage> FindReroute(
  const std::list<NavigationMessageRef>& messages)
{
  for (const auto& message : messages) {
    if (dynamic_cast<osmscout::RerouteRequestMessage*>(message.get()) != nullptr) {
      return std::static_pointer_cast<osmscout::RerouteRequestMessage>(message);
    }
  }

  return nullptr;
}

} // namespace

TEST_CASE("Route state agent reports waypoints in route order")
{
  auto                              route = MakeWaypointRoute();
  osmscout::RouteStateAgent         agent;
  const Timestamp                   t0 = At(30000);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0, route, osmscout::vehicleCar));

  // 150 m: before the first stop at 200 m.
  auto messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(1),
                                                    route,
                                                    osmscout::PositionAgent::PositionState::OnRoute,
                                                    NodeCoord(route, 1),
                                                    NodeAt(route, 1),
                                                    0.5));
  REQUIRE(CountWaypoints(messages) == 0);

  // Stopped just before the first stop: 195 m, within the arrival tolerance.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(2),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 1),
                                               NodeAt(route, 1),
                                               0.95));
  REQUIRE(CountWaypoints(messages) == 1);
  REQUIRE(WaypointAt(messages, 0)->index == 0);
  REQUIRE(WaypointAt(messages, 0)->coord == NodeCoord(route, 2));

  // A later position on the route does not report the same stop again.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(3),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 3),
                                               NodeAt(route, 3),
                                               0.5));
  REQUIRE(CountWaypoints(messages) == 0);

  // 360 m: more than the arrival tolerance before the second stop at 400 m.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(4),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 3),
                                               NodeAt(route, 3),
                                               0.6));
  REQUIRE(CountWaypoints(messages) == 0);

  // 405 m: the second stop.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(5),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 4),
                                               NodeAt(route, 4),
                                               0.05));
  REQUIRE(CountWaypoints(messages) == 1);
  REQUIRE(WaypointAt(messages, 0)->index == 1);

  // The target.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(6),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 6),
                                               NodeAt(route, 5),
                                               1.0));
  REQUIRE(CountWaypoints(messages) == 0);
  REQUIRE(FindTarget(messages) != nullptr);
}

TEST_CASE("Route state agent does not report the target while stops remain")
{
  auto                      route = MakeWaypointRoute();
  osmscout::RouteStateAgent agent;
  const Timestamp           t0 = At(31000);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0, route, osmscout::vehicleCar));

  // At the target coordinate but with no progress: not arrival while stops remain.
  auto messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(1),
                                                    route,
                                                    osmscout::PositionAgent::PositionState::OnRoute,
                                                    NodeCoord(route, 6),
                                                    NodeAt(route, 0),
                                                    0.0));
  REQUIRE(FindTarget(messages) == nullptr);

  // At the end, both stops and the target are reported.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(2),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 6),
                                               NodeAt(route, 5),
                                               1.0));
  REQUIRE(CountWaypoints(messages) == 2);
  REQUIRE(WaypointAt(messages, 0)->index == 0);
  REQUIRE(WaypointAt(messages, 1)->index == 1);
  REQUIRE(FindTarget(messages) != nullptr);
}

TEST_CASE("Route state agent does not report stops while off route")
{
  auto                      route = MakeWaypointRoute();
  osmscout::RouteStateAgent agent;
  const Timestamp           t0 = At(32000);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0, route, osmscout::vehicleCar));

  auto messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(1),
                                                    route,
                                                    osmscout::PositionAgent::PositionState::OffRoute,
                                                    NodeCoord(route, 2),
                                                    NodeAt(route, 2),
                                                    0.0));
  REQUIRE(CountWaypoints(messages) == 0);
}

TEST_CASE("A new route makes the same stops reportable again")
{
  auto                      route = MakeWaypointRoute();
  osmscout::RouteStateAgent agent;
  const Timestamp           t0 = At(33000);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0, route, osmscout::vehicleCar));

  auto messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(1),
                                                    route,
                                                    osmscout::PositionAgent::PositionState::OnRoute,
                                                    NodeCoord(route, 2),
                                                    NodeAt(route, 2),
                                                    0.0));
  REQUIRE(CountWaypoints(messages) == 1);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0 + std::chrono::seconds(2),
                                                               route,
                                                               osmscout::vehicleCar));

  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(3),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 0),
                                               NodeAt(route, 0),
                                               0.0));
  REQUIRE(CountWaypoints(messages) == 0);

  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(4),
                                               route,
                                               osmscout::PositionAgent::PositionState::OnRoute,
                                               NodeCoord(route, 2),
                                               NodeAt(route, 2),
                                               0.0));
  REQUIRE(CountWaypoints(messages) == 1);
  REQUIRE(WaypointAt(messages, 0)->index == 0);
}

TEST_CASE("A reroute request carries the remaining waypoints")
{
  auto                      route = MakeWaypointRoute();
  osmscout::RouteStateAgent agent;
  const Timestamp           t0 = At(34000);

  agent.Process(std::make_shared<osmscout::RouteUpdateMessage>(t0, route, osmscout::vehicleCar));

  // Pass the first stop.
  auto messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(1),
                                                    route,
                                                    osmscout::PositionAgent::PositionState::OnRoute,
                                                    NodeCoord(route, 3),
                                                    NodeAt(route, 3),
                                                    0.0));
  REQUIRE(CountWaypoints(messages) == 1);

  // Leave the route.
  agent.Process(MakePositionMessage(t0 + std::chrono::seconds(2),
                                    route,
                                    osmscout::PositionAgent::PositionState::OffRoute,
                                    NodeCoord(route, 3),
                                    NodeAt(route, 3),
                                    0.0));

  // Still off route more than five seconds later.
  messages = agent.Process(MakePositionMessage(t0 + std::chrono::seconds(8),
                                               route,
                                               osmscout::PositionAgent::PositionState::OffRoute,
                                               NodeCoord(route, 3),
                                               NodeAt(route, 3),
                                               0.0));

  auto reroute = FindReroute(messages);
  REQUIRE(reroute != nullptr);
  REQUIRE(reroute->remainingWaypoints.size() == 1);
  REQUIRE(reroute->remainingWaypoints[0] == NodeCoord(route, 4));
  REQUIRE(reroute->to == NodeCoord(route, 6));
}
