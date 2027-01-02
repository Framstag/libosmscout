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

#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "route_target.h"

TEST_CASE("The approach of a target that is the snapped node is zero")
{
  REQUIRE(naviveylin::RouteTargetApproachMeters(52.5,13.4,52.5,13.4)==0.0);
}

TEST_CASE("The target approach is the great-circle length between the two positions")
{
  const double northSouth=naviveylin::RouteTargetApproachMeters(52.5,13.4,52.6,13.4);
  REQUIRE(northSouth>11000.0);
  REQUIRE(northSouth<11200.0);
  REQUIRE(naviveylin::RouteTargetApproachMeters(52.6,13.4,52.5,13.4)==northSouth);

  const double atEquator=naviveylin::RouteTargetApproachMeters(0.0,13.4,0.0,13.5);
  const double atSixty=naviveylin::RouteTargetApproachMeters(60.0,13.4,60.0,13.5);
  REQUIRE(atSixty>atEquator*0.49);
  REQUIRE(atSixty<atEquator*0.51);
}

TEST_CASE("A target inside the snap tolerance is not appended")
{
  REQUIRE_FALSE(naviveylin::ShouldAppendRouteTarget(0.0));
  REQUIRE_FALSE(naviveylin::ShouldAppendRouteTarget(0.4));
  REQUIRE_FALSE(naviveylin::ShouldAppendRouteTarget(naviveylin::kRouteTargetSnapToleranceMeters));
  REQUIRE(naviveylin::ShouldAppendRouteTarget(1.5));
  REQUIRE(naviveylin::ShouldAppendRouteTarget(198.0));
}

TEST_CASE("A target that is not a position has no approach")
{
  REQUIRE(naviveylin::RouteTargetApproachMeters(std::nan(""),13.4,52.5,13.4)==0.0);
  REQUIRE(naviveylin::RouteTargetApproachMeters(52.5,13.4,52.5,INFINITY)==0.0);
  REQUIRE_FALSE(naviveylin::ShouldAppendRouteTarget(
    naviveylin::RouteTargetApproachMeters(std::nan(""),13.4,52.5,13.4)));
}

TEST_CASE("The target offset is added to the last node and the route total")
{
  const double approach=200.0;
  REQUIRE(naviveylin::RouteTargetNodeDistanceMeters(0.0,approach)==200.0);
  REQUIRE(naviveylin::RouteTargetNodeDistanceMeters(350.0,approach)==550.0);
  REQUIRE(naviveylin::RouteTargetNodeDistanceMeters(72000.0,approach)==72200.0);
  REQUIRE(naviveylin::RouteTargetNodeDistanceMeters(350.0,0.0)==350.0);
}
