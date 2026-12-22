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
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307  USA
*/

#include <cstdio>

#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <osmscout/TypeConfig.h>

#include <osmscout/routing/RouteNode.h>

#include <osmscout/io/FileScanner.h>
#include <osmscout/io/FileWriter.h>

#include <catch2/catch_test_macros.hpp>

namespace {

  /**
   * The grade byte of a stored object variant, i.e. the last byte of a record.
   *
   * It is the last byte because the record is `WriteNumber(typeIndex), maxSpeed, grade(+toll)`, and the
   * number encoding only varies in length at the front.
   */
  constexpr uint8_t TollBit=0x80;

  osmscout::TypeInfoRef SetupTypeConfig(osmscout::TypeConfig& typeConfig)
  {
    osmscout::TypeInfoRef testType=std::make_shared<osmscout::TypeInfo>("TestType");

    testType->CanRouteFoot(false);
    testType->CanRouteBicycle(false);
    testType->CanRouteCar(true);

    typeConfig.RegisterType(testType);

    return testType;
  }

  std::vector<unsigned char> ReadRawFile(const std::string& filename)
  {
    std::ifstream in(filename, std::ios::binary);

    REQUIRE(in);

    return std::vector<unsigned char>(std::istreambuf_iterator<char>(in),
                                      std::istreambuf_iterator<char>());
  }

  osmscout::ObjectVariantData ReadOne(const osmscout::TypeConfig& typeConfig,
                                      const std::string& filename)
  {
    osmscout::FileScanner      scanner;
    osmscout::ObjectVariantData variant{};

    scanner.Open(filename, osmscout::FileScanner::Normal, false);
    variant.Read(typeConfig, scanner);
    scanner.Close();

    return variant;
  }

}

/**
 * The toll flag and the grade share a byte in the file, but not in memory. Round-trip every combination
 * of grade, maximum speed and toll flag, because a packing mistake shows up as a wrong grade (an
 * out-of-range index into the five-element speed table) or as a lost toll flag.
 */
TEST_CASE("ObjectVariantData round trip preserves type, grade, speed and toll")
{
  const std::string  filename="ObjectVariantDataTestRoundTrip.dat";

  osmscout::TypeConfig   typeConfig;
  osmscout::TypeInfoRef  testType=SetupTypeConfig(typeConfig);
  osmscout::FileWriter   writer;

  std::vector<osmscout::ObjectVariantData> written;

  for (uint8_t grade=1; grade<=5; grade++) {
    for (uint8_t maxSpeed : {0,50,130}) {
      for (bool toll : {false,true}) {
        osmscout::ObjectVariantData variant{};

        variant.type=testType;
        variant.maxSpeed=maxSpeed;
        variant.grade=grade;
        variant.toll=toll;

        written.push_back(variant);
      }
    }
  }

  writer.Open(filename);

  for (const auto& variant : written) {
    variant.Write(writer);
  }

  writer.Close();

  osmscout::FileScanner scanner;

  scanner.Open(filename, osmscout::FileScanner::Normal, false);

  for (const auto& expected : written) {
    osmscout::ObjectVariantData read{};

    read.Read(typeConfig, scanner);

    REQUIRE(read.type->GetName()==expected.type->GetName());
    REQUIRE(read.maxSpeed==expected.maxSpeed);
    REQUIRE(read.grade==expected.grade);
    REQUIRE(read.toll==expected.toll);
  }

  scanner.Close();
}

/**
 * The file format itself: the grade keeps its low bits and the toll takes bit 0x80. Pinned because the
 * object variant file has no version header — an existing database is only read correctly while this
 * layout holds.
 */
TEST_CASE("ObjectVariantData stores the toll in the high bit of the grade byte")
{
  osmscout::TypeConfig   typeConfig;
  osmscout::TypeInfoRef  testType=SetupTypeConfig(typeConfig);

  SECTION("a toll way")
  {
    const std::string          filename="ObjectVariantDataTestToll.dat";
    osmscout::ObjectVariantData variant{};
    osmscout::FileWriter       writer;

    variant.type=testType;
    variant.maxSpeed=80;
    variant.grade=3;
    variant.toll=true;

    writer.Open(filename);
    variant.Write(writer);
    writer.Close();

    std::vector<unsigned char> bytes=ReadRawFile(filename);

    REQUIRE(bytes.size()>=3);
    REQUIRE(bytes[bytes.size()-2]==80);
    REQUIRE(bytes.back()==(3 | TollBit));

    osmscout::ObjectVariantData read=ReadOne(typeConfig, filename);

    REQUIRE(read.grade==3);
    REQUIRE(read.toll);
  }

  SECTION("a free way")
  {
    const std::string          filename="ObjectVariantDataTestFree.dat";
    osmscout::ObjectVariantData variant{};
    osmscout::FileWriter       writer;

    variant.type=testType;
    variant.maxSpeed=80;
    variant.grade=3;
    variant.toll=false;

    writer.Open(filename);
    variant.Write(writer);
    writer.Close();

    std::vector<unsigned char> bytes=ReadRawFile(filename);

    REQUIRE(bytes.size()>=3);
    REQUIRE(bytes.back()==3);

    osmscout::ObjectVariantData read=ReadOne(typeConfig, filename);

    REQUIRE(read.grade==3);
    REQUIRE_FALSE(read.toll);
  }
}

/**
 * A database imported before the toll signal existed carries the plain grade in the grade byte. It must
 * read back as "no toll information" — not as a misparse, and not as a chance toll flag.
 */
TEST_CASE("A database written before the toll signal reads back as no toll")
{
  for (uint8_t grade=1; grade<=5; grade++) {
    const std::string          filename="ObjectVariantDataTestLegacy.dat";
    osmscout::TypeConfig       typeConfig;
    osmscout::TypeInfoRef      testType=SetupTypeConfig(typeConfig);
    osmscout::FileWriter       writer;

    // Exactly what the importer wrote before the toll signal: no bit set in the grade byte.
    writer.Open(filename);
    writer.WriteNumber((uint32_t)testType->GetIndex());
    writer.Write((uint8_t)80);
    writer.Write((uint8_t)grade);
    writer.Close();

    osmscout::ObjectVariantData read=ReadOne(typeConfig, filename);

    REQUIRE(read.maxSpeed==80);
    REQUIRE((unsigned int)read.grade==(unsigned int)grade);
    REQUIRE_FALSE(read.toll);
  }
}

/**
 * The importer keys its lookup table by ObjectVariantData. Two ways that differ only in toll must keep
 * separate entries, or a free way would be priced as a toll way (or the other way round).
 */
TEST_CASE("ObjectVariantData differing only in toll are distinct lookup keys")
{
  osmscout::TypeConfig   typeConfig;
  osmscout::TypeInfoRef  testType=SetupTypeConfig(typeConfig);

  osmscout::ObjectVariantData freeWay{};
  osmscout::ObjectVariantData tollWay{};

  freeWay.type=testType;
  freeWay.maxSpeed=80;
  freeWay.grade=3;
  freeWay.toll=false;

  tollWay=freeWay;
  tollWay.toll=true;

  REQUIRE_FALSE(freeWay==tollWay);
  REQUIRE(freeWay<tollWay);
  REQUIRE_FALSE(tollWay<freeWay);

  std::map<osmscout::ObjectVariantData,uint16_t> routeDataMap;

  routeDataMap[freeWay]=0;
  routeDataMap[tollWay]=1;

  REQUIRE(routeDataMap.size()==2);
  REQUIRE(routeDataMap[freeWay]==0);
  REQUIRE(routeDataMap[tollWay]==1);
}
