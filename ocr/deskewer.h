/**
 * @file deskewer.h
 * @brief Functions for correcting the orientation of detected text regions.
 */

#pragma once

#include <opencv2/opencv.hpp>

#include "textLocation.h"

/**
 * @brief Corrects the skew of a detected text region.
 *
 * Uses the orientation information stored in a TextLocation
 * object to rotate the region so that the contained text is
 * properly aligned for subsequent cropping, preprocessing,
 * and OCR operations.
 *
 * @param original The original input image.
 * @param region The detected text region to be deskewed.
 * @param output Output image containing the deskewed region.
 *
 * @return True if the deskew operation was successful;
 *         false otherwise.
 */
bool deskewRegion(
    const cv::Mat& original,
    const TextLocation& region,
    cv::Mat& output
);