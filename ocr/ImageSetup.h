/**
 * @file imageSetup.h
 * @brief Functions for loading images into the OCR pipeline.
 */

#pragma once

#include <opencv2/opencv.hpp>
#include <string>

/**
 * @brief Loads an image from a file.
 *
 * Reads the image specified by the provided file path and stores
 * it in the output image object for use by subsequent OCR
 * processing stages.
 *
 * @param imagePath Path to the image file.
 * @param image Output image loaded from the specified file.
 *
 * @return True if the image was loaded successfully;
 *         false otherwise.
 */
bool loadImage(
    const std::string& imagePath,
    cv::Mat& image
);
