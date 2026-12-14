/** @file piper_tts.h
 * @brief Invoke Piper to synthesize speech as WAV audio.
 */
#pragma once

#include <filesystem>
#include <string>

namespace tts {

/** @brief Speech synthesizer backed by the Piper command-line program.
 * @details Construction validates that the voice model and its adjacent JSON
 * configuration file exist. Synthesis writes text to a temporary input file
 * next to the requested WAV path before invoking Piper.
 */
class PiperTTS {
public:
    /** @brief Configure Piper with an executable and voice model.
     * @param piperExecutable Program name on PATH or path to the Piper executable.
     * @param modelPath Path to the ONNX voice model; its `.onnx.json` file must
     * be adjacent.
     * @throws std::runtime_error If the model or its JSON configuration is missing.
     */
    PiperTTS(std::string piperExecutable, std::filesystem::path modelPath);

    /** @brief Synthesize text to a WAV file.
     * @param text Text to speak.
     * @param wavPath Destination WAV path.
     * @throws std::runtime_error If Piper fails, cannot be run, or produces no
     * WAV output.
     */
    void synthesizeToWav(const std::string& text,
                         const std::filesystem::path& wavPath) const;

private:
    std::string piperExecutable_; ///< Piper executable name or path.
    std::filesystem::path modelPath_; ///< ONNX voice model path.
};

}  // namespace tts
