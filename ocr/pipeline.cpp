/**
 * @file pipeline.cpp
 * @brief Implementation of the OCR preprocessing pipeline.
 */

#include "pipeline.h"

#include <filesystem>
#include <opencv2/opencv.hpp>

#include "ImageSetup.h"
#include "preprocessor.h"
#include "textFinder.h"
#include "deskewer.h"

bool runPipeline(
    const std::string& inputPath,
    const std::string& outputPath)
{
    cv::Mat original;

    // Step 1: Load the input image.
    if (!loadImage(
            inputPath,
            original))
    {
        return false;
    }

    std::filesystem::create_directories("debug");

    std::cout << "image loaded" << std::endl;

    cv::imwrite(
        "debug/01_starting.png",
        original
    );

    cv::Mat working;

    // Step 2: Create a working image for text detection.
    if (!createWorkingImage(
            original,
            working))
    {
        return false;
    }

    std::cout << "working image created" << std::endl;

    std::vector<TextLocation> regions;

    // Step 3: Detect candidate text regions.
    if (!detectTextRegions(
            original,
            working,
            regions))
    {
        return false;
    }

    std::cout << "Text Regions detected" << std::endl;

    if (regions.empty())
    {
        return false;
    }

    cv::Mat deskewed;

    // Step 4: Correct the orientation of the detected text.
    if (!deskewRegion(
            original,
            regions[0],
            deskewed))
    {
        return false;
    }

    std::cout << "image deskewed" << std::endl;

    cv::Mat padded;

    const int margin = 20;

    // Add a white border around the text region to
    // improve OCR accuracy near image boundaries.
    cv::copyMakeBorder(
        deskewed,
        padded,
        margin,
        margin,
        margin,
        margin,
        cv::BORDER_CONSTANT,
        cv::Scalar(255, 255, 255)
    );

        std::cout << "margin added" << std::endl;

    cv::Mat gray;

    // Convert the final image to grayscale.
    if (padded.channels() == 3)
    {
        cv::cvtColor(
            padded,
            gray,
            cv::COLOR_BGR2GRAY
        );
    }
    else
    {
        gray = padded.clone();
    }

    // Save the final processed image for debugging.
    cv::imwrite(
        "debug/11_padded.png",
        gray
    );

        std::cout << "Pipeline complete" << std::endl;


    // Save the output image for OCR.
    return cv::imwrite(
        outputPath,
        gray
    );


}