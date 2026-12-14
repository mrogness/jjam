/** @file tts_pipeline.h
 * @brief Convert a text file into indexed, per-sentence MP3 files.
 */
#pragma once

#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "tts/piper_tts.h"

namespace tts {

/** @brief Text and output path for one synthesized sentence.
 */
struct SentenceAudio {
    std::string sentence; ///< The text that was synthesized.
    std::filesystem::path mp3Path; ///< Path to the resulting MP3 file.
};

/** @brief Callback invoked after a sentence MP3 and index entry are written.
 * @param index One-based index of the completed sentence.
 * @param total Number of sentences in the input text.
 * @param audio Completed sentence text and its MP3 path.
 */
using SentenceReadyCallback =
    std::function<void(std::size_t index, std::size_t total, const SentenceAudio&)>;

/** @brief Synthesize each sentence in a text file to its own MP3.
 * @param textFile Input text file, typically OCR output.
 * @param outputDir Destination directory for numbered MP3 files and `index.txt`.
 * @param piper Configured Piper synthesizer.
 * @param onReady Optional callback invoked after each MP3 is complete.
 * @return Results in sentence order, with the text and path of each MP3.
 * @details Creates `outputDir`, removes previous `sentence_*.mp3` files and
 * `index.txt` from it, then writes one `sentence_NNN.mp3` per sentence and one
 * tab-separated index entry per sentence. A temporary WAV file is removed
 * after processing, including when synthesis or encoding fails.
 * @throws std::runtime_error If input, synthesis, encoding, or output writing
 * fails. Exceptions thrown by `onReady` also propagate.
 */
std::vector<SentenceAudio> textFileToMp3s(const std::filesystem::path& textFile,
                                          const std::filesystem::path& outputDir,
                                          const PiperTTS& piper,
                                          const SentenceReadyCallback& onReady = {});

/** @brief Read an entire file as text bytes.
 * @param path File to read.
 * @return File contents without newline conversion.
 * @throws std::runtime_error If the file cannot be opened.
 */
std::string readTextFile(const std::filesystem::path& path);

}  // namespace tts
