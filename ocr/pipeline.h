/**
 * @file pipeline.h
 * @brief Functions for executing the OCR image-processing pipeline.
 */

#pragma once

#include <vector>

#include "processedImage.h"

/**
 * @brief Runs the complete image-processing pipeline.
 *
 * Loads an input image and performs the sequence of operations
 * required to prepare text regions for OCR. The pipeline
 * includes image loading, text detection, deskewing, cropping,
 * and preprocessing stages.
 *
 * @param imagePath Path to the input image file.
 * @param outPath Path where processed region images will be saved.
 *
 * @return True if the pipeline completes successfully;
 *         false otherwise.
 */
bool runPipeline(
    const std::string& imagePath,
    const std::string& outPath
);