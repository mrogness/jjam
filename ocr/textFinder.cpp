/**
 * @file textFinder.cpp
 * @brief Implementation of text region detection functions.
 */

#include "textFinder.h"

#include <iostream>

bool detectTextRegions(
    const cv::Mat& original,
    const cv::Mat& working,
    std::vector<TextLocation>& regions)
{
    if (original.empty())
    {
        std::cout
            << "Original image is empty."
            << std::endl;

        return false;
    }

    if (working.empty())
    {
        std::cout
            << "Working image is empty."
            << std::endl;

        return false;
    }

    regions.clear();

    std::vector<std::vector<cv::Point>>
        contours;

    // Find connected components that may contain text.
    cv::findContours(
        working,
        contours,
        cv::RETR_EXTERNAL,
        cv::CHAIN_APPROX_SIMPLE
    );

    // Filter contours and create text regions.
    for (const auto& contour : contours)
    {
        cv::Rect box =
            cv::boundingRect(contour);

        double area =
            cv::contourArea(contour);

        // Ignore small contours that are unlikely to contain text.
        if (area < 100)
        {
            continue;
        }

        if (box.width < 20)
        {
            continue;
        }

        if (box.height < 10)
        {
            continue;
        }

        // adding to try and ignore the lines showing up from shadows on the paper boarder
        if (box.width > original.cols * 0.8)
        {
            continue;
        }

        if (box.height > original.rows * 0.8)
        {
            continue;
        }

        TextLocation region;

        region.boundingBox = box;

        // Store a rotated bounding box for deskewing.
        region.rotatedBox =
            cv::minAreaRect(contour);

        // std::cout
        //     << "Contour angle: "
        //     << region.rotatedBox.angle
        //     << std::endl;

        regions.push_back(region);
    }

    // Merge all detected text regions into a single region.
    if (!regions.empty())
    {
        cv::Rect mergedBox =
            regions[0].boundingBox;

        for (size_t i = 1;
             i < regions.size();
             ++i)
        {
            mergedBox |=
                regions[i].boundingBox;
        }

        // Add padding around the merged text region.
        const int margin = 100;

        mergedBox.x -= margin;
        mergedBox.y -= margin;
        mergedBox.width += margin * 2;
        mergedBox.height += margin * 2;

        // Ensure the region remains inside image boundaries.
        mergedBox &= cv::Rect(
            0,
            0,
            original.cols,
            original.rows
        );

        // Save a visualization of the detected text region.
        cv::Mat debugImage =
            original.clone();

        cv::rectangle(
            debugImage,
            mergedBox,
            cv::Scalar(0, 255, 0),
            3
        );

        cv::imwrite(
            "debug/05_detected_regions.png",
            debugImage
        );

        // Save the merged region for debugging.
        cv::Mat mergedCrop =
            original(mergedBox).clone();

        cv::imwrite(
            "debug/06_merged_region.png",
            mergedCrop
        );

        regions.clear();

        TextLocation mergedRegion;

        mergedRegion.boundingBox =
            mergedBox;

        cv::Mat mask =
            working(mergedBox);

        std::vector<cv::Point> points;

        cv::findNonZero(
            mask,
            points
        );

        // Convert points back to image coordinates.
        for (auto& p : points)
        {
            p.x += mergedBox.x;
            p.y += mergedBox.y;
        }

        mergedRegion.rotatedBox =
            cv::minAreaRect(points);


        std::cout
            << "Merged angle: "
            << mergedRegion.rotatedBox.angle
            << std::endl;



        cv::Point2f corners[4];
        mergedRegion.rotatedBox.points(corners);

        for (int i = 0; i < 4; ++i)
        {
            cv::line(
                debugImage,
                corners[i],
                corners[(i + 1) % 4],
                cv::Scalar(0, 0, 255),
                2
            );
        }

        cv::imwrite(
            "debug/07_rotated_region.png",
            debugImage
        );    

        regions.push_back(
            mergedRegion
        );
    }

    std::cout
        << "Found "
        << regions.size()
        << " candidate text regions."
        << std::endl;

    return true;
}