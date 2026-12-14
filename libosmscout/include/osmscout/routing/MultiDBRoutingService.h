#ifndef OSMSCOUT_MULTIDBROUTINGSERVICE_H
#define OSMSCOUT_MULTIDBROUTINGSERVICE_H

/*
  This source is part of the libosmscout library
  Copyright (C) 2016  Tim Teulings
  Copyright (C) 2017  Lukas Karas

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

#include <osmscout/Pixel.h>

#include <osmscout/routing/AbstractRoutingService.h>
#include <osmscout/routing/SimpleRoutingService.h>
#include <osmscout/routing/DBFileOffset.h>
#include <osmscout/routing/RoutePostprocessor.h>
#include <osmscout/routing/RoutingDB.h>

namespace osmscout {

  /**
   * \ingroup Routing
   *
   * Util class for routing cross databases
   */
  class OSMSCOUT_API MultiDBRoutingService CLASS_FINAL : public AbstractRoutingService<MultiDBRoutingState>
  {
  private:
    struct DatabaseHandle CLASS_FINAL
    {
      DatabaseId              dbId;            //<! Numeric id of the db (also index to the handles array)
      DatabaseRef             database;        //<! Object db
      RoutingDatabaseRef      routingDatabase; //<! Routing db
      SimpleRoutingServiceRef router;          //<! Simple router for the given db
      RoutingProfileRef       profile;         //<! Profile for the given db
    };

  public:
    using RoutingProfileBuilder = std::function<RoutingProfileRef (const DatabaseRef &)>;

  private:
    std::vector<DatabaseHandle> handles;
    bool                        isOpen=false;

  private:
    Vehicle GetVehicle(const MultiDBRoutingState& state) override;

    bool CanUseForward(const MultiDBRoutingState& state,
                       const DatabaseId& database,
                       const WayRef& way) override;

    bool CanUseBackward(const MultiDBRoutingState& state,
                        const DatabaseId& database,
                        const WayRef& way) override;

    double GetCosts(const MultiDBRoutingState& state,
                    DatabaseId databaseId,
                    const RouteNode& routeNode,
                    size_t inPathIndex,
                    size_t outPathIndex) override;

    double GetCosts(const MultiDBRoutingState& state,
                    DatabaseId database,
                    const WayRef &way,
                    const Distance &wayLength) override;

    double GetUTurnCost(const MultiDBRoutingState& state, const DatabaseId databaseId) override;

    double GetEstimateCosts(const MultiDBRoutingState& state,
                            DatabaseId database,
                            const Distance &targetDistance) override;

    double GetCostLimit(const MultiDBRoutingState& state,
                        DatabaseId database,
                        const Distance &targetDistance) override;

    std::string GetCostString(const MultiDBRoutingState& profile,
                              DatabaseId database,
                              double cost) const override;

    bool GetRouteNodes(const std::set<DBId> &routeNodeIds,
                       std::unordered_map<DBId,RouteNodeRef> &routeNodeMap) override;

    bool GetRouteNode(const DBId &id,
                      RouteNodeRef &node) override;

    bool GetWayByOffset(const DBFileOffset &offset,
                        WayRef &way) override;

    bool GetWaysByOffset(const std::set<DBFileOffset> &wayOffsets,
                         std::unordered_map<DBFileOffset,WayRef> &wayMap) override;

    bool GetAreaByOffset(const DBFileOffset &offset,
                         AreaRef &area) override;

    bool GetAreasByOffset(const std::set<DBFileOffset> &areaOffsets,
                          std::unordered_map<DBFileOffset,AreaRef> &areaMap) override;

    bool ResolveRouteDataJunctions(RouteData& route) override;

    std::vector<DBId> GetNodeTwins(const MultiDBRoutingState& state,
                                   DatabaseId database,
                                   Id id) override;

    bool CanUse(const MultiDBRoutingState& state,
                DatabaseId databaseId,
                const RouteNode& routeNode,
                size_t pathIndex) override;

  public:
    MultiDBRoutingService(const RouterParameter& parameter,
                          const std::vector<DatabaseRef> &databases);
    ~MultiDBRoutingService() override;

    bool Open(RoutingProfileBuilder routingProfileBuilder);

    void Close();

    /**
     * Return first usable routable node from given object references.
     *
     * @param dbId
     *      ID of db where objects exists.
     * @param refs
     *      References to possible routable objects
     * @return routable node on object (way)
     */
    RoutePositionResult GetRoutableNode(const DatabaseId &dbId, const std::vector<ObjectFileRef> &refs);

    RoutePositionResult GetClosestRoutableNode(const GeoCoord &coord,
                                               const Distance &radius=Kilometers(1)) const;

    /**
     * The closest routable way the position can be attached to **for the given end of a route**.
     *
     * Each loaded database is asked for a way its position can be attached to, and the closest of
     * those candidates wins -- a way that cannot carry the position for this end cannot win, so the
     * calculation is not failed by the database whose nearest way happens to be unusable (see
     * SimpleRoutingService::GetClosestRoutableNode). `RouteEndpoint::Unspecified` applies no
     * end-specific restriction and selects exactly what the overload above selects.
     */
    RoutePositionResult GetClosestRoutableNode(const GeoCoord &coord,
                                               const Distance &radius,
                                               RouteEndpoint endpoint) const;

    RoutingResult CalculateRoute(const RoutePosition &start,
                                 const RoutePosition &target,
                                 const std::optional<osmscout::Bearing> &bearing,
                                 const RoutingParameter &parameter);

    /**
     * Calculate a route through the given positions in order:
     * positions[0] (start), positions[1..n-2] (waypoints), positions[n-1] (target).
     *
     * The initial bearing is applied to the first leg only. Consecutive positions that
     * denote the same RoutePosition are skipped defensively; callers that need a stable
     * waypoint mapping should deduplicate beforehand.
     *
     * On success GetSectionLenghts() has (effectivePositions.size()-1) entries. Entry i
     * is the number of RouteData entries appended for leg i, counted after the duplicated
     * boundary entry was removed from all but the final leg. Consequently
     * sum(GetSectionLenghts()) == GetRoute().Entries().size(), and effective position
     * j >= 1 is the combined route node at index sum(GetSectionLenghts()[0..j-1]).
     *
     * Progress is reported as a global fraction across all legs.
     */
    RoutingResult CalculateRoute(const std::vector<RoutePosition>& positions,
                                 const std::optional<osmscout::Bearing>& initialBearing,
                                 const RoutingParameter& parameter);

    /**
     * Resolve each coordinate to a routable node (the first with RouteEndpoint::Start,
     * the last with RouteEndpoint::Target, the rest with RouteEndpoint::Unspecified)
     * and calculate a route through them. The list must contain start, waypoints and
     * target. Failure to resolve the start, a waypoint or the target is reported as
     * NoStartNode, NoViaNode or NoTargetNode.
     */
    RoutingResult CalculateRoute(const std::vector<osmscout::GeoCoord>& via,
                                 const Distance &radius,
                                 const RoutingParameter& parameter);

    RouteDescriptionResult TransformRouteDataToRouteDescription(const RouteData& data);

    RoutePointsResult TransformRouteDataToPoints(const RouteData& data);

    RouteWayResult TransformRouteDataToWay(const RouteData& data);

    bool PostProcessRouteDescription(RouteDescription &description,
                                     const std::list<RoutePostprocessor::PostprocessorRef> &postprocessors);

    std::map<DatabaseId, std::string> GetDatabaseMapping() const override;

    std::map<DatabaseId, std::string> GetDatabaseCommonLanguageMapping() const override;

    std::optional<DatabaseId> GetDatabaseId(const std::string& databasePath) const;
  };

  //! \ingroup Service
  //! Reference counted reference to an RoutingService instance
  using MultiDBRoutingServiceRef = std::shared_ptr<MultiDBRoutingService>;

}

#endif /* OSMSCOUT_MULTIDBROUTINGSERVICE_H */
