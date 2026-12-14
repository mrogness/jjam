/** @file sentence_splitter.h
 * @brief Split OCR text into speakable sentence strings.
 */
#pragma once

#include <string>
#include <vector>

namespace tts {

/** @brief Split text at sentence-ending punctuation.
 * @param text Input text. Line breaks within sentences are treated as spaces.
 * @return Non-empty, trimmed sentences in their original order. A sentence
 * ends at '.', '!' or '?' when followed by whitespace or the end of the text.
 */
std::vector<std::string> splitIntoSentences(const std::string& text);

}  // namespace tts
