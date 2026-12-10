/**
 * @file textFinder.h
 * @brief Functions for locating text regions within an image.
 */

#pragma once

#include <vector>

#include <opencv2/opencv.hpp>

#include "textLocation.h"

/**
 * @brief Detects regions that are likely to contain text.
 *
 * Analyzes a preprocessed working image to identify areas
 * containing text. Information about each detected text
 * region is stored in the provided vector.
 *
 * @param original The original input image.
 * @param working The preprocessed image used for text detection.
 * @param regions Output vector containing the detected text regions.
 *
 * @return True if one or more text regions are found;
 *         false otherwise.
 */
bool detectTextRegions(
    const cv::Mat& original,
    const cv::Mat& working,
    std::vector<TextLocation>& regions
);