#ifndef LIBOSMSCOUT_VOICEINSTRUCTIONAGENT_H
#define LIBOSMSCOUT_VOICEINSTRUCTIONAGENT_H

/*
 This source is part of the libosmscout library
 Copyright (C) 2020  Lukas Karas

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

#include <osmscout/navigation/Engine.h>
#include <osmscout/routing/DBFileOffset.h>
#include <osmscout/util/Distance.h>
#include <osmscout/util/Time.h>
#include <osmscout/lib/CoreImportExport.h>
#include <osmscout/system/Compiler.h>
#include <osmscout/OSMScoutTypes.h>

#include <vector>
#include <string>
#include <optional>
#include <variant>
#include <cstddef>
#include <map>

namespace osmscout {

enum class NavigationVoiceType: int
{
  None = 0,
  VoiceOfMarble = 1,
  TextToSpeech = 2
};

struct OSMSCOUT_API VoiceSetupMessage CLASS_FINAL : public NavigationMessage
{
  NavigationVoiceType type;
  std::string languageCode;

  VoiceSetupMessage(const Timestamp& timestamp, const NavigationVoiceType &type, const std::string &languageCode):
    NavigationMessage(timestamp), type(type), languageCode(languageCode)
  {}
};

struct OSMSCOUT_API SampleVoiceInstructionMessage CLASS_FINAL : public NavigationMessage
{
  enum class VoiceSample {
    After,
    AhExitLeft,
    AhExit,
    AhExitRight,
    AhFerry,
    AhKeepLeft,
    AhKeepRight,
    AhLeftTurn,
    AhRightTurn,
    AhUTurn,
    Arrive,
    BearLeft,
    BearRight,
    Depart,
    GpsFound,
    GpsLost,
    Charge,
    KeepLeft,
    KeepRight,
    LnLeft,
    LnRight,
    Marble,
    Meters,
    MwEnter,
    MwExitLeft,
    MwExit,
    MwExitRight,
    RbBack,
    RbCross,
    RbExit1,
    RbExit2,
    RbExit3,
    RbExit4,
    RbExit5,
    RbExit6,
    RbLeft,
    RbRight,
    RoadEnd,
    RouteCalculated,
    RouteDeviated,
    SharpLeft,
    SharpRight,
    Straight,
    TakeFerry,
    Then,
    TryUTurn,
    TurnLeft,
    TurnRight,
    UTurn,
    Yards,
    Take2ndLeft,
    Take2ndRight,
    Take3rdLeft,
    Take3rdRight,
    Distance50,
    Distance80,
    Distance100,
    Distance200,
    Distance300,
    Distance400,
    Distance500,
    Distance600,
    Distance700,
    Distance800,
  };

  std::vector<VoiceSample> message;

  inline SampleVoiceInstructionMessage(const Timestamp& timestamp, std::vector<VoiceSample> &&message):
    NavigationMessage(timestamp), message(message)
  {}
};

struct OSMSCOUT_API TTSMessage
{
  std::string message;

  /** List of all names used in the message.
   * It is used for proper pronunciation of the names in TTS engines, that support it (e.g. Piper),
   * as the language of the names may be different from the language used by the TTS engine.
   * \note: do not include Refs, like motorway numbers (B1, A40) or exit numbers (42),
   *   it is better to pronounce them in the TTS engine language, than in the name language.
   */
  std::vector<std::string> names;
};

/** Some TTS engines may have high latency, this message signalize that message may be prepared, but not played yet. */
// TODO: Voice instruction agent never emits this message, do we really need it for some TTS engines? Piper is pretty fast.
struct OSMSCOUT_API TTSVoiceInstructionPrepareMessage CLASS_FINAL : public NavigationMessage
{
  TTSMessage message;
  std::optional<std::string> languageOfNames; // optional language code of the names in the message, if available

  inline TTSVoiceInstructionPrepareMessage(const Timestamp& timestamp, TTSMessage &&message, const std::optional<std::string> &languageOfNames):
    NavigationMessage(timestamp), message(std::move(message)), languageOfNames(languageOfNames)
  {}
};

/** This message should be played right away. */
struct OSMSCOUT_API TTSVoiceInstructionMessage CLASS_FINAL : public NavigationMessage
{
  TTSMessage message;
  std::optional<std::string> languageOfNames; // optional language code of the names in the message, if available

  TTSVoiceInstructionMessage(const Timestamp& timestamp,
                             TTSMessage &&message,
                             const std::optional<std::string> &languageOfNames ):
    NavigationMessage(timestamp), message(std::move(message)), languageOfNames(languageOfNames)
  {}
};

struct VoiceMessageStruct
{
  struct LaneSuggestion
  {
    int laneCount;
    int suggestedLaneFrom; // 0-based, from left
    int suggestedLaneTo; // 0-based, from left, inclusive
  };

  enum class OSMSCOUT_API Type: int {
    NoMessage = 0,

    LeaveRoundabout,

    TargetReached,

    SharpLeft,
    TurnLeft,
    StraightOn,
    TurnRight,
    SharpRight,

    MotorwayChange,
    LeaveMotorway,
    LeaveMotorwayRight,
    LeaveMotorwayLeft,

    GpsLost,
    GpsFound,

    Silent,
  };

  Type type{Type::NoMessage};
  Distance distance;

  std::optional<LaneSuggestion> laneSuggestion; // optional lane suggestion for the maneuver

  // type==LeaveRoundabout
  int exitNumber=1; // exit number to leave roundabout, 1-based

  // type==LeaveMotorway*
  std::optional<std::string> exitRef; // optional exit reference for LeaveMotorway*
  std::optional<std::vector<std::string>> destinationNames; // optional name of the destination (town, street...), when not nullopt, vector must not be empty
  std::optional<std::string> destinationRef;
  std::optional<std::string> fromName; // optional ref or name of the motorway we are leaving
  std::optional<std::string> fromRef;
  std::optional<std::string> toName; // optional ref or name of the motorway we are entering
  std::optional<std::string> toRef;
  std::optional<std::string> databaseLanguage;

  VoiceMessageStruct() = default;
  VoiceMessageStruct(const VoiceMessageStruct&) = default;
  VoiceMessageStruct(VoiceMessageStruct &&) = default;

  VoiceMessageStruct(Type type, const Distance &distance):
    type{type}, distance{distance} {}

  ~VoiceMessageStruct() = default;

  VoiceMessageStruct &operator=(const VoiceMessageStruct&) = default;
  VoiceMessageStruct &operator=(VoiceMessageStruct&&) = default;

  explicit operator bool() const
  {
    return type != Type::NoMessage;
  }

  bool operator==(const VoiceMessageStruct &other) const
  {
    return type==other.type &&
          distance==other.distance &&
          exitNumber==other.exitNumber &&
          exitRef==other.exitRef && destinationNames==other.destinationNames &&
          fromName==other.fromName && toName==other.toName;
  }

  bool operator!=(const VoiceMessageStruct &other) const
  {
    return !(*this==other);
  }
};

/** Abstract class for generating template-based messages for TTS engine
 */
class OSMSCOUT_API TTSMessageGenerator
{
public:
  virtual ~TTSMessageGenerator() = default;

  /**
   * Set the language of the generated messages
   * @param languageCode
   * @return true if language is supported
   */
  virtual bool SetLanguage(const std::string &languageCode) = 0;

  /**
   * Set the distance units used for the announced distances.
   */
  virtual void SetUnits(DistanceUnitSystem units) = 0;

  /**
   * Set the current vehicle.
   */
  virtual void SetVehicle(Vehicle vehicle) = 0;

  /**
   * Generate a spoken message for the given maneuver.
   *
   * @param distanceFromStart current position (distance from the route start).
   *        Together with the maneuver distance it defines how far ahead the
   *        maneuver is, which may be announced ("After 300 meters, ...") and
   *        controls the wording (e.g. a short roundabout phrase when close).
   * @param message the maneuver to announce
   * @param then optional following maneuver, only announced when close enough
   * @return the message data for tts engine, or std::nullopt when there is nothing to say
   */
  virtual std::optional<TTSMessage> GenerateMessage(const Distance &distanceFromStart,
                                                    const VoiceMessageStruct &message,
                                                    const VoiceMessageStruct &then) = 0;
};

using TTSMessageGeneratorRef = std::shared_ptr<TTSMessageGenerator>;

class OSMSCOUT_API NoOpTTSMessageGenerator : public TTSMessageGenerator
{
public:
  ~NoOpTTSMessageGenerator() override = default;

  bool SetLanguage([[maybe_unused]] const std::string &languageCode) override
  {
    return false;
  };

  void SetUnits([[maybe_unused]] DistanceUnitSystem units) override
  {
  };

  void SetVehicle([[maybe_unused]] Vehicle vehicle) override
  {
  };

  std::optional<TTSMessage> GenerateMessage([[maybe_unused]] const Distance &distanceFromStart,
                                            [[maybe_unused]] const VoiceMessageStruct &message,
                                            [[maybe_unused]] const VoiceMessageStruct &then) override
  {
    return std::nullopt;
  }
};

/**
 * This agent prepares voice messages for concatenation voice synthesis.
 * It follows simple pattern described on "Voice of Marble" project page:
 * https://community.kde.org/Marble/VoiceOfMarble/Translations
 *
 * Message pattern is same for all languages. There is no need for translations,
 * just concatenate samples recorded in required language.
 *
 * There are existing samples recorded by Marble community that can be used:
 * https://marble.kde.org/speakers.php
 */
class OSMSCOUT_API VoiceInstructionAgent CLASS_FINAL : public NavigationAgent
{
private:
  DistanceUnitSystem units{DistanceUnitSystem::Metrics};
  Vehicle vehicle{vehicleCar};
  NavigationVoiceType voiceType{NavigationVoiceType::None};
  TTSMessageGeneratorRef ttsMessageGenerator;

  // state used for triggering GpsFound / GpsLost messages
  bool prevGpsSignal{true};
  Timestamp lastSeenGpsSignal{Timestamp::min()};

  size_t announcedTriggers{0};
  VoiceMessageStruct lastMessage;
  Distance lastMessagePosition; // where we trigger last message (it is before lastMessage.distance usually)
  std::map<DatabaseId, std::string> databaseCommonLanguageMapping;

public:
  VoiceInstructionAgent(DistanceUnitSystem units, TTSMessageGeneratorRef ttsMessageGenerator):
    units{units}, ttsMessageGenerator(ttsMessageGenerator)
  {
    if (this->ttsMessageGenerator) {
      this->ttsMessageGenerator->SetUnits(units);
    }
  };

  ~VoiceInstructionAgent() override = default;

  std::list<NavigationMessageRef> Process(const NavigationMessageRef& message) override;

private:
  /** Distances (descending, in meters or yards) where the message type should be voiced. */
  static std::vector<double> TriggerDistances(VoiceMessageStruct::Type type,
                                              NavigationVoiceType voiceType,
                                              Vehicle vehicle);

  void toSamples(std::vector<SampleVoiceInstructionMessage::VoiceSample> &samples,
                 const VoiceMessageStruct &message,
                 bool shortRoundaboutMessage);

  std::vector<SampleVoiceInstructionMessage::VoiceSample> toSamples(const Distance &distanceFromStart,
                                                                    const VoiceMessageStruct &message,
                                                                    const VoiceMessageStruct &then);
};
}

#endif //LIBOSMSCOUT_VOICEINSTRUCTIONAGENT_H
