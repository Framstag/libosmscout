#ifndef OSMSCOUT_CLIENT_QT_PIPERTTSENGINE_H
#define OSMSCOUT_CLIENT_QT_PIPERTTSENGINE_H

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

#include <osmscoutclientqt/ClientQtImportExport.h>
#include <osmscoutclientqt/TTSEngine.h>

#include <QDir>
#include <QHash>
#include <QSet>
#include <QString>

// forward declaration of the opaque Piper synthesizer, so that piper.h is not
// required by users of this header
struct piper_synthesizer;

namespace osmscout {

/**
 * \ingroup QtAPI
 *
 * Piper (libpiper) based text-to-speech engine.
 *
 * Synthesis is performed with the (synchronous) Piper API on the engine
 * background thread. Each message is rendered into a WAV file placed in the
 * per-application cache directory (e.g. ~/.cache/... on Unix) and cached, so
 * repeated messages are synthesized only once. Playback is delegated to the
 * VoiceCorePlayer.
 *
 * Support for Piper is optional; this class is only compiled and available
 * when the library was built with libpiper (see the CMake / Meson build
 * files). When libpiper is missing, NavigationModule simply keeps its TTS
 * engine unset.
 */
class OSMSCOUT_CLIENT_QT_API PiperTTSEngine : public TTSEngine {
  Q_OBJECT

public:
  /**
   * @param player audio player used to play synthesized messages.
   * @param espeakDataDir path to the espeak-ng data directory required by Piper.
   */
  explicit PiperTTSEngine(const QString &espeakDataDir);
  ~PiperTTSEngine() override;

  void initVoice(const Voice &voice) override;
  Voice getVoice() override;
  void prepareMessage(QString message) override;
  void playMessage(QString message) override;
  void playMessageWithNames(QString message, QString languageOfNames, QStringList names) override;

protected:
  /**
   * Remove the oldest synthesized WAV files when the cache directory exceeds
   * the size limit. Called on the engine thread when the engine thread starts.
   */
  void cleanCache() override;

private:
  /**
   * Synthesize the message to a cached WAV file and return its path.
   * Returns an empty string on failure. Has to be called on the engine thread.
   */
  QString prepare(const QString &message, const QString &languageOfNames, const QStringList &names);

  /**
   * Replace the supplied names in the message by espeak-ng phonemes of the
   * given language, wrapped in espeak's embedded phoneme marker. The rest of
   * the message is left untouched.
   *
   * Returns the message unchanged when the names cannot (or need not) be
   * phonemized: no symbols, no voice for the language, names in the voice
   * language or empty phonemes.
   */
  QString applyNamePronunciations(const QString &message,
                                  const QString &languageOfNames,
                                  const QStringList &names);

  /**
   * Phonemize a single name with the espeak-ng voice of the given language.
   * Returns an empty string when phonemization is not possible.
   */
  QString phonemizeName(const QString &name, const QString &language, int phonemeType);

  /**
   * Check that the voice is able to pronounce the given espeak-ng mnemonic phonemes.
   *
   * Embedded phonemes are interpreted by espeak-ng with the phoneme table of the
   * language of the voice. Phonemes unknown there (e.g. "y" or "C" in english
   * voice) cut the pronunciation short or make it unrecognizable. To detect it,
   * the embedded phonemes are converted back to IPA in the language of the voice
   * and compared with the IPA phonemes of the name.
   *
   * Returns true when the phonemes can be rendered, or when it cannot be
   * verified (unknown espeak-ng language of the voice).
   */
  bool voiceCanPronounce(const QString &mnemonics, const QString &ipaPhonemes);

  /**
   * Select the espeak-ng voice for the given language. Returns false when
   * espeak-ng has no voice for it.
   */
  bool ensureEspeakVoice(const QString &language);

  /**
   * Local path of the WAV file used to cache the given message. The file name
   * is derived from a hash of both the current voice and the message, so that
   * caches of different voices do not collide.
   */
  QString wavFilePath(const QString &message) const;

  /**
   * Release the Piper synthesizer (if any).
   */
  void closeSynthesizer();

  static QSet<QChar> LoadPhonemes(const QString & jsonPath);

  static QString LoadEspeakVoice(const QString & jsonPath);

private:
  QDir    cacheDir;       //!< cache directory holding synthesized WAV files
  QString espeakDataPath; //!< path to the espeak-ng data directory required by Piper
  Voice voice;
  QString voiceId;        //!< identifier of the loaded voice (name + directory), part of the sample hash

  piper_synthesizer *synthesizer{nullptr}; //!< active Piper synthesizer, nullptr when no voice is loaded

  QSet<QChar> voicePhonemes; //!< phonemes supported by the loaded voice
  QString voiceEspeakLanguage; //!< espeak-ng language (voice) of the loaded Piper voice, empty when unknown

  QHash<QString, QString> cache; //!< message (after name phonemization) -> WAV file path

  QHash<QString, QString> languageVoiceCache; //!< normalized language -> espeak-ng voice name (empty when unsupported)
  QHash<QString, QString> phonemeCache;       //!< language + name -> espeak-ng phonemes
};

}

#endif // OSMSCOUT_CLIENT_QT_PIPERTTSENGINE_H








