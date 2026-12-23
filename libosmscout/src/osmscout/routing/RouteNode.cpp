/*
  This source is part of the libosmscout library
  Copyright (C) 2009  Tim Teulings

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

#include <osmscout/routing/RouteNode.h>

#include <limits>
#include <tuple>

#include <osmscout/system/Math.h>

namespace osmscout {

  namespace {

    /**
     * The bit in the stored grade byte that records that using the object costs a toll.
     *
     * It is packed into the grade byte only in Read()/Write(): the object variant file carries no version
     * header, so a new field would silently misparse every existing database, while the high bits of the
     * grade byte are free (the grade itself is 1...5). A database written before this signal existed reads
     * back as "no toll information", which is true. In memory the two are separate members.
     */
    constexpr uint8_t TollBit=0x80;

    /**
     * The mask that keeps the grade out of the stored byte.
     */
    constexpr uint8_t GradeMask=0x7F;

    /**
     * The highest grade (SoftGrade), which is what the grade field is guaranteed to hold.
     */
    constexpr uint8_t MaxGrade=5;
  }

  bool ObjectVariantData::operator==(const ObjectVariantData& other) const
  {
    return type==other.type && maxSpeed==other.maxSpeed && grade==other.grade && toll==other.toll;
  }

  bool ObjectVariantData::operator<(const ObjectVariantData& other) const
  {
    if (type->GetIndex()!=other.type->GetIndex()) {
      return type->GetIndex()<other.type->GetIndex();
    }

    return std::tie(maxSpeed, grade, toll) < std::tie(other.maxSpeed, other.grade, other.toll);
  }

  void ObjectVariantData::Read(const TypeConfig& typeConfig,
                               FileScanner& scanner)
  {
    uint32_t typeIndex=scanner.ReadUInt32Number();

    type=typeConfig.GetTypeInfo(typeIndex);

    maxSpeed=scanner.ReadUInt8();

    uint8_t gradeAndToll=scanner.ReadUInt8();

    grade=gradeAndToll & GradeMask;
    toll=(gradeAndToll & TollBit)!=0;
  }

  /**
   * Write the data to the given FileWriter.
   *
   * The toll signal is packed into the high bit of the grade byte, because the file has no version header
   * that could announce a field of its own (see TollBit).
   *
   * @throws IOException
   */
  void ObjectVariantData::Write(FileWriter& writer) const
  {
    assert(grade<=MaxGrade);

    writer.WriteNumber((uint32_t)type->GetIndex());
    writer.Write(maxSpeed);
    writer.Write((uint8_t)(grade | (toll ? TollBit : 0)));
  }

  uint8_t RouteNode::AddObject(const ObjectFileRef& object,
                                uint16_t objectVariantIndex)
  {
    size_t index=0;

    while (index<objects.size() &&
           objects[index].object!=object) {
      index++;
    }

    assert(index<=std::numeric_limits<uint8_t>::max());

    if (index<objects.size()) {
      return (uint8_t)index;
    }

    ObjectData data;

    data.object=object;
    data.objectVariantIndex=objectVariantIndex;

    objects.push_back(data);

    return (uint8_t)index;
  }


  /**
   * Read data from the given FileScanner
   *
   * @throws IOException
   */
  void RouteNode::Read(FileScanner& scanner)
  {
    fileOffset=scanner.GetPos();

    uint8_t  serial=scanner.ReadUInt8();
    GeoCoord coord=scanner.ReadCoord();

    point.Set(serial,coord);

    uint8_t objectCount=scanner.ReadUInt8();
    uint8_t pathCount=scanner.ReadUInt8();
    uint8_t excludesCount=scanner.ReadUInt8();

    objects.resize(objectCount);

    Id previousFileOffset=0;

    for (auto& object : objects) {
      RefType    type;
      FileOffset objectFileOffset=scanner.ReadUInt64Number();

      if (objectFileOffset%2==0) {
        type=refWay;
      }
      else {
        type=refArea;
      }

      objectFileOffset=objectFileOffset/2;

      objectFileOffset+=previousFileOffset;

      object.object.Set(objectFileOffset,type);

      object.objectVariantIndex=scanner.ReadUInt16();

      previousFileOffset=objectFileOffset;
    }

    paths.resize(pathCount);

    for (auto& path : paths) {
      path.id=scanner.ReadUInt64();
      path.objectIndex=scanner.ReadUInt8();
      //scanner.Read(paths[i].bearing);
      path.flags=scanner.ReadUInt8();

      uint32_t distanceValue=scanner.ReadUInt32Number();

      path.distance=Distance::Of<Kilometer>(distanceValue/(1000.0*100.0));
    }

    excludes.resize(excludesCount);
    for (auto& exclude: excludes) {
      exclude.source=scanner.ReadObjectFileRef();
      exclude.targetIndex=scanner.ReadUInt8();
    }
  }

  /**
   * Read data from the given FileScanner
   *
   * @throws IOException
   */
  void RouteNode::Read(const TypeConfig& /*typeConfig*/,
                       FileScanner& scanner)
  {
    Read(scanner);
  }

  /**
   * Write data to the given FileWriter
   *
   * @throws IOException
   */
  void RouteNode::Write(FileWriter& writer) const
  {
    writer.Write(point.GetSerial());
    writer.WriteCoord(point.GetCoord());

    assert(paths.size()<=std::numeric_limits<uint8_t>::max());
    assert(excludes.size()<=std::numeric_limits<uint8_t>::max());

    writer.Write((uint8_t)objects.size());
    writer.Write((uint8_t)paths.size());
    writer.Write((uint8_t)excludes.size());

    Id lastFileOffset=0;

    for (const auto& object : objects) {
      FileOffset offset=object.object.GetFileOffset()-lastFileOffset;

      if (object.object.GetType()==refWay) {
        offset=offset*2;
      }
      else if (object.object.GetType()==refArea) {
        offset=offset*2+1;
      }
      else {
        assert(false);
      }

      writer.WriteNumber(offset);
      writer.Write(object.objectVariantIndex);

      lastFileOffset=object.object.GetFileOffset();
    }

    for (const auto& path : paths) {
      writer.Write(path.id);
      writer.Write(path.objectIndex);
      //writer.Write(paths[i].bearing);
      writer.Write(path.flags);
      writer.WriteNumber((uint32_t)floor(path.distance.As<Kilometer>()*(1000.0*100.0)+0.5));
    }

    for (const auto& exclude : excludes) {
      writer.Write(exclude.source);
      writer.Write(exclude.targetIndex);
    }
  }
}
