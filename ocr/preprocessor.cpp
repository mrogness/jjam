/**
 * @file preprocessor.cpp
 * @brief Implementation of image preprocessing functions.
 */

#include "preprocessor.h"

#include <iostream>

bool createWorkingImage(
    const cv::Mat& original,
    cv::Mat& working)
{
    if (original.empty())
    {
        std::cout
            << "Original image is empty."
            << std::endl;

        return false;
    }

    cv::Mat gray;

    // Convert the original image to grayscale.
    cv::cvtColor(
        original,
        gray,
        cv::COLOR_BGR2GRAY
    );

    // Save the grayscale image for debugging.
    cv::imwrite(
        "debug/2_grayscale.png",
        gray
    );

    // Apply adaptive thresholding to separate text from background.
    cv::adaptiveThreshold(
        gray,
        working,
        255,
        cv::ADAPTIVE_THRESH_GAUSSIAN_C,
        cv::THRESH_BINARY_INV,
        47,
        31
    );

    // Save the thresholded image for debugging.
    cv::imwrite(
        "debug/03_threshold.png",
        working
    );

    // Connect nearby text components to improve region detection.
    cv::Mat kernel =
        cv::getStructuringElement(
            cv::MORPH_RECT,
            cv::Size(1, 5)
        );

    cv::morphologyEx(
        working,
        working,
        cv::MORPH_CLOSE,
        kernel
    );

    // Save the morphology result for debugging.
    cv::imwrite(
        "debug/04_morphology.png",
        working
    );

    std::cout
        << "Working image created."
        << std::endl;

    return true;
}