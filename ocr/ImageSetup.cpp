/**
 * @file imageSetup.cpp
 * @brief Implementation of image loading functions.
 */

#include "ImageSetup.h"

#include <iostream>

bool loadImage(
    const std::string& imagePath,
    cv::Mat& image)
{
    // Load the image from disk.
    image = cv::imread(
        imagePath,
        cv::IMREAD_UNCHANGED
    );

    if (image.empty())
    {
        std::cout
            << "Failed to load image: "
            << imagePath
            << std::endl;

        return false;
    }

    if (image.depth() == CV_16U)
    {
        image.convertTo(
            image,
            CV_8U,
            1.0 / 257.0
        );
    }

    // Remove the alpha channel if present.
    if (image.channels() == 4)
    {
        cv::cvtColor(
            image,
            image,
            cv::COLOR_BGRA2BGR
        );
    }

    std::cout
        << "Loaded image: "
        << imagePath
        << std::endl;

    return true;
}