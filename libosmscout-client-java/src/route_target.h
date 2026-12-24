/*
 * route_target.h — pure helpers for the position a calculated route publishes its
 * end at (decision for #707, mirroring route_start.h).
 *
 * The router uses the caller's target coordinate only to find a routable node and
 * then discards it: ResolveRoutePosition snaps it, TransformRouteDataToPoints
 * publishes the snapped node's geometry, and the description's last node is that
 * same node. A target that lies off the network therefore published the polyline,
 * the total, the last step and the target pin tens to hundreds of metres from
 * where the caller asked to arrive.
 *
 * The rule here: the published route ends at the requested target. The approach
 * from the snapped node to the requested target becomes the polyline's last
 * segment, it is added to the last description node's cumulative distance (so the
 * last leg, the description total and the step list keep agreeing), and it is added
 * to the published total. A requested target within the snap tolerance is not
 * appended, so an ordinary route publishes the routed geometry unchanged.
 *
 * Dependency-free like route_start.h so it can be unit-tested on the host.
 */
#ifndef NAVIVEYLIN_ROUTE_TARGET_H
#define NAVIVEYLIN_ROUTE_TARGET_H

#include <cmath>
#include <numbers>

namespace naviveylin {

// The snap tolerance, in metres. A requested target at or below this distance from
// the snapped node is treated as being on the network: nothing is appended.
inline constexpr double kRouteTargetSnapToleranceMeters = 1.0;

// Mean Earth radius, in metres — the sphere RouteTargetApproachMeters measures on.
inline constexpr double kRouteTargetEarthRadiusMeters = 6371000.0;

// The great-circle length between two positions, in metres. A non-finite position
// yields 0 so an unusable coordinate cannot append a phantom approach.
inline double RouteTargetApproachMeters(double fromLat, double fromLon,
                                        double toLat, double toLon)
{
  if (!std::isfinite(fromLat) || !std::isfinite(fromLon) ||
      !std::isfinite(toLat) || !std::isfinite(toLon)) {
    return 0.0;
  }

  const double lat1 = fromLat * std::numbers::pi / 180.0;
  const double lat2 = toLat * std::numbers::pi / 180.0;
  const double deltaLat = (toLat - fromLat) * std::numbers::pi / 180.0;
  const double deltaLon = (toLon - fromLon) * std::numbers::pi / 180.0;

  const double sinLat = std::sin(deltaLat / 2.0);
  const double sinLon = std::sin(deltaLon / 2.0);

  double haversine = sinLat * sinLat + std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
  if (haversine > 1.0) {
    haversine = 1.0;
  }

  return 2.0 * kRouteTargetEarthRadiusMeters * std::asin(std::sqrt(haversine));
}

// Whether the approach from the snapped node to the requested target is published
// as the route's last segment. Strictly greater than the tolerance.
inline bool ShouldAppendRouteTarget(double approachMeters)
{
  return approachMeters > kRouteTargetSnapToleranceMeters;
}

// The last description node's cumulative distance after the target approach is
// added (the last leg and the route total both grow by it).
inline double RouteTargetNodeDistanceMeters(double nodeDistanceMeters,
                                            double approachMeters)
{
  return nodeDistanceMeters + approachMeters;
}

} // namespace naviveylin

#endif // NAVIVEYLIN_ROUTE_TARGET_H
