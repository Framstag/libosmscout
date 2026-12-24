/*
 OSMScout - a Qt backend for libosmscout and libosmscout-map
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

#include <osmscoutclientqt/LookupModule.h>


#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

#include <QPolygonF>

#include <osmscout/feature/AdminLevelFeature.h>

#include <osmscoutclientqt/OSMScoutQt.h>

namespace osmscout {

LookupModule::LookupModule(QThread *thread,DBThreadRef dbThread):
  QObject(),
  thread(thread),
  dbThread(dbThread),
  loadJob(nullptr)
{
  dbThread->databaseLoadFinished.Connect(dbLoadedSlot);
}

LookupModule::~LookupModule()
{
  if (thread!=QThread::currentThread()){
    qWarning() << "Destroy" << this << "from non incorrect thread;" << thread << "!=" << QThread::currentThread();
  }
  if (thread!=nullptr){
    thread->quit();
  }
}

void LookupModule::requestObjectsOnView(const MapViewStruct &view,
                                        const QRectF &filterRectangle)
{
  // setup projection for data lookup
  osmscout::MercatorProjection lookupProjection;
  lookupProjection.Set(view.coord,  0, view.magnification, view.dpi, view.width*1.5, view.height*1.5);
  lookupProjection.SetLinearInterpolationUsage(view.magnification.GetLevel() >= 10);

  if (loadJob!=nullptr){
    delete loadJob;
  }

  unsigned long maximumAreaLevel=4;
  if (view.magnification.GetLevel() >= 15) {
    maximumAreaLevel=6;
  }

  loadJob=new DBLoadJob(lookupProjection,maximumAreaLevel,/* lowZoomOptimization */ true);
  this->view=view;
  this->filterRectangle=filterRectangle;

  connect(loadJob, &DBLoadJob::databaseLoaded,
          this, &LookupModule::onDatabaseLoaded);
  connect(loadJob, &DBLoadJob::finished,
          this, &LookupModule::onLoadJobFinished);

  dbThread->RunJob(std::bind(&DBLoadJob::Run, loadJob, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
}

void LookupModule::addObjectInfo(QList<ObjectInfo> &objectList, // output
                                 const NodeRef &n,
                                 const std::map<ObjectFileRef,LocationDescriptionService::ReverseLookupResult> &reverseLookupMap,
                                 const DBInstanceRef &db,
                                 std::map<osmscout::FileOffset,osmscout::AdminRegionRef> &regionMap)
{
  std::vector<osmscout::Point> nodes;
  nodes.emplace_back(0, n->GetCoords());
  addObjectInfo(objectList,
                "node",
                n->GetObjectFileRef(),
                nodes,
                n->GetCoords(),
                n,
                reverseLookupMap,
                db,
                regionMap);
}

void LookupModule::addObjectInfo(QList<ObjectInfo> &objectList, // output
                                 const WayRef &w,
                                 const std::map<ObjectFileRef,LocationDescriptionService::ReverseLookupResult> &reverseLookupMap,
                                 const DBInstanceRef &db,
                                 std::map<osmscout::FileOffset,osmscout::AdminRegionRef> &regionMap)
{
  addObjectInfo(objectList,
                "way",
                w->GetObjectFileRef(),
                w->nodes,
                w->GetBoundingBox().GetCenter(),
                w,
                reverseLookupMap,
                db,
                regionMap);
}

void LookupModule::addObjectInfo(QList<ObjectInfo> &objectList, // output
                                 const AreaRef &a,
                                 const std::map<ObjectFileRef,LocationDescriptionService::ReverseLookupResult> &reverseLookupMap,
                                 const DBInstanceRef &db,
                                 std::map<osmscout::FileOffset,osmscout::AdminRegionRef> &regionMap,
                                 const std::optional<std::vector<bool>> &selectedRings)
{
  for (size_t ringIdx=0; ringIdx<a->rings.size(); ringIdx++) {
    if (selectedRings && !(*selectedRings)[ringIdx]) {
      continue;
    }
    const auto &ring=a->rings[ringIdx];
    TypeInfoRef type=a->GetRingType(ring);
    if (type->GetIgnore()) {
      continue;
    }
    // Master ring don't contain nodes! Use intersection of all outer rings instead
    osmscout::GeoBox bbox=(ring.nodes.empty() ? a->GetBoundingBox() : ring.GetBoundingBox());

    addObjectInfo(objectList,
                  "area",
                  a->GetObjectFileRef(),
                  ring.nodes,
                  bbox.GetCenter(),
                  type,
                  ring.GetFeatureValueBuffer(),
                  reverseLookupMap,
                  db,
                  regionMap);
  }
}


void LookupModule::requestObjects(const LocationEntry &entry, bool reverseLookupAddresses)
{
  QList<ObjectInfo> objectList;

  dbThread->RunSynchronousJob(
    [&](const std::list<DBInstanceRef> &databases){
      for (const auto &db:databases) {
        if (QString::fromStdString(db->path)==entry.getDatabase()){

          std::set<osmscout::FileOffset>         areaOffsets;
          std::set<osmscout::FileOffset>         wayOffsets;
          std::set<osmscout::FileOffset>         nodeOffsets;

          for (const osmscout::ObjectFileRef &ref: entry.getReferences()){
            switch (ref.type){
              case osmscout::RefType::refArea:
                areaOffsets.insert(ref.offset);
                break;
              case osmscout::RefType::refWay:
                wayOffsets.insert(ref.offset);
                break;
              case osmscout::RefType::refNode:
                nodeOffsets.insert(ref.offset);
                break;
              default:
                break;
            }
          }

          qDebug() << "Lookup objects for location entry" << entry.getLabel() << ":"
                   << areaOffsets.size() << wayOffsets.size() << nodeOffsets.size()
                   << "(areas, ways, nodes) in db" << entry.getDatabase();

          MapData mapData;

          auto database=db->GetDatabase();
          database->GetAreasByOffset(areaOffsets, mapData.areas);
          database->GetWaysByOffset(wayOffsets, mapData.ways);
          database->GetNodesByOffset(nodeOffsets, mapData.nodes);

          std::map<ObjectFileRef,LocationDescriptionService::ReverseLookupResult> reverseLookupMap;
          std::map<osmscout::FileOffset,osmscout::AdminRegionRef> regionMap;
          if (reverseLookupAddresses) {
            std::list<ObjectFileRef> objects;
            objects.insert(objects.begin(), entry.getReferences().cbegin(), entry.getReferences().cend());
            std::list<LocationDescriptionService::ReverseLookupResult> reverseLookupResult;
            db->GetLocationDescriptionService()->ReverseLookupObjects(objects, reverseLookupResult);
            for (const auto &res:reverseLookupResult){
              reverseLookupMap[res.object]=res;
            }
          }

          for (auto const &n:mapData.nodes){
            addObjectInfo(objectList,n,reverseLookupMap,db,regionMap);
          }

          //std::cout << "ways:  " << d.ways.size() << std::endl;
          for (auto const &w:mapData.ways){
            addObjectInfo(objectList,w,reverseLookupMap,db,regionMap);
          }

          //std::cout << "areas: " << d.areas.size() << std::endl;
          for (auto const &a:mapData.areas){
            addObjectInfo(objectList,a,reverseLookupMap,db,regionMap);
          }
        }
      }
    }
  );
  objectList.size();
  emit objectsLoaded(entry, objectList);
}

namespace {

double DistanceToScreenSegment(const QPointF &p, const QPointF &a, const QPointF &b)
{
  QPointF ab=b-a;
  double lengthSquare=ab.x()*ab.x()+ab.y()*ab.y();
  double r=0.0;
  if (lengthSquare>0.0) {
    QPointF ap=p-a;
    r=std::clamp((ap.x()*ab.x()+ap.y()*ab.y())/lengthSquare, 0.0, 1.0);
  }
  QPointF d=p-(a+ab*r);
  return std::hypot(d.x(), d.y());
}

QPolygonF ToScreenPolygon(const osmscout::MercatorProjection &projection,
                          const std::vector<osmscout::Point> &nodes)
{
  QPolygonF polygon;
  polygon.reserve(static_cast<qsizetype>(nodes.size()));
  for (const auto &node:nodes) {
    osmscout::Vertex2D pos;
    projection.GeoToPixel(node.GetCoord(), pos);
    polygon << QPointF(pos.GetX(), pos.GetY());
  }
  return polygon;
}

// distance of the point to the polyline, or to the closed polygon outline
double DistanceToScreenPath(const QPointF &p, const QPolygonF &path, bool closed)
{
  if (path.isEmpty()) {
    return std::numeric_limits<double>::infinity();
  }
  double distance=std::hypot(p.x()-path[0].x(), p.y()-path[0].y());
  for (qsizetype i=1; i<path.size(); i++) {
    distance=std::min(distance, DistanceToScreenSegment(p, path[i-1], path[i]));
  }
  if (closed && path.size()>2) {
    distance=std::min(distance, DistanceToScreenSegment(p, path.back(), path.front()));
  }
  return distance;
}

// Bounding box may be skipped, when it is farther from the point than tolerance.
bool IsNearScreenBox(const osmscout::MercatorProjection &projection,
                     const osmscout::GeoBox &bbox,
                     const QPointF &p,
                     double tolerance)
{
  osmscout::Vertex2D a;
  osmscout::Vertex2D b;
  projection.GeoToPixel(bbox.GetMinCoord(), a);
  projection.GeoToPixel(bbox.GetMaxCoord(), b);
  QRectF rect(QPointF(std::min(a.GetX(), b.GetX()), std::min(a.GetY(), b.GetY())),
              QPointF(std::max(a.GetX(), b.GetX()), std::max(a.GetY(), b.GetY())));
  return rect.adjusted(-tolerance, -tolerance, tolerance, tolerance).contains(p);
}

}

void LookupModule::filterObjectInView(const osmscout::MapData &mapData,
                                      QList<ObjectInfo> &objectList)
{
  osmscout::MercatorProjection projection;
  projection.Set(view.coord, /* angle */ 0, view.magnification, view.dpi, view.width, view.height);
  projection.SetLinearInterpolationUsage(view.magnification.GetLevel() >= 10);

  // filter rectangle is a square around the cursor
  const QPointF cursor=filterRectangle.center();
  const double tolerance=filterRectangle.width()/2;

  // TODO: add reverse lookup for objects on the view
  std::map<ObjectFileRef,LocationDescriptionService::ReverseLookupResult> reverseLookupMap;
  std::map<osmscout::FileOffset,osmscout::AdminRegionRef> regionMap;
  DBInstanceRef db;

  for (auto const &n:mapData.nodes){
    osmscout::Vertex2D screenPos;
    projection.GeoToPixel(n->GetCoords(),
                          screenPos);
    if (std::hypot(screenPos.GetX()-cursor.x(), screenPos.GetY()-cursor.y())<=tolerance){
      addObjectInfo(objectList, n, reverseLookupMap, db, regionMap);
    }
  }

  for (auto const &w:mapData.ways){
    if (!IsNearScreenBox(projection, w->GetBoundingBox(), cursor, tolerance)) {
      continue;
    }
    if (DistanceToScreenPath(cursor, ToScreenPolygon(projection, w->nodes), /* closed */ false)<=tolerance){
      addObjectInfo(objectList, w, reverseLookupMap, db, regionMap);
    }
  }

  for (auto const &a:mapData.areas){
    if (!IsNearScreenBox(projection, a->GetBoundingBox(), cursor, tolerance)) {
      continue;
    }

    std::vector<QPolygonF> polygons;
    polygons.reserve(a->rings.size());
    for (const auto &ring:a->rings) {
      polygons.push_back(ToScreenPolygon(projection, ring.nodes));
    }

    std::vector<bool> selectedRings(a->rings.size(), false);
    bool anyRingSelected=false;
    for (size_t i=0; i<a->rings.size(); i++) {
      const auto &ring=a->rings[i];
      if (ring.IsMaster() || polygons[i].isEmpty()) {
        continue;
      }

      if (DistanceToScreenPath(cursor, polygons[i], /* closed */ true)<=tolerance) {
        selectedRings[i]=true;
      } else if (polygons[i].containsPoint(cursor, Qt::OddEvenFill)) {
        // the ring covers the cursor unless it is clipped by some of its direct inner rings
        bool clipped=false;
        a->VisitClippingRings(i, [&](size_t j, const osmscout::Area::Ring&, const osmscout::TypeInfoRef&) {
          clipped=clipped || polygons[j].containsPoint(cursor, Qt::OddEvenFill);
          return false;
        });
        selectedRings[i]=!clipped;
      }
      anyRingSelected=anyRingSelected || selectedRings[i];
    }

    if (!anyRingSelected) {
      continue;
    }
    // master ring carries type of the whole (multipolygon) object
    for (size_t i=0; i<a->rings.size(); i++) {
      if (a->rings[i].IsMaster()) {
        selectedRings[i]=true;
      }
    }
    addObjectInfo(objectList, a, reverseLookupMap, db, regionMap, selectedRings);
  }
}

void LookupModule::onDatabaseLoaded(QString dbPath,QList<osmscout::TileRef> tiles)
{
  osmscout::MapData data;
  QList<ObjectInfo> objectList;
  loadJob->AddTileDataToMapData(dbPath,tiles,data);
  filterObjectInView(data,objectList);
  emit viewObjectsLoaded(view, objectList);
}

void LookupModule::onLoadJobFinished(QMap<QString,QMap<osmscout::TileKey,osmscout::TileRef>> /*tiles*/)
{
  emit viewObjectsLoaded(view, QList<ObjectInfo>());
}

void LookupModule::requestLocationDescription(const osmscout::GeoCoord location)
{
  QMutexLocker locker(&mutex);
  OSMScoutQt::GetInstance().GetDBThread()->RunSynchronousJob(
    [this,location](const std::list<DBInstanceRef> &databases){
      for (auto db:databases){
        osmscout::LocationDescription description;
        osmscout::GeoBox dbBox=db->GetDBGeoBox();
        if (!dbBox.Includes(location)){
          continue;
        }

        std::map<osmscout::FileOffset,osmscout::AdminRegionRef> regionMap;
        if (!db->GetLocationDescriptionService()->DescribeLocationByAddress(location, description)) {
          osmscout::log.Error() << "Error during generation of location description";
          continue;
        }

        if (description.GetAtAddressDescription()){
          auto place = description.GetAtAddressDescription()->GetPlace();
          emit locationDescription(location, QString::fromStdString(db->path), description,
                                   BuildAdminRegionList(db, place.GetAdminRegion(), regionMap));
        }

        if (!db->GetLocationDescriptionService()->DescribeLocationByPOI(location, description)) {
          osmscout::log.Error() << "Error during generation of location description";
          continue;
        }

        if (description.GetAtPOIDescription()){
          auto place = description.GetAtPOIDescription()->GetPlace();
          emit locationDescription(location, QString::fromStdString(db->path), description,
                                   BuildAdminRegionList(db, place.GetAdminRegion(), regionMap));
        }
      }

      emit locationDescriptionFinished(location);
    }
  );
}

AdminRegionInfoRef LookupModule::buildAdminRegionInfo(const DBInstanceRef &db,
                                                      const osmscout::AdminRegionRef &region){

  AdminRegionInfoRef info=std::make_shared<AdminRegionInfo>();
  info->adminRegion=region;
  info->adminLevel=-1;

  if (!db) {
    return info;
  }

  info->database=db->path;

  // read admin region features
  auto database=db->GetDatabase();
  osmscout::TypeConfigRef typeConfig=database->GetTypeConfig();
  osmscout::FeatureValueReader<osmscout::AdminLevelFeature,osmscout::AdminLevelFeatureValue> adminLevelReader(*typeConfig);

  osmscout::FeatureValueBufferRef objectFeatureBuff;
  osmscout::NodeRef               node;
  osmscout::WayRef                way;
  osmscout::AreaRef               area;

  osmscout::AdminLevelFeatureValue *adminLevelValue=nullptr;

  switch (region->object.GetType()){
    case osmscout::refNode:
      if (database->GetNodeByOffset(region->object.GetFileOffset(), node)) {
        adminLevelValue=adminLevelReader.GetValue(node->GetFeatureValueBuffer());
        info->type=node->GetType()->GetName();
      }
      break;
    case osmscout::refWay:
      if (database->GetWayByOffset(region->object.GetFileOffset(), way)) {
        adminLevelValue=adminLevelReader.GetValue(way->GetFeatureValueBuffer());
        info->type=way->GetType()->GetName();
      }
      break;
    case osmscout::refArea:
      if (database->GetAreaByOffset(region->object.GetFileOffset(), area)) {
        adminLevelValue=adminLevelReader.GetValue(area->GetFeatureValueBuffer());
        info->type=area->GetType()->GetName();
      }
      break;
    case osmscout::refNone:
    default:
      /* do nothing */
      break;
  }

  if (adminLevelValue!=nullptr) {
    info->adminLevel = (int) adminLevelValue->GetAdminLevel();
  }

  return info;
}

void LookupModule::requestRegionLookup(const osmscout::GeoCoord location) {
  QMutexLocker locker(&mutex);

  OSMScoutQt::GetInstance().GetDBThread()->RunSynchronousJob(
    [this,location](const std::list<DBInstanceRef> &databases) {
      for (auto db:databases) {
        osmscout::GeoBox dbBox=db->GetDBGeoBox();
        if (!dbBox.Includes(location)){
          continue;
        }

        std::list<osmscout::LocationDescriptionService::ReverseLookupResult> result;

        if (db->GetLocationDescriptionService()->ReverseLookupRegion(location,result)){
          std::map<osmscout::FileOffset,AdminRegionInfoRef> adminRegionMap=adminRegionCache[QString::fromStdString(db->path)];
          AdminRegionInfoRef bottomAdminRegion; // admin region with highest admin level

          for (const auto &entry:result) {
            if (entry.adminRegion) {
              AdminRegionInfoRef adminRegionInfo;
              auto it=adminRegionMap.find(entry.adminRegion->dataOffset);
              if (it!=adminRegionMap.end()){
                adminRegionInfo=it->second;
              }else {
                adminRegionInfo=buildAdminRegionInfo(db, entry.adminRegion);
                adminRegionMap[entry.adminRegion->regionOffset]=adminRegionInfo;
              }
              if (bottomAdminRegion){
                if (adminRegionInfo->adminLevel > bottomAdminRegion->adminLevel){
                  bottomAdminRegion=adminRegionInfo;
                }
              }else{
                bottomAdminRegion=adminRegionInfo;
              }
            }
          }

          if (bottomAdminRegion) {
            QList<AdminRegionInfoRef> adminRegionList=BuildAdminRegionInfoList(bottomAdminRegion,
                                                                               adminRegionMap);

            // std::cout << "Region list:" << std::endl;
            // for (const auto &region:adminRegionList) {
            //   std::cout << "  " << region->adminLevel << ": " << region->name.toStdString() << std::endl;
            // }
            emit locationAdminRegions(location,
                                      adminRegionList);
          }
          adminRegionCache[QString::fromStdString(db->path)]=adminRegionMap;
        }
      }
    }
  );

  emit locationAdminRegionFinished(location);
}

QList<AdminRegionInfoRef> LookupModule::BuildAdminRegionInfoList(AdminRegionInfoRef &bottom,
                                                                 std::map<osmscout::FileOffset,AdminRegionInfoRef> &regionInfoMap){
  QList<AdminRegionInfoRef> result;
  result << bottom;
  osmscout::AdminRegionRef top=bottom->adminRegion;
  while (top && top->parentRegionOffset!=0){
    auto it=regionInfoMap.find(top->parentRegionOffset);
    if (it!=regionInfoMap.end()){
      result << it->second;
      top=it->second->adminRegion;
    }else{
      // we are expecting that we have admin region chain in cache
      osmscout::log.Warn() << "Admin region " << top->parentRegionOffset << " is not in cache!";
      top.reset();
    }
  }
  return result;
}

QList<AdminRegionInfoRef> LookupModule::BuildAdminRegionList(const DBInstanceRef &db,
                                                             const osmscout::AdminRegionRef& adminRegion,
                                                             std::map<osmscout::FileOffset,osmscout::AdminRegionRef> &regionMap)
{
  if (!adminRegion){
    return QList<AdminRegionInfoRef>();
  }

  QList<AdminRegionInfoRef> list;
  if (db) {
    db->GetLocationService()->ResolveAdminRegionHierachie(adminRegion, regionMap);
  }

  list << buildAdminRegionInfo(db, adminRegion);
  osmscout::FileOffset parentOffset = adminRegion->parentRegionOffset;
  while (parentOffset != 0){
    const auto &it = regionMap.find(parentOffset);
    if (it==regionMap.end()) {
      break;
    }
    const osmscout::AdminRegionRef region=it->second;
    list << buildAdminRegionInfo(db, region);
    parentOffset = region->parentRegionOffset;
  }
  return list;
}

QStringList LookupModule::AdminRegionNames(const QList<AdminRegionInfoRef> &regionList, bool useAltNames)
{
  QStringList result;

  QString previousName;
  QString name;
  for (const auto &region: regionList) {
    name = QString::fromStdString( (useAltNames && !region->altName().empty()) ? region->altName() : region->name());
    if (previousName != name) {
      result << name;
      previousName = name;
    }
  }
  return result;
}

QStringList LookupModule::IndexedAdminRegionNames(const QList<AdminRegionInfoRef> &regionList, bool useAltNames)
{
  QStringList result;
  result.reserve(12);
  for (int i=0; i<=11; i++) {
    result << "";
  }
  for (const auto &region:regionList) {
    if (region->adminLevel >= 0 && region->adminLevel < result.size()) {
      result[region->adminLevel] = QString::fromStdString((useAltNames && !region->altName().empty()) ? region->altName() : region->name());
    }
  }
  return result;
}

}
