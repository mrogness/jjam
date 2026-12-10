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

    std::cout << "Step 1" << std::endl;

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

    std::cout << "Step 2" << std::endl;

    std::vector<TextLocation> regions;

    // Step 3: Detect candidate text regions.
    if (!detectTextRegions(
            original,
            working,
            regions))
    {
        return false;
    }

    std::cout << "Step 3" << std::endl;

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

    std::cout << "Step 4" << std::endl;

    cv::Mat cropWorking;

    // Step 5: Preprocess the deskewed image for a second
    // round of text detection.
    if (!createWorkingImage(
            deskewed,
            cropWorking))
    {
        return false;
    }

    std::cout << "Step 5" << std::endl;

    std::vector<TextLocation> cropRegions;

    // Step 6: Detect the refined text region.
    if (!detectTextRegions(
            deskewed,
            cropWorking,
            cropRegions))
    {
        return false;
    }

    std::cout << "Step 6" << std::endl;

    // Crop the image to the refined text region.
    if (!cropRegions.empty())
    {
        cv::Rect cropBox =
            cropRegions[0].boundingBox;

        cropBox &= cv::Rect(
            0,
            0,
            deskewed.cols,
            deskewed.rows
        );

        if (cropBox.width > 0 &&
            cropBox.height > 0)
        {
            deskewed =
                deskewed(cropBox).clone();
        }
    }

    std::cout << "Step 7" << std::endl;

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

    // Save the output image for OCR.
    return cv::imwrite(
        outputPath,
        gray
    );
}