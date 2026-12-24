/*
 OSMScout - a Qt backend for libosmscout and libosmscout-map
 Copyright (C) 2026 Lukas Karas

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

#include <osmscoutclientqt/TTSMessageGeneratorQt.h>

#include <osmscout/log/Logger.h>
#include <osmscout/util/Distance.h>

#include <QCoreApplication>
#include <cmath>
#include <QLocale>
#include <QStandardPaths>

#include <optional>
#include <vector>

namespace osmscout {

TTSMessageGeneratorQt::TTSMessageGeneratorQt(const QString &translationDir):
  translationDir(translationDir)
{
}

bool TTSMessageGeneratorQt::SetLanguage(const std::string &language)
{
  // Use a fresh translator instance. QTranslator is not reusable in a way that
  // would let us cleanly "unload" a previous translation on every platform,
  // so we simply replace it.
  translator = std::make_unique<QTranslator>();

  QString lang = QString::fromStdString(language);

  if (lang.isEmpty()) {
    log.Warn() << "Instruction language is emtpy"; // should not happen
    return false;
  }

  if (!translationDir.isEmpty() &&
      translator->load(lang, translationDir)) {
    log.Debug() << "Loaded voice instruction translation for language " << language;
    return true;
  }

  log.Warn() << "No voice instruction translation for language \"" << language
             << "\" (looked in " << translationDir.toStdString() << ")";
  translator.reset();
  return false;
}

void TTSMessageGeneratorQt::SetUnits(DistanceUnitSystem units)
{
  this->units = units;
}

void TTSMessageGeneratorQt::SetVehicle(Vehicle vehicle)
{
  this->vehicle = vehicle;
}

QString TTSMessageGeneratorQt::Translate(const char *sourceText) const
{
  if (translator) {
    QString translated = translator->translate(TranslationContext, sourceText);
    if (!translated.isEmpty()) {
      return translated;
    }
  }
  // Fallback to the (English) source text. Unlike QObject::tr(), a bare
  // QTranslator returns an empty string when no translation is found.
  return QString::fromUtf8(sourceText);
}

std::optional<TTSMessage> TTSMessageGeneratorQt::SimpleTTSMessage(const QString &message)
{
  return TTSMessage{
    .message = message.toStdString(),
    .names = {},
  };
}

std::optional<TTSMessage> TTSMessageGeneratorQt::LeaveMotorwayPhrase(const VoiceMessageStruct &message) const
{
  auto ConcatenateNames = [](const std::vector<std::string> &names) -> QString {
    QStringList nameList;
    for (const auto &name : names) {
      nameList << QString::fromStdString(name);
    }
    return nameList.join(QLatin1String("; "));
  };

  if (message.exitRef.has_value() && message.destinationNames.has_value()) {
    //: e.g. "Leave the motorway at exit 42 towards Springfield"
    return TTSMessage{
      .message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway at exit %1 towards %2"))
        .arg(QString::fromStdString(*message.exitRef))
        .arg(ConcatenateNames(*message.destinationNames))
        .toStdString(),
      .names = *message.destinationNames,
    };
  }
  if (message.exitRef.has_value()) {
    //: e.g. "Leave the motorway at exit 42"
    return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway at exit %1"))
        .arg(QString::fromStdString(*message.exitRef)));
  }
  if (message.destinationNames.has_value()) {
    assert(!message.destinationNames->empty());
    //: e.g. "Leave the motorway towards Springfield"
    return TTSMessage{
      .message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway towards %1"))
        .arg(ConcatenateNames(*message.destinationNames))
        .toStdString(),
      .names = *message.destinationNames,
    };
  }

  using Type = VoiceMessageStruct::Type;

  switch (message.type) {
    case Type::LeaveMotorwayLeft:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway on the left")));
    case Type::LeaveMotorwayRight:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway on the right")));
    default:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Leave the motorway")));
  }
}

std::optional<TTSMessage> TTSMessageGeneratorQt::MotorwayChangePhrase(const VoiceMessageStruct &message) const
{
  // prefer to use highway ref instead of the name
  if (message.fromRef && message.toRef) {
    // do not put Refs to the names
    return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Motorway change from %1 to %2"))
        .arg(QString::fromStdString(*message.fromRef))
        .arg(QString::fromStdString(*message.toRef)));
  }
  if (message.toRef) {
    // do not put Ref to the names
    return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Motorway change to %1"))
        .arg(QString::fromStdString(*message.toRef)));
  }

  if (message.fromName && message.toName) {
    return TTSMessage{
      .message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Motorway change from %1 to %2"))
        .arg(QString::fromStdString(*message.fromName))
        .arg(QString::fromStdString(*message.toName))
        .toStdString(),
      .names = { *message.fromName, *message.toName },
    };
  }
  if (message.toName) {
    return TTSMessage{
      .message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Motorway change to %1"))
        .arg(QString::fromStdString(*message.toName))
        .toStdString(),
      .names = { *message.toName },
    };
  }
  return std::nullopt;
}

std::optional<TTSMessage> TTSMessageGeneratorQt::Phrase(const VoiceMessageStruct &message, bool shortRoundaboutMessage) const
{
  using Type = VoiceMessageStruct::Type;

  switch (message.type) {
    case Type::GpsFound:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "GPS signal found")));
    case Type::GpsLost:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "GPS signal lost")));

    case Type::TargetReached:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "You have reached your destination")));

    case Type::SharpLeft:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Turn sharply left")));
    case Type::TurnLeft:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Turn left")));
    case Type::StraightOn:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Continue straight ahead")));
    case Type::TurnRight:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Turn right")));
    case Type::SharpRight:
      return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Turn sharply right")));

    case Type::MotorwayChange:
      return MotorwayChangePhrase(message);
    case Type::LeaveMotorway:
    case Type::LeaveMotorwayLeft:
    case Type::LeaveMotorwayRight:
      return this->LeaveMotorwayPhrase(message);

    // Roundabout exits: when close (or as a "then" maneuver) the
    // "At the roundabout" part is omitted.
    case Type::LeaveRoundabout:
      if (shortRoundaboutMessage) {
        switch (message.exitNumber) {
          case 1:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the first exit")));
          case 2:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the second exit")));
          case 3:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the third exit")));
          case 4:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the fourth exit")));
          case 5:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the fifth exit")));
          case 6:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the sixth exit")));
          default:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "Take the %n. exit"))
              .arg(message.exitNumber));
        }
      } else {
        switch (message.exitNumber) {
          case 1:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the first exit")));
          case 2:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the second exit")));
          case 3:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the third exit")));
          case 4:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the fourth exit")));
          case 5:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the fifth exit")));
          case 6:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the sixth exit")));
          default:
            return SimpleTTSMessage(Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "At the roundabout, take the %n. exit"))
              .arg(message.exitNumber));
        }
      }

    case Type::NoMessage:
    case Type::Silent:
    default:
      return {};
  }
}

QString TTSMessageGeneratorQt::DistancePhrase(double distanceInUnits) const
{
  int value;
  // in navigation it would make sense to use floor, but the message is triggered when we just pass the distance, so we round to the nearest bucket.
  if (distanceInUnits < 100) {
    value = std::round(distanceInUnits / 10) * 10;
    if (value == 0) {
      value = distanceInUnits;
    }
  } else {
    value = std::round(distanceInUnits / 100) * 100;
  }

  QString unit = (units == DistanceUnitSystem::Metrics)
      ? Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "meters"))
      : Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "yards"));

  //: e.g. "After 300 meters/yards"
  return Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "After %1 %2"))
      .arg(value)
      .arg(unit);
}

std::optional<TTSMessage> TTSMessageGeneratorQt::GenerateMessage(const Distance &distanceFromStart,
                                                                 const VoiceMessageStruct &message,
                                                                 const VoiceMessageStruct &then)
{
  using Type = VoiceMessageStruct::Type;

  if (!message) {
    // Nothing to say (NoMessage).
    return std::nullopt;
  }

  // distance from the current position to the maneuver
  Distance nextMessageDistance = message.distance - distanceFromStart;
  double distanceInUnits = (units == DistanceUnitSystem::Metrics)
      ? nextMessageDistance.AsMeter()
      : nextMessageDistance.As<Yard>();


  // when the roundabout is close, omit the "At the roundabout" part
  bool shortRoundaboutMessage = message.type == Type::LeaveRoundabout &&
                                distanceInUnits < 120;

  std::optional<TTSMessage> maneuver = Phrase(message, shortRoundaboutMessage);
  if (!maneuver) {
    // nothing to say (Silent)
    return std::nullopt;
  }

  std::optional<TTSMessage> phrase = maneuver;

  // announce the distance, unless the maneuver is very close (only for cars)
  bool skipDistanceInformation = (distanceInUnits < 80 && vehicle == vehicleCar);
  if (!skipDistanceInformation) {
    QString distancePhrase = DistancePhrase(distanceInUnits);
    //: combine distance and maneuver, e.g. "After 300 meters, turn left"
    maneuver->message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "%1, %2"))
                 .arg(distancePhrase, QString::fromStdString(maneuver->message))
                 .toStdString();
  }

  if (then) {
    // only announce the following maneuver when it is close to this one
    Distance thenDistance = then.distance - message.distance;
    if (thenDistance <= Meters(200)) {
      std::optional<TTSMessage> thenPhrase = Phrase(then, /*shortRoundaboutMessage*/ true);
      if (thenPhrase) {
        //: %1 is the following maneuver, e.g. "Turn left, then turn right".
        phrase->message = Translate(QT_TRANSLATE_NOOP("TTSMessageGeneratorQt", "%1, then %2"))
                     .arg(QString::fromStdString(phrase->message))
                     .arg(QString::fromStdString(thenPhrase->message))
                     .toStdString();
        phrase->names.insert(phrase->names.end(), thenPhrase->names.begin(), thenPhrase->names.end());
      }
    }
  }
  phrase->message = phrase->message + "."; // always add end dot for better TTS phrase

  return phrase;
}

}

