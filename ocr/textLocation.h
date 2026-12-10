/**
 * @file textLocation.h
 * @brief Defines the TextLocation structure used to store detected text regions.
 */

#pragma once

#include <opencv2/opencv.hpp>

/**
 * @brief Stores the location information for a detected text region.
 *
 * This structure contains both axis-aligned and rotated bounding
 * rectangles describing the position and orientation of a text
 * region identified during text detection.
 */
struct TextLocation
{
    /**
     * @brief Axis-aligned bounding rectangle surrounding the text region.
     */
    cv::Rect boundingBox;

    /**
     * @brief Rotated bounding rectangle describing the text region.
     *
     * Used for determining text orientation and supporting deskewing
     * operations.
     */
    cv::RotatedRect rotatedBox;
};