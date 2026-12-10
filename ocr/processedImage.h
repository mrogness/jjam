/**
 * @file processedImage.h
 * @brief Defines the ProcessedRegion structure used to store processed image data.
 */

#pragma once

#include <opencv2/opencv.hpp>

/**
 * @brief Stores a processed image region.
 *
 * This structure contains an image that has completed the
 * preprocessing stage and is ready for the OCR.
 */
struct ProcessedRegion
{
    /**
     * @brief The processed image.
     */
    cv::Mat image;
};