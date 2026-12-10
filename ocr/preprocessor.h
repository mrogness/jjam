/**
 * @file preprocessor.h
 * @brief Functions for creating a working image used in the OCR pipeline.
 */

#pragma once

#include <opencv2/opencv.hpp>

/**
 * @brief Creates a working image for further processing.
 *
 * Converts the original image into a format suitable for text
 * detection and OCR preprocessing. The resulting
 * image is stored in the provided output parameter.
 *
 * @param original The original input image.
 * @param working Output image used for subsequent processing steps.
 *
 * @return True if the working image was successfully created;
 *         false otherwise.
 */
bool createWorkingImage(
    const cv::Mat& original,
    cv::Mat& working
);