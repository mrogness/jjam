/**
 * @file ocr.h
 * @brief Functions for performing optical character recognition on images.
 */

#ifndef OCR_H
#define OCR_H

#include <string>

/**
 * @brief Extracts text from an image and saves the results to a file.
 *
 * Performs optical character recognition (OCR) on the specified
 * image and writes the recognized text to the provided output file.
 *
 * @param imagePath Path to the input image file.
 * @param outputPath Path to the text file where OCR results will be saved.
 *
 * @return True if OCR processing and file output were successful;
 *         false otherwise.
 */
bool runOCR(const std::string& imagePath,
            const std::string& outputPath);

#endif