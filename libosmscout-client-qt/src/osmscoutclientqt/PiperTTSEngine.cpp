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

#include <osmscoutclientqt/PiperTTSEngine.h>

#include <osmscout/io/File.h>
#include <osmscout/log/Logger.h>

#include <QCryptographicHash>
#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QMetaObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include <piper.h>
#include <QJsonDocument>
#include <QJsonObject>

namespace osmscout {

namespace {

/**
 * Write 16 bit PCM mono samples into a WAV file.
 */
bool WriteWav(const QString &path, const std::vector<int16_t> &samples, int sampleRate)
{
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return false;
  }

  const uint16_t channels = 1;
  const uint16_t bitsPerSample = 16;
  const uint32_t byteRate = sampleRate * channels * (bitsPerSample / 8);
  const uint16_t blockAlign = channels * (bitsPerSample / 8);
  const uint32_t dataSize = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
  const uint32_t riffSize = 36 + dataSize;

  QDataStream out(&file);
  out.setByteOrder(QDataStream::LittleEndian);

  auto writeTag = [&](const char *tag) {
    out.writeRawData(tag, 4);
  };

  writeTag("RIFF");
  out << riffSize;
  writeTag("WAVE");

  writeTag("fmt ");
  out << static_cast<uint32_t>(16);          // fmt chunk size
  out << static_cast<uint16_t>(1);           // PCM
  out << channels;
  out << static_cast<uint32_t>(sampleRate);
  out << byteRate;
  out << blockAlign;
  out << bitsPerSample;

  writeTag("data");
  out << dataSize;
  if (!samples.empty()) {
    out.writeRawData(reinterpret_cast<const char *>(samples.data()),
                     static_cast<int>(dataSize));
  }

  file.close();
  return out.status() == QDataStream::Ok;
}

/**
 * Minimal runtime binding to the espeak-ng C API that libpiper statically
 * bundles and exports. Resolving the symbols dynamically keeps espeak-ng a
 * transitive dependency of the optional libpiper instead of adding another
 * build and packaging dependency.
 *
 * WARNING: This is hacky and fragile, as Piper plan to move away from espeak-ng
 * in the future and use another phonetizer due the Espeak's GPL license.
 * But piper do not expose any phonetizer API.
 */
struct EspeakApi
{
  int (*setVoiceByName)(const char *name){nullptr};
  const char *(*textToPhonemes)(const void **textptr, int textmode, int phonememode){nullptr};

  bool isAvailable() const
  {
    return setVoiceByName != nullptr && textToPhonemes != nullptr;
  }
};

const EspeakApi &GetEspeakApi()
{
  static const EspeakApi api = [] {
    EspeakApi result;

    // libpiper is a direct link dependency of this library, so it is already
    // loaded; resolving by soname returns the same loaded object.
    QLibrary piper(QStringLiteral("piper"));
    if (piper.load()) {
      result.setVoiceByName = reinterpret_cast<int (*)(const char *)>(
          piper.resolve("espeak_SetVoiceByName"));
      result.textToPhonemes = reinterpret_cast<const char *(*)(const void **, int, int)>(
          piper.resolve("espeak_TextToPhonemes"));
    }

    if (!result.isAvailable()) {
      log.Warn() << "PiperTTSEngine: espeak-ng symbols are not available, "
                    "names will be pronounced with the voice language";
    }
    return result;
  }();
  return api;
}

/**
 * Normalize a BCP 47 style language code for espeak-ng ("en_US" -> "en-us").
 */
QString NormalizeLanguage(const QString &language)
{
  return language.trimmed().toLower().replace(QLatin1Char('_'), QLatin1Char('-'));
}

/**
 * Primary language subtag ("cs-CZ" -> "cs").
 */
QString PrimaryLanguageSubtag(const QString &language)
{
  return NormalizeLanguage(language).section(QLatin1Char('-'), 0, 0);
}

/**
 * Number of phonemes in IPA string, without stress, length and other modifiers.
 */
qsizetype CountIpaPhonemes(const QString &ipa)
{
  return std::count_if(ipa.begin(), ipa.end(), [](QChar c) {
    return !c.isSpace() && !c.isMark() &&
           c != QChar(0x02c8) && c != QChar(0x02cc) && // primary and secondary stress
           c != QChar(0x02d0) && c != QChar(0x02d1);   // length marks
  });
}

/**
 * espeak-ng char mode for UTF-8 input (espeakCHARS_UTF8).
 */
constexpr int EspeakCharsUtf8 = 1;

/**
 * Phonememode producing ASCII mnemonics (as expected inside the embedded
 * phoneme marker).
 */
constexpr int EspeakPhonemeMnemonics = 0;

/**
 * Phonememode producing IPA symbols (International Phonetic Alphabet as UTF-8 characters).
 */
constexpr int EspeakPhonemeIpa = 2;

/**
 * espeak-ng return code for success.
 */
constexpr int EspeakOk = 0;

/**
 * Start of espeak's embedded phoneme marker: "[" + U+0002.
 */
constexpr QChar EspeakPhonemeMarkerStart(0x02);

} // namespace

PiperTTSEngine::PiperTTSEngine(const QString &espeakDataDir):
  espeakDataPath(espeakDataDir)
{
  // directory for synthesized WAV files, in the per-application cache
  // location (e.g. ~/.cache/<organization>/<app>/tts on Unix)
  QString cacheRoot = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
  cacheDir.setPath(QDir(cacheRoot).filePath("tts"));
  if (!cacheDir.exists()) {
    cacheDir.mkpath(".");
  }
}

PiperTTSEngine::~PiperTTSEngine()
{
  closeSynthesizer();
}

void PiperTTSEngine::closeSynthesizer()
{
  if (synthesizer != nullptr) {
    piper_free(synthesizer);
    synthesizer = nullptr;
  }
}

void PiperTTSEngine::cleanCache()
{
  // TODO: make the cache size limit configurable
  constexpr qint64 cacheSizeLimit = 50 * 1024 * 1024; // 50 MiB

  // WAV files, oldest first (QDir::Time sorts newest first, so reverse)
  QFileInfoList entries = cacheDir.entryInfoList(QStringList{"*.wav"},
                                                 QDir::Files,
                                                 QDir::Time | QDir::Reversed);

  qint64 totalSize = 0;
  for (const auto &entry : entries) {
    totalSize += entry.size();
  }

  // remove the oldest samples until the cache is below the limit
  for (const auto &entry : entries) {
    if (totalSize <= cacheSizeLimit) {
      break;
    }
    qint64 size = entry.size();
    if (QFile::remove(entry.absoluteFilePath())) {
      totalSize -= size;
      log.Debug() << "PiperTTSEngine: removed cached sample " << entry.fileName().toStdString();
    } else {
      log.Warn() << "PiperTTSEngine: failed to remove cached sample " << entry.absoluteFilePath().toStdString();
    }
  }
}

void PiperTTSEngine::initVoice(const Voice &voice)
{
  state = TTSEngineState::Initializing;
  emit stateChange(state);

  this->voice = voice;
  // synthesized messages of a previous voice are no longer valid
  cache.clear();
  voiceId.clear();
  voiceEspeakLanguage.clear();
  closeSynthesizer();

  if (!voice.isValid() || !voice.isPiper()) {
    log.Warn() << "PiperTTSEngine: voice is not a valid Piper voice";
    emit error(tr("The selected voice is not a valid Piper voice."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return;
  }

  // identifier of the voice, mixed into the sample hash so that cached WAV
  // files of different voices do not collide
  voiceId = voice.getName() + "|" + voice.getDir().absolutePath();

  QString modelPath = voice.getDir().filePath(voice.getModelFile());
  QString configPath = modelPath + ".json";

  if (espeakDataPath.isEmpty()) {
    log.Error() << "PiperTTSEngine: espeak-ng data directory was not configured";
    emit error(tr("The espeak-ng data directory was not configured."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return;
  }

  // Exit if espeak data /phontab do not exist, as libpiper do not use espeakINITIALIZE_DONT_EXIT option,
  // Piper is aborting process when this is not found!
  if (auto phontabFile = AppendFileToDir(espeakDataPath.toStdString(), "phontab");
      ExistsInFilesystem(phontabFile) == false) {
    log.Error() << "espeak-ng data directory does not contain phontab file: " << phontabFile;
    emit error(tr("The espeak-ng data directory does not contain the required data files."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return;
  }

  synthesizer = piper_create(modelPath.toUtf8().constData(),
                             configPath.toUtf8().constData(),
                             espeakDataPath.toUtf8().constData());
  if (synthesizer == nullptr) {
    log.Error() << "PiperTTSEngine: failed to load Piper voice model " << modelPath.toStdString();
    emit error(tr("Failed to load the voice model \"%1\".").arg(voice.getName()));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return;
  }

  // load phonemes of the voice (phoneme_id_map in config json), so that we can check if a name's phonemes are supported
  voicePhonemes = LoadPhonemes(configPath);
  voiceEspeakLanguage = LoadEspeakVoice(configPath);

  log.Debug() << "PiperTTSEngine: loaded Piper voice model " << modelPath.toStdString();
  state = TTSEngineState::Idle;
  emit stateChange(state);
}

QSet<QChar> PiperTTSEngine::LoadPhonemes(const QString & jsonPath)
{
  QSet<QChar> phonemes;
  QFile file(jsonPath);
  if (!file.open(QIODevice::ReadOnly)) {
    log.Error() << "failed to open voice config " << jsonPath.toStdString();
    return phonemes;
  }
  QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isObject()) {
    log.Error() << "voice config is not a JSON object " << jsonPath.toStdString();
    return phonemes;
  }
  QJsonObject obj = doc.object();
  if (!obj.contains("phoneme_id_map") || !obj["phoneme_id_map"].isObject()) {
    log.Error() << "voice config does not contain phoneme_id_map " << jsonPath.toStdString();
    return phonemes;
  }
  QJsonObject phonemeMap = obj["phoneme_id_map"].toObject();
  for (const QString &key : phonemeMap.keys()) {
    if (key.length()!=1) {
      log.Error() << "voice config phoneme_id_map key is not a single character: " << key.toStdString();
      continue;
    }
    phonemes.insert(key[0]);
  }
  return phonemes;
}

QString PiperTTSEngine::LoadEspeakVoice(const QString & jsonPath)
{
  QFile file(jsonPath);
  if (!file.open(QIODevice::ReadOnly)) {
    log.Error() << "failed to open voice config " << jsonPath.toStdString();
    return {};
  }
  QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
  return obj["espeak"].toObject()["voice"].toString();
}

Voice PiperTTSEngine::getVoice()
{
  return voice;
}

QString PiperTTSEngine::wavFilePath(const QString &message) const
{
  // mix the voice identifier into the hash, so that cached samples of
  // different voices do not collide
  QCryptographicHash hasher(QCryptographicHash::Sha1);
  hasher.addData(voiceId.toUtf8());
  hasher.addData(QByteArray(1, '\0')); // separator
  hasher.addData(message.toUtf8());
  return cacheDir.filePath(QString::fromLatin1(hasher.result().toHex()) + ".wav");
}

bool PiperTTSEngine::ensureEspeakVoice(const QString &language)
{
  const EspeakApi &api = GetEspeakApi();
  if (!api.isAvailable()) {
    return false;
  }

  const QString normalized = NormalizeLanguage(language);
  if (normalized.isEmpty()) {
    return false;
  }

  auto it = languageVoiceCache.constFind(normalized);
  if (it == languageVoiceCache.constEnd()) {
    // espeak-ng expects its own voice names, which may differ from the
    // database language code: try the full code first, then the primary
    // subtag ("en-us" -> "en", "cs-cz" -> "cs").
    QString voiceName = normalized;
    if (api.setVoiceByName(voiceName.toUtf8().constData()) != EspeakOk) {
      voiceName = PrimaryLanguageSubtag(normalized);
      if (voiceName.isEmpty() ||
          api.setVoiceByName(voiceName.toUtf8().constData()) != EspeakOk) {
        voiceName.clear();
      }
    }
    it = languageVoiceCache.insert(normalized, voiceName);
  }

  if (it.value().isEmpty()) {
    return false;
  }

  // Re-select the voice on every call: Piper selects its own voice at the
  // start of each synthesis, so the previous selection cannot be relied on.
  return api.setVoiceByName(it.value().toUtf8().constData()) == EspeakOk;
}

QString PiperTTSEngine::phonemizeName(const QString &name, const QString &language, int phonemeMode)
{
  const QString key = NormalizeLanguage(language) + QChar(0x1f) + QChar('a' + phonemeMode) + QChar(0x1f) + name;
  if (auto it = phonemeCache.constFind(key); it != phonemeCache.constEnd()) {
    return it.value();
  }

  const EspeakApi &api = GetEspeakApi();
  QByteArray utf8 = name.toUtf8();
  const void *textPtr = utf8.constData();
  QString phonemes;

  while (textPtr != nullptr) {
    const char *clause = api.textToPhonemes(&textPtr, EspeakCharsUtf8, phonemeMode);
    if (clause == nullptr) {
      break;
    }
    phonemes += QString::fromUtf8(clause);
    if (textPtr == nullptr || *static_cast<const char *>(textPtr) == '\0') {
      break;
    }
  }

  phonemeCache.insert(key, phonemes);
  return phonemes;
}

bool PiperTTSEngine::voiceCanPronounce(const QString &mnemonics, const QString &ipaPhonemes)
{
  if (voiceEspeakLanguage.isEmpty() || !ensureEspeakVoice(voiceEspeakLanguage)) {
    return true;
  }

  // the same construct that is embedded into the synthesized text
  const QString embedded = QString(QLatin1Char('[')) + EspeakPhonemeMarkerStart + mnemonics + QLatin1String("]]");

  const EspeakApi &api = GetEspeakApi();
  QByteArray utf8 = embedded.toUtf8();
  const void *textPtr = utf8.constData();
  QString rendered;
  while (textPtr != nullptr) {
    // the same text and phoneme mode as libpiper uses
    const char *clause = api.textToPhonemes(&textPtr, 0, EspeakPhonemeIpa);
    if (clause == nullptr) {
      break;
    }
    rendered += QString::fromUtf8(clause);
    if (textPtr == nullptr || *static_cast<const char *>(textPtr) == '\0') {
      break;
    }
  }

  // all rendered phonemes have to be supported by the model of the voice
  if (!std::all_of(rendered.begin(), rendered.end(), [&](QChar c){ return voicePhonemes.contains(c); })) {
    log.Debug() << "PiperTTSEngine: phonemes \"" << rendered.toStdString()
                << "\" are not supported by the voice model";
    return false;
  }

  // Phonemes may be substituted by the closest phonemes of the voice language
  // (the count stays the same), but unknown phonemes are dropped or spelled out.
  const qsizetype expected = CountIpaPhonemes(ipaPhonemes);
  const qsizetype actual = CountIpaPhonemes(rendered);
  const bool ok = std::abs(expected - actual) <= 1;
  if (!ok) {
    log.Debug() << "PiperTTSEngine: voice language " << voiceEspeakLanguage.toStdString()
                << " renders phonemes \"" << ipaPhonemes.toStdString() << "\" as \""
                << rendered.toStdString() << "\"";
  }
  return ok;
}

QString PiperTTSEngine::applyNamePronunciations(const QString &message,
                                                const QString &languageOfNames,
                                                const QStringList &names)
{
  if (synthesizer == nullptr || languageOfNames.isEmpty() || names.isEmpty()) {
    return message;
  }

  // Names in the language of the voice are phonemized correctly by Piper
  // itself; only foreign names need explicit phonemes.
  if (PrimaryLanguageSubtag(languageOfNames) == PrimaryLanguageSubtag(voice.getLangCode())) {
    return message;
  }

  if (!ensureEspeakVoice(languageOfNames)) {
    log.Debug() << "PiperTTSEngine: espeak-ng has no voice for "
                << NormalizeLanguage(languageOfNames).toStdString()
                << ", names are not phonemized";
    return message;
  }

  QStringList uniqueNames;
  for (const QString &name : names) {
    QString trimmed = name.trimmed();
    if (!trimmed.isEmpty() && !uniqueNames.contains(trimmed)) {
      uniqueNames << trimmed;
    }
  }
  if (uniqueNames.isEmpty()) {
    return message;
  }

  // Longest name first, so that a name that is a prefix of another one does
  // not win the alternation.
  std::sort(uniqueNames.begin(), uniqueNames.end(),
            [](const QString &a, const QString &b) { return a.size() > b.size(); });

  QStringList escapedNames;
  for (const QString &name : uniqueNames) {
    escapedNames << QRegularExpression::escape(name);
  }

  // Match whole words only: a name must not be adjacent to another letter or
  // digit (e.g. "Praha" must not match inside "PrahaWest").
  const QRegularExpression pattern(
      QStringLiteral("(?<![\\p{L}\\p{N}])(?:%1)(?![\\p{L}\\p{N}])").arg(escapedNames.join(QLatin1Char('|'))),
      QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);

  QString result;
  qsizetype lastEnd = 0;
  bool replaced = false;

  QRegularExpressionMatchIterator it = pattern.globalMatch(message);
  while (it.hasNext()) {
    const QRegularExpressionMatch match = it.next();
    const QString name = match.captured(0);

    if (!ensureEspeakVoice(languageOfNames)) {
      log.Debug() << "PiperTTSEngine: espeak-ng has no voice for "
                  << NormalizeLanguage(languageOfNames).toStdString()
                  << ", names are not phonemized";
      continue;
    }

    // convert to mnemonics phonemes that can be embedded with libpipper, C api,
    // there is no support for IPA phonemes in libpiper unlike python wrapper
    const QString phonemes = phonemizeName(name, languageOfNames, EspeakPhonemeMnemonics);
    if (phonemes.isEmpty()) {
      // leave the name as plain text; the voice language is used for it
      continue;
    }

    // IPA phonemes of the name, used for checking if the voice is able to pronounce the embedded phonemes
    const QString ipaPhonemes = phonemizeName(name, languageOfNames, EspeakPhonemeIpa);
    if (ipaPhonemes.isEmpty()) {
      // leave the name as plain text; the voice language is used for it
      continue;
    }

    if (!voiceCanPronounce(phonemes, ipaPhonemes)) {
      log.Warn() << "Name \"" << name.toStdString() << "\" cannot be pronounced by the voice, leaving it as plain text";
      continue;
    }

    result += message.mid(lastEnd, match.capturedStart() - lastEnd);
    result += QLatin1Char('[');
    result += EspeakPhonemeMarkerStart;
    result += phonemes;
    result += QLatin1String("]]");
    lastEnd = match.capturedEnd();
    replaced = true;
  }

  if (!replaced) {
    return message;
  }

  result += message.mid(lastEnd);
  return result;
}

QString PiperTTSEngine::prepare(const QString &message,
                                const QString &languageOfNames,
                                const QStringList &names)
{
  if (message.isEmpty()) {
    return {};
  }

  // Phonemize foreign-language names before the cache lookup; the cache is
  // keyed on the text that is actually synthesized.
  const QString text = applyNamePronunciations(message, languageOfNames, names);

  // already synthesized?
  if (auto it = cache.find(text); it != cache.end()) {
    return it.value();
  }

  QString path = wavFilePath(text);
  if (QFile::exists(path)) {
    cache.insert(text, path);
    return path;
  }

  if (synthesizer == nullptr) {
    log.Warn() << "PiperTTSEngine: no voice loaded, cannot synthesize message";
    emit error(tr("No voice is loaded, cannot synthesize the message."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return {};
  }

  // actual synthesis is about to start, this may take a while for the first
  // message of a voice (model warm-up), let the UI know
  state = TTSEngineState::Synthesizing;
  emit stateChange(state);

  piper_synthesize_options options = piper_default_synthesize_options(synthesizer);
  if (piper_synthesize_start(synthesizer, text.toUtf8().constData(), &options) != PIPER_OK) {
    log.Error() << "PiperTTSEngine: failed to start synthesis for \"" << text.toStdString() << "\"";
    emit error(tr("Failed to start voice synthesis."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return {};
  }

  std::vector<int16_t> samples;
  int sampleRate = 22050; // sensible default, overwritten by the first chunk
  piper_audio_chunk chunk;
  int rc = PIPER_OK;
  while ((rc = piper_synthesize_next(synthesizer, &chunk)) == PIPER_OK || rc == PIPER_DONE) {
    if (chunk.num_samples > 0 && chunk.samples != nullptr) {
      sampleRate = chunk.sample_rate;
      samples.reserve(samples.size() + chunk.num_samples);
      for (size_t i = 0; i < chunk.num_samples; ++i) {
        float v = std::clamp(chunk.samples[i], -1.0f, 1.0f);
        samples.push_back(static_cast<int16_t>(std::lround(v * 32767.0f)));
      }
    }
    if (rc == PIPER_DONE || chunk.is_last) {
      break;
    }
  }

  if (rc < 0) {
    log.Error() << "PiperTTSEngine: synthesis failed for \"" << text.toStdString() << "\"";
    emit error(tr("Voice synthesis failed."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return {};
  }

  if (!WriteWav(path, samples, sampleRate)) {
    log.Error() << "PiperTTSEngine: failed to write WAV file " << path.toStdString();
    emit error(tr("Failed to write the synthesized audio file."));
    state = TTSEngineState::Error;
    emit stateChange(state);
    return {};
  }

  cache.insert(text, path);
  state = TTSEngineState::Idle;
  emit stateChange(state);
  return path;
}

void PiperTTSEngine::prepareMessage(QString message)
{
  prepare(message, QString(), QStringList());
}

void PiperTTSEngine::playMessage(QString message)
{
  QString path = prepare(message, QString(), QStringList());
  if (path.isEmpty()) {
    return;
  }

  QList<QUrl> urls;
  urls << QUrl::fromLocalFile(path);
  emit playAudioFilesRequest(urls);
}

void PiperTTSEngine::playMessageWithNames(QString message, QString languageOfNames, QStringList names)
{
  QString path = prepare(message, languageOfNames, names);
  if (path.isEmpty()) {
    return;
  }

  QList<QUrl> urls;
  urls << QUrl::fromLocalFile(path);
  emit playAudioFilesRequest(urls);
}

}















