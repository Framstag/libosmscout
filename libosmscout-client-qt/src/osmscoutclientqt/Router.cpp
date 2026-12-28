/*
 OSMScout - a Qt backend for libosmscout and libosmscout-map
 Copyright (C) 2010 Tim Teulings
 Copyright (C) 2017 Lukas Karas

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

#include <cassert>
#include <iostream>
#include <iomanip>
#include <sstream>

#include <osmscout/log/Logger.h>
#include <osmscout/system/Math.h>
#include <osmscoutclientqt/OSMScoutQt.h>
#include <osmscoutclientqt/Router.h>

namespace osmscout {

  namespace {

    bool SameRoutePosition(const RoutePosition& a, const RoutePosition& b)
    {
      return a.GetDatabaseId()==b.GetDatabaseId() &&
             a.GetObjectFileRef()==b.GetObjectFileRef() &&
             a.GetNodeIndex()==b.GetNodeIndex();
    }

    QString RoutingErrorString(RoutingError error)
    {
      switch (error) {
        case RoutingError::NoStartNode:
          return "Can't find a routable node near the start";
        case RoutingError::NoTargetNode:
          return "Can't find a routable node near the target";
        case RoutingError::NoViaNode:
          return "Can't find a routable node near a waypoint";
        case RoutingError::NoRouteFound:
          return "No route found";
        case RoutingError::DataFailure:
          return "Routing data could not be read";
        case RoutingError::Aborted:
          return "Routing was canceled";
        case RoutingError::None:
          break;
      }

      return "There was an error while routing!";
    }
  }

Router::Router(QThread *thread,
               SettingsRef settings,
               DBThreadRef dbThread):
  thread(thread),
  settings(settings),
  dbThread(dbThread)
{
  connect(thread, &QThread::started,
          this, &Router::Initialize);
}

Router::~Router()
{
  if (thread!=QThread::currentThread()){
    qWarning() << "Destroy" << this << "from non incorrect thread;" << thread << "!=" << QThread::currentThread();
  }
  qDebug() << "~Router";
  if (thread!=nullptr){
    thread->quit();
  }
}

void Router::Initialize()
{

}

osmscout::MultiDBRoutingServiceRef Router::MakeRoutingService(const std::list<DBInstanceRef>& databases,
                                                              const QmlRoutingProfileRef &profile)
{
  osmscout::MultiDBRoutingService::RoutingProfileBuilder profileBuilder=
      [profile](const osmscout::DatabaseRef &database){
        return profile->MakeInstance(database->GetTypeConfig());
      };

  std::vector<osmscout::DatabaseRef> dbs;
  dbs.reserve(databases.size());
  for (auto& instance:databases){
    dbs.push_back(instance->GetDatabase());
  }
  osmscout::MultiDBRoutingServiceRef routingService=std::make_shared<osmscout::MultiDBRoutingService>(routerParameter,dbs);
  if (!routingService->Open(profileBuilder)){
    routingService=nullptr;
  }
  return routingService;
}

osmscout::RoutingResult Router::CalculateRoute(osmscout::MultiDBRoutingServiceRef &routingService,
                                               const osmscout::RoutePosition& start,
                                               const osmscout::RoutePosition& target,
                                               const std::optional<osmscout::Bearing> &bearing,
                                               int requestId,
                                               const osmscout::BreakerRef &breaker)
{
  osmscout::RoutingParameter parameter;

  parameter.SetProgress(std::make_shared<QtRoutingProgress>(
    [this,requestId](size_t percent){
      emit routingProgress(percent,requestId);
    }
  ));

  parameter.SetBreaker(breaker);

  return routingService->CalculateRoute(start,
                                        target,
                                        bearing,
                                        parameter);
}

osmscout::RoutingResult Router::CalculateRoute(osmscout::MultiDBRoutingServiceRef &routingService,
                                               const std::vector<osmscout::RoutePosition>& positions,
                                               const std::optional<osmscout::Bearing> &bearing,
                                               int requestId,
                                               const osmscout::BreakerRef &breaker)
{
  osmscout::RoutingParameter parameter;

  parameter.SetProgress(std::make_shared<QtRoutingProgress>(
    [this,requestId](size_t percent){
      emit routingProgress(percent,requestId);
    }
  ));

  parameter.SetBreaker(breaker);

  return routingService->CalculateRoute(positions,
                                        bearing,
                                        parameter);
}

RouteDescriptionResult Router::TransformRouteDataToRouteDescription(osmscout::MultiDBRoutingServiceRef &routingService,
                                                  const osmscout::RouteData& data,
                                                  const std::string& start,
                                                  const std::string& target,
                                                  const std::vector<int>& sectionLengths)
{
  auto result=routingService->TransformRouteDataToRouteDescription(data);

  if (!result.Success()) {
    return result;
  }

  std::list<osmscout::RoutePostprocessor::PostprocessorRef> postprocessors;

  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::DistanceAndTimePostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::StartPostprocessor>(start));
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::TargetPostprocessor>(target));
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::WayNamePostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::WayTypePostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::CrossingWaysPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::DirectionPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::MotorwayJunctionPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::DestinationPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::MaxSpeedPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::LanesPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::SuggestedLanesPostprocessor>());
  postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::InstructionPostprocessor>());

  if (!sectionLengths.empty()) {
    postprocessors.push_back(std::make_shared<osmscout::RoutePostprocessor::SectionsPostprocessor>(sectionLengths));
  }

  if (!routingService->PostProcessRouteDescription(*result.GetDescription(),
                                                   postprocessors)){
    return {};
  }

  return result;
}

std::string vehicleStr(osmscout::Vehicle vehicle){
  switch (vehicle){
    case osmscout::vehicleCar : return "Car";
    case osmscout::vehicleBicycle : return "Bicycle";
    case osmscout::vehicleFoot : return "Foot";
    default : return "Unknown";
  }
}

std::optional<RoutePosition> Router::LocationToRoutePosition(osmscout::MultiDBRoutingServiceRef &routingService,
                                                             const LocationEntryRef &location,
                                                             osmscout::RouteEndpoint endpoint)
{
  RoutePositionResult routePositionResult;
  if (auto dbId=routingService->GetDatabaseId(location->getDatabase().toStdString()); dbId) {
    std::vector<ObjectFileRef> refs;
    for (const auto &ref:location->getReferences()){
      refs.emplace_back(ref);
    }
    routePositionResult=routingService->GetRoutableNode(*dbId, refs);
    if (!routePositionResult.IsValid()) {
      log.Debug() << location->getLabel().toStdString() << " doesn't have routable node";
    }
  }

  if (!routePositionResult.IsValid()) {
    routePositionResult = routingService->GetClosestRoutableNode(location->getCoord(),
                                                                 /*radius*/ Kilometers(1),
                                                                 endpoint);
  }
  if (!routePositionResult.IsValid()) {
    return std::nullopt;
  }

  return routePositionResult.GetRoutePosition();
}

void Router::ProcessRouteRequest(osmscout::MultiDBRoutingServiceRef &routingService,
                                 const LocationEntryRef &start,
                                 const QList<LocationEntryRef> &waypoints,
                                 const LocationEntryRef &target,
                                 int requestId,
                                 const osmscout::BreakerRef &breaker,
                                 const std::optional<osmscout::Bearing> &bearing)
{
  std::optional<RoutePosition> startNodeOpt=LocationToRoutePosition(routingService,
                                                                    start,
                                                                    RouteEndpoint::Start);
  if (!startNodeOpt) {
    osmscout::log.Warn() << "Can't found route node near start coord " << start->getCoord().GetDisplayText();
    emit routeFailed(QString("Can't found route node near start coord %1").arg(
                       QString::fromStdString(start->getCoord().GetDisplayText())),
                     requestId);
    return;
  }
  RoutePosition startNode=*startNodeOpt;

  std::vector<RoutePosition>  positions;
  QList<LocationEntryRef>     effectiveWaypoints;

  positions.push_back(startNode);

  for (int i=0; i<waypoints.size(); i++) {
    const LocationEntryRef &waypoint=waypoints.at(i);
    if (!waypoint) {
      osmscout::log.Error() << "Invalid (null) waypoint " << i+1;
      emit routeFailed(QString("Invalid waypoint %1").arg(i+1),requestId);
      return;
    }

    std::optional<RoutePosition> waypointNodeOpt=LocationToRoutePosition(routingService,
                                                                         waypoint,
                                                                         RouteEndpoint::Unspecified);
    if (!waypointNodeOpt) {
      const QString label=waypoint->getLabel().isEmpty()
                            ? QString::fromStdString(waypoint->getCoord().GetDisplayText())
                            : waypoint->getLabel();
      osmscout::log.Warn() << "Can't find route node near waypoint " << i+1
                           << " " << label.toUtf8().constData();
      emit routeFailed(QString("Can't find route node near waypoint %1 (%2)").arg(i+1).arg(label),
                       requestId);
      return;
    }

    if (SameRoutePosition(positions.back(), *waypointNodeOpt)) {
      osmscout::log.Debug() << "Skipping waypoint " << i+1
                            << " that resolves to the previous routing position";
      continue;
    }

    positions.push_back(*waypointNodeOpt);
    effectiveWaypoints.append(waypoint);
  }

  std::optional<RoutePosition> targetNodeOpt=LocationToRoutePosition(routingService,
                                                                     target,
                                                                     RouteEndpoint::Target);
  if (!targetNodeOpt) {
    osmscout::log.Warn() << "Can't found route node near target coord " << target->getCoord().GetDisplayText();
    emit routeFailed(QString("Can't found route node near target coord %1").arg(
                       QString::fromStdString(target->getCoord().GetDisplayText())),
                     requestId);
    return;
  }
  RoutePosition targetNode=*targetNodeOpt;

  // A waypoint that resolves to the target is simply the target.
  if (!effectiveWaypoints.isEmpty() &&
      SameRoutePosition(positions.back(), targetNode)) {
    positions.pop_back();
    effectiveWaypoints.removeLast();
  }

  positions.push_back(targetNode);

  osmscout::RoutingResult routeResult;

  if (effectiveWaypoints.isEmpty()) {
    routeResult=CalculateRoute(routingService,
                               startNode,
                               targetNode,
                               bearing,
                               requestId,
                               breaker);
  } else {
    routeResult=CalculateRoute(routingService,
                               positions,
                               bearing,
                               requestId,
                               breaker);
  }

  if (!routeResult.Success()) {
    if (breaker->IsAborted()){
      osmscout::log.Debug() << "Routing was canceled by user";
      emit routeCanceled(requestId);
    } else {
      emit routeFailed(RoutingErrorString(routeResult.GetError()),requestId);
    }
    return;
  }

  std::vector<int>   sectionLengths=routeResult.GetSectionLenghts();
  osmscout::RouteData routeData=std::move(routeResult.GetRoute());

  osmscout::log.Debug() << "Route calculated";

  auto routeDescriptionResult=TransformRouteDataToRouteDescription(routingService,
                                                                   routeData,
                                                                   start->getLabel().toUtf8().constData(),
                                                                   target->getLabel().toUtf8().constData(),
                                                                   sectionLengths);
  if (!routeDescriptionResult.Success()){
    osmscout::log.Warn() << "Route postprocessing failed!";
    emit routeFailed("Route postprocessing failed!",requestId);
    return;
  }
  assert(routeDescriptionResult.GetDescription()); // should be setup when success==true
  osmscout::log.Debug() << "Route transformed";

  QList<QtRouteData::Waypoint> routeWaypoints;

  if (!effectiveWaypoints.isEmpty()) {
    const auto &nodes=routeDescriptionResult.GetDescription()->Nodes();

    size_t expectedNodes=0;
    for (int length : sectionLengths) {
      expectedNodes+=static_cast<size_t>(length);
    }

    if (expectedNodes!=nodes.size() ||
        sectionLengths.size()!=static_cast<size_t>(effectiveWaypoints.size()+1)) {
      osmscout::log.Error() << "Route section metadata is inconsistent";
      emit routeFailed("Route section metadata is inconsistent",requestId);
      return;
    }

    size_t prefix=0;
    size_t currentIndex=0;
    auto   node=nodes.begin();

    for (int i=0; i<effectiveWaypoints.size(); i++) {
      prefix+=static_cast<size_t>(sectionLengths[static_cast<size_t>(i)]);

      while (currentIndex<prefix && node!=nodes.end()) {
        ++node;
        ++currentIndex;
      }

      if (node==nodes.end()) {
        osmscout::log.Error() << "Route section metadata is inconsistent";
        emit routeFailed("Route section metadata is inconsistent",requestId);
        return;
      }

      auto via=node->GetDescription<RouteDescription::ViaDescription>();
      if (!via || via->GetSectionNumber()!=i+2) {
        osmscout::log.Error() << "Route section metadata is inconsistent";
        emit routeFailed("Route section metadata is inconsistent",requestId);
        return;
      }

      const LocationEntryRef &entry=effectiveWaypoints.at(i);

      QtRouteData::Waypoint waypoint;
      waypoint.type=entry->getType();
      waypoint.label=entry->getLabel();
      waypoint.altName=entry->getAltName();
      waypoint.objectType=entry->getObjectType();
      waypoint.adminRegionList=entry->getAdminRegionList();
      waypoint.database=entry->getDatabase();
      waypoint.references=entry->getReferences();
      waypoint.originalCoord=entry->getCoord();
      waypoint.coord=node->GetLocation();
      waypoint.bbox=entry->getBBox();
      waypoint.distanceFromStart=node->GetDistance();

      routeWaypoints.append(waypoint);
    }
  }

  RouteDescriptionBuilder builder;
  QList<RouteStep>        routeSteps;
  builder.GenerateRouteSteps(*routeDescriptionResult.GetDescription(), routeSteps);

  auto routeWayResult=routingService->TransformRouteDataToWay(routeData);

  if (!routeWayResult.Success()) {
    emit routeFailed("Error while transforming route",requestId);
    return;
  }

  emit routeComputed(QtRouteData(std::move(*routeDescriptionResult.GetDescription()),
                                 std::move(routeSteps),
                                 std::move(*routeWayResult.GetWay()),
                                 std::move(routeWaypoints)),
                     requestId);
}

void Router::onRouteRequest(LocationEntryRef start,
                            LocationEntryRef target,
                            QmlRoutingProfileRef profile,
                            int requestId,
                            BreakerRef breaker,
                            std::optional<osmscout::Bearing> bearing)
{
  onRouteRequestWithWaypoints(start,
                              target,
                              QList<LocationEntryRef>(),
                              profile,
                              requestId,
                              breaker,
                              bearing);
}

void Router::onRouteRequestWithWaypoints(LocationEntryRef start,
                                         LocationEntryRef target,
                                         QList<LocationEntryRef> waypoints,
                                         QmlRoutingProfileRef profile,
                                         int requestId,
                                         BreakerRef breaker,
                                         std::optional<osmscout::Bearing> bearing)
{
  osmscout::log.Debug() << "Routing from '" << start->getDebugString().toStdString() <<
    "' to '" << target->getDebugString().toStdString() << "'" <<
    " via " << waypoints.size() << " waypoints" <<
    " by '" << vehicleStr(profile->getVehicle()) << "' " <<
    (bearing ? "bearing " + bearing->LongDisplayString() : "no bearing");

  dbThread->RunSynchronousJob(
    [this,profile,requestId,start,target,waypoints,breaker,bearing](const std::list<DBInstanceRef>& databases) {
      osmscout::MultiDBRoutingServiceRef routingService=MakeRoutingService(databases,profile);
      if (!routingService){
        osmscout::log.Warn() << "Can't open routing service";
        emit routeFailed("Can't open routing service",requestId);
        return;
      }
      ProcessRouteRequest(routingService,start,waypoints,target,requestId,breaker,bearing);
      routingService->Close();
    }
  );
}
}
