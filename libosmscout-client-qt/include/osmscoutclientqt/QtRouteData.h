#ifndef OSMSCOUT_CLIENT_QT_QTROUTEDATA_H
#define OSMSCOUT_CLIENT_QT_QTROUTEDATA_H

/*
 OSMScout - a Qt backend for libosmscout and libosmscout-map
 Copyright (C) 2010 Tim Teulings
 Copyright (C) 2018 Lukas Karas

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

#include <osmscout/Way.h>

#include <osmscoutclientqt/LocationEntry.h>
#include <osmscoutclientqt/RouteStep.h>
#include <osmscout/routing/RouteDescription.h>

#include <osmscoutclientqt/ClientQtImportExport.h>

#include <QObject>

namespace osmscout {

/**
 * Representation of computed route
 *
 * \ingroup QtAPI
 */
class OSMSCOUT_CLIENT_QT_API QtRouteData : public QObject {
  Q_OBJECT
  Q_PROPERTY(int waypointCount READ waypointCount CONSTANT)

public:
  /**
   * A requested intermediate stop. Plain snapshot data: the shared route data must stay
   * immutable and must not hold QObjects that are read from different threads.
   */
  struct OSMSCOUT_CLIENT_QT_API Waypoint {
    LocationInfo::Type             type{LocationInfo::Type::typeNone};
    QString                        label;
    QString                        altName;
    QString                        objectType;
    QList<AdminRegionInfoRef>      adminRegionList;
    QString                        database;
    QList<osmscout::ObjectFileRef> references;
    osmscout::GeoCoord             originalCoord;  //!< as requested
    osmscout::GeoCoord             coord;          //!< snapped route-node coordinate
    osmscout::GeoBox               bbox;
    osmscout::Distance             distanceFromStart;

    /**
     * New LocationEntry (no parent) rebuilt from this snapshot; caller/QML owns it.
     */
    QObject* createLocationEntry() const;
  };

private:
  // Main route data. It may be shared from multiple QtRouteData instances, we have to keep it immutable
  struct PrivateData{
    osmscout::RouteDescription routeDescription;
    QList<RouteStep>           routeSteps;
    osmscout::Way              routeWay;
    QList<Waypoint>            waypoints;
  };
  using PrivateDataRef = std::shared_ptr<PrivateData>;

  PrivateDataRef data;

public:
  explicit QtRouteData(QObject* parent=nullptr): QObject(parent) {};
  //! copy constructor, Qt ownership is copied
  QtRouteData(const QtRouteData &other);

  QtRouteData(osmscout::RouteDescription &&routeDescription,
              QList<RouteStep> &&routeSteps,
              osmscout::Way &&routeWay,
              QObject* parent=nullptr);

  QtRouteData(osmscout::RouteDescription &&routeDescription,
              QList<RouteStep> &&routeSteps,
              osmscout::Way &&routeWay,
              QList<Waypoint> &&waypoints,
              QObject* parent=nullptr);

  QtRouteData(QtRouteData &&) = delete;
  ~QtRouteData() override = default;

  QtRouteData& operator=(const QtRouteData&);
  QtRouteData& operator=(const QtRouteData&&) = delete;

  explicit operator bool() const {
    return (bool)data;
  };

  void clear();

  osmscout::Way routeWayCopy() const;
  const osmscout::Way& routeWay() const;

  const QList<RouteStep>& routeSteps() const;
  const osmscout::RouteDescription& routeDescription() const;

  /**
   * Number of intermediate stops carried by the route.
   */
  int waypointCount() const;

  /**
   * The intermediate stops in route order.
   */
  const QList<Waypoint>& waypoints() const;

  /**
   * A new LocationEntry for the stop at index, or nullptr when the index is out of range.
   */
  Q_INVOKABLE QObject* getWaypoint(int index) const;
};

}

#endif //OSMSCOUT_CLIENT_QT_QTROUTEDATA_H
