/*
  Piper - a demo program for libosmscout
  Copyright (C) 2026 Lukas Karas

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

/*
  Synthesizes a phrase with the Piper text-to-speech engine
  and stores the result in a WAV file. Example:

  Piper --name-language en_US --name "Baker Street" \
    /opt/piper/espeak-ng-data/  \
    cs_CZ-jirka-medium.onnx \
    out.wav \
    "Za sto metrů odbočte vpravo do Baker Street."

*/

#include <osmscoutclientqt/OSMScoutQt.h>
#include <osmscoutclientqt/PiperTTSEngine.h>

#include <osmscoutclient/MapDirectory.h>

#include <osmscout/cli/CmdLineParsing.h>
#include <osmscout/log/Logger.h>

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <iostream>

namespace {

struct Arguments
{
  bool        help=false;
  bool        debug=false;
  std::string espeakDataDir;
  std::string modelFile;
  std::string outputFile;
  std::string phrase;
  std::string nameLanguage;
  QStringList names;
};

/**
 * Piper voice is described by an onnx model and its json config (<model>.json).
 * PiperTTSEngine expects voice directory with metadata.json, so we create
 * a temporary one that points to the model.
 */
bool CreateVoiceMetadata(const QString &modelFile,
                         const QString &voiceDir,
                         QString &error)
{
  QFileInfo modelInfo(modelFile);
  if (!modelInfo.isFile()) {
    error=QString("Piper model \"%1\" does not exist").arg(modelFile);
    return false;
  }

  QFile configFile(modelInfo.absoluteFilePath() + ".json");
  if (!configFile.open(QIODevice::ReadOnly)) {
    error=QString("Cannot open Piper model config \"%1\"").arg(configFile.fileName());
    return false;
  }

  QJsonObject language=QJsonDocument::fromJson(configFile.readAll()).object()["language"].toObject();
  QString     langCode=language["code"].toString();
  if (langCode.isEmpty()) {
    // models are named <lang_code>-<name>-<quality>.onnx
    langCode=modelInfo.completeBaseName().section('-', 0, 0);
  }

  QJsonObject metadata;
  metadata["type"]=osmscout::VoiceTypePiper;
  metadata["lang"]=language["name_english"].toString(langCode);
  metadata["lang_code"]=langCode;
  metadata["name"]=modelInfo.completeBaseName();
  // absolute path is resolved by the voice directory as it is
  metadata["model"]=modelInfo.absoluteFilePath();

  QFile metadataFile(QDir(voiceDir).filePath(osmscout::MapDirectory::FileMetadata));
  if (!metadataFile.open(QIODevice::WriteOnly)) {
    error=QString("Cannot write voice metadata \"%1\"").arg(metadataFile.fileName());
    return false;
  }
  metadataFile.write(QJsonDocument(metadata).toJson());
  return true;
}

}

int main(int argc, char* argv[])
{
  osmscout::CmdLineParser  argParser("Piper",
                                     argc,argv);
  std::vector<std::string> helpArgs{"h","help"};
  Arguments                args;

  argParser.AddOption(osmscout::CmdLineFlag([&args](const bool& value) {
                        args.help=value;
                      }),
                      helpArgs,
                      "Return argument help",
                      true);

  argParser.AddOption(osmscout::CmdLineFlag([&args](const bool& value) {
                        args.debug=value;
                      }),
                      "debug",
                      "Enable debug output",
                      false);

  argParser.AddOption(osmscout::CmdLineStringOption([&args](const std::string& value) {
                        args.nameLanguage=value;
                      }),
                      "name-language",
                      "Language code of the names in the phrase (e.g. en_US)",
                      false);

  argParser.AddOption(osmscout::CmdLineStringOption([&args](const std::string& value) {
                        args.names.append(QString::fromStdString(value));
                      }),
                      "name",
                      "Name in the phrase that should be pronounced in the name language, may be repeated",
                      false);

  argParser.AddPositional(osmscout::CmdLineStringOption([&args](const std::string& value) {
                            args.espeakDataDir=value;
                          }),
                          "espeak-data-dir",
                          "Directory with espeak-ng data");

  argParser.AddPositional(osmscout::CmdLineStringOption([&args](const std::string& value) {
                            args.modelFile=value;
                          }),
                          "piper-model",
                          "Piper voice model (onnx file, its json config is expected next to it)");

  argParser.AddPositional(osmscout::CmdLineStringOption([&args](const std::string& value) {
                            args.outputFile=value;
                          }),
                          "output-audio-file",
                          "WAV file to write the synthesized phrase to");

  argParser.AddPositional(osmscout::CmdLineStringOption([&args](const std::string& value) {
                            args.phrase=value;
                          }),
                          "phrase",
                          "Phrase to synthesize");

  osmscout::CmdLineParseResult result=argParser.Parse();

  if (result.HasError()) {
    std::cerr << "ERROR: " << result.GetErrorDescription() << std::endl;
    std::cout << argParser.GetHelp() << std::endl;
    return 1;
  }

  if (args.help) {
    std::cout << argParser.GetHelp() << std::endl;
    return 0;
  }

  if (!args.names.isEmpty() && args.nameLanguage.empty()) {
    std::cerr << "ERROR: --name requires --name-language" << std::endl;
    return 1;
  }

  osmscout::log.Debug(args.debug);
  osmscout::log.Info(true);
  osmscout::log.Warn(true);
  osmscout::log.Error(true);

  QCoreApplication app(argc, argv);
  QCoreApplication::setOrganizationName("libosmscout");
  QCoreApplication::setOrganizationDomain("libosmscout.sf.net");
  QCoreApplication::setApplicationName("Piper");

  // registers meta types used by queued connections of the engine
  osmscout::OSMScoutQt::RegisterQmlTypes();

  QTemporaryDir tmpDir;
  if (!tmpDir.isValid()) {
    std::cerr << "ERROR: Cannot create temporary directory" << std::endl;
    return 1;
  }

  QString error;
  if (!CreateVoiceMetadata(QString::fromStdString(args.modelFile), tmpDir.path(), error)) {
    std::cerr << "ERROR: " << error.toStdString() << std::endl;
    return 1;
  }

  osmscout::Voice voice{QDir(tmpDir.path())};
  if (!voice.isValid() || !voice.isPiper()) {
    std::cerr << "ERROR: Cannot use \"" << args.modelFile << "\" as Piper voice" << std::endl;
    return 1;
  }

  // keep library settings away from the user configuration
  auto *settings=new QSettings(QDir(tmpDir.path()).filePath("settings.ini"), QSettings::IniFormat);

  if (!osmscout::OSMScoutQt::NewInstance()
        .WithSettingsStorage(settings)
        .WithMapLookupDirectories(QStringList{tmpDir.path()}) // no maps are needed
        .WithEspeakDataDir(QString::fromStdString(args.espeakDataDir))
        .WithUserAgent("Piper", "1.0")
        .Init()) {
    std::cerr << "ERROR: Cannot initialize OSMScout library" << std::endl;
    return 1;
  }

  int  exitCode=1;
  bool finished=false;

  auto *engine=new osmscout::PiperTTSEngine(QString::fromStdString(args.espeakDataDir));

  // engine lives in its own thread, signals are delivered to the main thread by queued connections
  QObject::connect(engine, &osmscout::TTSEngine::playAudioFilesRequest, &app,
                   [&](const QList<QUrl> &audioFiles) {
                     if (finished) {
                       return;
                     }
                     finished=true;

                     if (audioFiles.size()!=1) {
                       std::cerr << "ERROR: Unexpected synthesis result" << std::endl;
                     } else {
                       const QString output=QString::fromStdString(args.outputFile);
                       // QFile::copy does not overwrite existing file
                       QFile::remove(output);
                       if (QFile::copy(audioFiles.front().toLocalFile(), output)) {
                         std::cout << "Phrase written to " << args.outputFile << std::endl;
                         exitCode=0;
                       } else {
                         std::cerr << "ERROR: Cannot write file " << args.outputFile << std::endl;
                       }
                     }
                     QCoreApplication::quit();
                   });

  QObject::connect(engine, &osmscout::TTSEngine::error, &app,
                   [&](const QString &message) {
                     if (finished) {
                       return;
                     }
                     finished=true;
                     std::cerr << "ERROR: " << message.toStdString() << std::endl;
                     QCoreApplication::quit();
                   });

  // the functor is executed in the engine thread; operations are processed sequentially
  QTimer::singleShot(0, engine, [engine, voice, &args]() {
    engine->initVoice(voice);
    engine->playMessageWithNames(QString::fromStdString(args.phrase),
                                 QString::fromStdString(args.nameLanguage),
                                 args.names);
  });

  QCoreApplication::exec();

  // The engine has to be destroyed in its own thread. Wait until the thread
  // finishes, before the library resources are released.
  QThread *engineThread=static_cast<QObject*>(engine)->thread();
  QObject::connect(engineThread, &QThread::finished, &app, &QCoreApplication::quit);
  engine->deleteLater();
  QCoreApplication::exec();

  osmscout::OSMScoutQt::FreeInstance();

  return exitCode;
}
