/** @file main.cpp
 * @brief Command-line frontend for sentence splitting and TTS generation.
 *
 * `tts_reader` either prints split sentences or generates one MP3 per sentence.
 *
 * Usage:
 * - `tts_reader <input.txt> <output_dir> [--model voice.onnx] [--piper path]`
 *   generates MP3s and `output_dir/index.txt`.
 * - `tts_reader --split-only <input.txt>` prints detected sentences without
 *   running Piper.
 */

#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "tts/piper_tts.h"
#include "tts/sentence_splitter.h"
#include "tts/tts_pipeline.h"

#ifndef PIPER_EXECUTABLE_DEFAULT
#define PIPER_EXECUTABLE_DEFAULT "piper"
#endif
#ifndef PIPER_MODEL_DEFAULT
#define PIPER_MODEL_DEFAULT ""
#endif

namespace {

/** @brief Print the supported command-line forms.
 * @param program Executable name to show in the usage text.
 */
void printUsage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " <input.txt> <output_dir> [--model voice.onnx] [--piper path]\n"
              << "  " << program << " --split-only <input.txt>\n";
}

}  // namespace

/** @brief Parse command-line options and run the requested TTS operation.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument strings.
 * @return Zero on success, nonzero for invalid arguments or processing errors.
 */
int main(int argc, char* argv[]) {
    std::string piperExecutable = PIPER_EXECUTABLE_DEFAULT;
    std::string model = PIPER_MODEL_DEFAULT;
    bool splitOnly = false;
    std::vector<std::string> positional;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--model" && i + 1 < argc) {
            model = argv[++i];
        } else if (arg == "--piper" && i + 1 < argc) {
            piperExecutable = argv[++i];
        } else if (arg == "--split-only") {
            splitOnly = true;
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg.rfind("--", 0) == 0) {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        } else {
            positional.push_back(arg);
        }
    }

    try {
        if (splitOnly) {
            if (positional.size() != 1) {
                printUsage(argv[0]);
                return 1;
            }
            const auto sentences = tts::splitIntoSentences(tts::readTextFile(positional[0]));
            for (std::size_t i = 0; i < sentences.size(); ++i) {
                std::cout << (i + 1) << ": " << sentences[i] << "\n";
            }
            return 0;
        }

        if (positional.size() != 2) {
            printUsage(argv[0]);
            return 1;
        }

        const tts::PiperTTS piper(piperExecutable, model);
        const auto results = tts::textFileToMp3s(
            positional[0], positional[1], piper,
            [](std::size_t index, std::size_t total, const tts::SentenceAudio& audio) {
                std::cout << "[" << index << "/" << total << "] "
                          << audio.mp3Path.filename().string() << "  " << audio.sentence
                          << std::endl;
            });

        std::cout << "Done: " << results.size() << " MP3 file(s) in " << positional[1] << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
