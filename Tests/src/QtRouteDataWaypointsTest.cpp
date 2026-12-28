/*
  QtRouteDataWaypoints - tests the waypoint data carried by the Qt route object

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

#include <catch2/catch_test_macros.hpp>

#include <osmscoutclientqt/LocationEntry.h>
#include <osmscoutclientqt/NavigationModule.h>
#include <osmscoutclientqt/OSMScoutQt.h>
#include <osmscoutclientqt/QtRouteData.h>
#include <osmscoutclientqt/RoutingModel.h>

#include <QCoreApplication>
#include <QMetaMethod>
#include <QMetaType>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>

#include <memory>

namespace {

QCoreApplication& Application()
{
  static int  argc = 1;
  static char applicationName[] = "QtRouteDataWaypointsTest";
  static char *argv[] = {applicationName, nullptr};
  static QCoreApplication application(argc, argv);

  return application;
}

/**
 * Every parameter of the signal must be resolvable by the name moc recorded, otherwise a
 * queued connection drops the call ("Cannot queue arguments of type ...").
 */
void RequireSignalParameterTypesRegistered(const QMetaObject& metaObject,
                                           const char* signalName)
{
  int methodIndex = -1;

  for (int i = metaObject.methodOffset(); i < metaObject.methodCount(); i++) {
    if (QByteArray(metaObject.method(i).name()) == signalName) {
      methodIndex = i;
      break;
    }
  }

  REQUIRE(methodIndex >= 0);

  const QList<QByteArray> typeNames = metaObject.method(methodIndex).parameterTypes();
  for (const QByteArray& typeName : typeNames) {
    INFO("signal " << signalName << ", parameter " << typeName.constData());
    REQUIRE(QMetaType::type(typeName.constData()) != QMetaType::UnknownType);
  }
}

osmscout::QtRouteData::Waypoint MakeWaypoint(const QString& label,
                                             double lat,
                                             double lon,
                                             double snappedLat,
                                             double distanceMeters)
{
  osmscout::QtRouteData::Waypoint waypoint;

  waypoint.type = osmscout::LocationInfo::Type::typeCoordinate;
  waypoint.label = label;
  waypoint.originalCoord = osmscout::GeoCoord(lat, lon);
  waypoint.coord = osmscout::GeoCoord(snappedLat, lon);
  waypoint.distanceFromStart = osmscout::Meters(distanceMeters);

  return waypoint;
}

} // namespace

TEST_CASE("QtRouteData carries the waypoint snapshots")
{
  QList<osmscout::QtRouteData::Waypoint> waypoints;
  waypoints.append(MakeWaypoint("Fuel", 51.5, 14.5, 51.5001, 1200.0));
  waypoints.append(MakeWaypoint("Lunch", 51.6, 14.6, 51.6001, 3400.0));

  osmscout::QtRouteData route{osmscout::RouteDescription{},
                              QList<osmscout::RouteStep>{},
                              osmscout::Way{},
                              std::move(waypoints)};

  REQUIRE(route.waypointCount() == 2);
  REQUIRE(route.waypoints().size() == 2);
  REQUIRE(route.waypoints().at(0).label == QString("Fuel"));
  REQUIRE(route.waypoints().at(1).label == QString("Lunch"));
  REQUIRE(route.waypoints().at(0).distanceFromStart.AsMeter() == 1200.0);
  REQUIRE(route.waypoints().at(1).coord.GetLat() == 51.6001);
}

TEST_CASE("QtRouteData creates a LocationEntry for a waypoint")
{
  QList<osmscout::QtRouteData::Waypoint> waypoints;
  waypoints.append(MakeWaypoint("Fuel", 51.5, 14.5, 51.5001, 1200.0));

  osmscout::QtRouteData route{osmscout::RouteDescription{},
                              QList<osmscout::RouteStep>{},
                              osmscout::Way{},
                              std::move(waypoints)};

  QObject *object = route.getWaypoint(0);
  auto    *entry = qobject_cast<osmscout::LocationEntry *>(object);

  REQUIRE(entry != nullptr);
  REQUIRE(entry->getLabel() == QString("Fuel"));
  REQUIRE(entry->getLat() == 51.5);
  REQUIRE(entry->getLon() == 14.5);
  // The requested coordinate, not the snapped one, is what can be routed again.
  REQUIRE(entry->getCoord().GetLat() == 51.5);

  delete object;

  REQUIRE(route.getWaypoint(1) == nullptr);
  REQUIRE(route.getWaypoint(-1) == nullptr);
}

TEST_CASE("A copy of QtRouteData shares its waypoints")
{
  QList<osmscout::QtRouteData::Waypoint> waypoints;
  waypoints.append(MakeWaypoint("Fuel", 51.5, 14.5, 51.5001, 1200.0));

  osmscout::QtRouteData route{osmscout::RouteDescription{},
                              QList<osmscout::RouteStep>{},
                              osmscout::Way{},
                              std::move(waypoints)};

  osmscout::QtRouteData copy(route);

  REQUIRE(copy.waypointCount() == 1);
  REQUIRE(copy.waypoints().at(0).label == QString("Fuel"));
}

TEST_CASE("A route without waypoints reports an empty list")
{
  osmscout::QtRouteData route{osmscout::RouteDescription{},
                              QList<osmscout::RouteStep>{},
                              osmscout::Way{}};

  REQUIRE(route.waypointCount() == 0);
  REQUIRE(route.waypoints().isEmpty());
  REQUIRE(route.getWaypoint(0) == nullptr);
}

TEST_CASE("Waypoint signals use registered metatypes")
{
  // Exercises the production registrations: a queued connection resolves each parameter
  // by the exact name moc recorded, so those names must be registered.
  Application();
  osmscout::OSMScoutQt::RegisterQmlTypes();

  RequireSignalParameterTypesRegistered(osmscout::RoutingListModel::staticMetaObject,
                                        "routeRequestWithWaypoints");
  RequireSignalParameterTypesRegistered(osmscout::NavigationModule::staticMetaObject,
                                        "rerouteRequestWithWaypoints");
  RequireSignalParameterTypesRegistered(osmscout::NavigationModule::staticMetaObject,
                                        "waypointReached");
}

TEST_CASE("QML reads the waypoint surface of the route object")
{
  // A QML engine needs an application instance. The other cases need none.
  Application();

  QList<osmscout::QtRouteData::Waypoint> waypoints;
  waypoints.append(MakeWaypoint("Fuel", 51.5, 14.5, 51.5001, 1200.0));

  osmscout::QtRouteData route{osmscout::RouteDescription{},
                              QList<osmscout::RouteStep>{},
                              osmscout::Way{},
                              std::move(waypoints)};

  QQmlEngine engine;
  engine.rootContext()->setContextProperty("route", &route);

  QQmlComponent component(&engine);
  component.setData(
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                    "import QtQml\n"
#else
                    "import QtQml 2.0\n"
#endif
                    "QtObject {\n"
                    "  property int count: route.waypointCount\n"
                    "  property string label: route.getWaypoint(0).label\n"
                    "  property double lat: route.getWaypoint(0).lat\n"
                    "}\n",
                    QUrl());

  REQUIRE(component.isReady());

  std::unique_ptr<QObject> object(component.create());

  REQUIRE(object != nullptr);
  REQUIRE(object->property("count").toInt() == 1);
  REQUIRE(object->property("label").toString() == QString("Fuel"));
  REQUIRE(object->property("lat").toDouble() == 51.5);
}
