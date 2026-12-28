/*
 This source is part of the libosmscout library
 Copyright (C) 2018  Tim Teulings
 Copyright (C) 2019  Lukas Karas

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

#include <osmscout/navigation/PositionAgent.h>
#include <osmscout/navigation/RouteStateAgent.h>
#include <osmscout/navigation/BearingAgent.h>

#include <chrono>
#include <memory>

namespace osmscout {

  namespace {
    /**
     * Distance within which a waypoint's route position, or the target, counts as reached.
     * Stopping a little short of the exact coordinate must still fire, because the position
     * agent keeps reporting the segment before the stop.
     */
    constexpr double ArrivalToleranceMeters=30.0;
  }

  WaypointReachedMessage::WaypointReachedMessage(const Timestamp& timestamp,
                                                 const GeoCoord& coord,
                                                 int index)
      : NavigationMessage(timestamp),
        coord(coord),
        index(index)
  {
  }

  RerouteRequestMessage::RerouteRequestMessage(const Timestamp& timestamp,
                                               const GeoCoord &from,
                                               const std::optional<Bearing> &initialBearing,
                                               const GeoCoord &to)
      : NavigationMessage(timestamp),
        from(from),
        initialBearing(initialBearing),
        to(to)
  {
  }

  RerouteRequestMessage::RerouteRequestMessage(const Timestamp& timestamp,
                                               const GeoCoord &from,
                                               const std::optional<Bearing> &initialBearing,
                                               const GeoCoord &to,
                                               std::vector<GeoCoord> remainingWaypoints)
      : NavigationMessage(timestamp),
        from(from),
        initialBearing(initialBearing),
        to(to),
        remainingWaypoints(std::move(remainingWaypoints))
  {
  }

  TargetReachedMessage::TargetReachedMessage(const Timestamp& timestamp,
                                             const GeoCoord &coord,
                                             const GeoCoord &target,
                                             const Bearing &targetBearing,
                                             const Distance &targetDistance)
      : NavigationMessage(timestamp),
        coord(coord),
        target(target),
        targetBearing(targetBearing),
        targetDistance(targetDistance)
  {
  }

  RouteStateAgent::RouteStateAgent()
      : state(PositionAgent::PositionState::NoGpsSignal)
  {
  }

  std::list<NavigationMessageRef> RouteStateAgent::Process(const NavigationMessageRef& message)
  {
    std::list<NavigationMessageRef> result;

    auto now = message->timestamp;

    if (auto routeUpdateMessage = dynamic_cast<RouteUpdateMessage *>(message.get());
        routeUpdateMessage != nullptr) {

      pendingWaypoints.clear();

      if (routeUpdateMessage->routeDescription &&
          !routeUpdateMessage->routeDescription->Nodes().empty()) {
        const auto& nodes=routeUpdateMessage->routeDescription->Nodes();

        target = nodes.rbegin()->GetLocation();
        targetSetup = true;

        // Route progress is only meaningful when the description carries distances
        // (DistanceAndTimePostprocessor was run). Without them, a non-empty pending list
        // could never drain and would suppress TargetReachedMessage forever.
        if (nodes.back().GetDistance().AsMeter() > 0) {
          // SectionsPostprocessor marks the node where each section starts: section 1 is the
          // route start, sections 2..N+1 are the waypoints. The target carries no marker.
          for (const auto& node : nodes) {
            auto via = node.GetDescription<RouteDescription::ViaDescription>();

            if (via &&
                via->GetSectionNumber() >= 2 &&
                node.GetDistance().AsMeter() > 0) {
              pendingWaypoints.push_back(PendingWaypoint{node.GetLocation(),
                                                         node.GetDistance(),
                                                         via->GetSectionNumber() - 2});
            }
          }
        }
      } else {
        targetSetup = false;
      }
    } else if (auto bearingChangedMessage = dynamic_cast<osmscout::BearingChangedMessage*>(message.get());
               bearingChangedMessage != nullptr) {

      bearing = bearingChangedMessage->bearing;

    } else if (auto positionMessage = dynamic_cast<PositionAgent::PositionMessage*>(message.get());
               positionMessage != nullptr) {

      auto &position = positionMessage->position;

      if (position.state==state){
        if (state==PositionAgent::PositionState::OffRoute &&
            (now-lastUpdate) > std::chrono::seconds(5) &&
            targetSetup){
          std::vector<GeoCoord> remaining;
          remaining.reserve(pendingWaypoints.size());
          for (const auto& waypoint : pendingWaypoints) {
            remaining.push_back(waypoint.coord);
          }

          // when we are off-route more than five seconds, trigger rerouting
          result.push_back(std::make_shared<RerouteRequestMessage>(now,
              position.coord,
              bearing,
              target,
              std::move(remaining)));
        }
      }else{
        state=position.state;
        lastUpdate=now;
      }

      // Report intermediate stops by progress along the route. Progress, not a bare node
      // index, so a vehicle stopped just before the stop is reported as well.
      if (position.state==PositionAgent::PositionState::OnRoute &&
          !pendingWaypoints.empty() &&
          positionMessage->route &&
          position.routeNode!=positionMessage->route->Nodes().end() &&
          positionMessage->route->Nodes().back().GetDistance().AsMeter()>0) {

        auto nextNode=position.routeNode;
        ++nextNode;

        double progress=position.routeNode->GetDistance().AsMeter();
        if (nextNode!=positionMessage->route->Nodes().end()) {
          progress+=position.abscissa*
            (nextNode->GetDistance().AsMeter()-position.routeNode->GetDistance().AsMeter());
        }

        while (!pendingWaypoints.empty() &&
               progress+ArrivalToleranceMeters>=
                 pendingWaypoints.front().distanceFromStart.AsMeter()) {
          PendingWaypoint waypoint=pendingWaypoints.front();
          pendingWaypoints.pop_front();

          result.push_back(std::make_shared<WaypointReachedMessage>(now,
                                                                    waypoint.coord,
                                                                    waypoint.index));
        }
      }

      if (targetSetup && pendingWaypoints.empty()) {
        auto distanceToTarget = GetEllipsoidalDistance(position.coord, target);
        //log.Debug() << "Distance to target: " << distanceToTarget.AsMeter() << " m";
        if (position.state == PositionAgent::PositionState::OnRoute &&
            distanceToTarget < Meters(ArrivalToleranceMeters)) {

          result.push_back(std::make_shared<TargetReachedMessage>(now,
                                                                  position.coord,
                                                                  target,
                                                                  GetSphericalBearingInitial(position.coord, target),
                                                                  distanceToTarget));
        }
      }
    }

    return result;
  }  
}