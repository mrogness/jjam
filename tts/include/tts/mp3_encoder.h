/** @file mp3_encoder.h
 * @brief Convert Piper WAV output to MP3 audio.
 */
#pragma once

#include <filesystem>

namespace tts {

/** @brief Encode a 16-bit PCM WAV file as an MP3.
 * @param wavPath Input mono or stereo PCM WAV file.
 * @param mp3Path Destination MP3 file; an existing file is overwritten.
 * @param bitrateKbps Constant MP3 bitrate in kilobits per second.
 * @throws std::runtime_error If the WAV is unsupported or reading, encoding,
 * or writing fails.
 */
void wavToMp3(const std::filesystem::path& wavPath,
              const std::filesystem::path& mp3Path,
              int bitrateKbps = 64);

}  // namespace tts
