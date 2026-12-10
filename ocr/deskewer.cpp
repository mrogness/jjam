/**
 * @file deskewer.cpp
 * @brief Implementation of image deskewing functions.
 */

#include "deskewer.h"

#include <iostream>
#include <vector>

/**
 * @brief Orders rotated rectangle corners into a consistent order.
 *
 * The points are arranged as:
 * - top-left
 * - top-right
 * - bottom-right
 * - bottom-left
 *
 * This ordering is required when constructing a perspective
 * transformation matrix.
 */
static std::vector<cv::Point2f>
orderPoints(const cv::Point2f corners[4])
{
    std::vector<cv::Point2f> pts(
        corners,
        corners + 4
    );

    std::vector<cv::Point2f> ordered(4);

    double minSum = pts[0].x + pts[0].y;
    double maxSum = minSum;

    int topLeft = 0;
    int bottomRight = 0;

    double minDiff = pts[0].x - pts[0].y;
    double maxDiff = minDiff;

    int topRight = 0;
    int bottomLeft = 0;

    for (int i = 1; i < 4; ++i)
    {
        double sum =
            pts[i].x + pts[i].y;

        double diff =
            pts[i].x - pts[i].y;

        if (sum < minSum)
        {
            minSum = sum;
            topLeft = i;
        }

        if (sum > maxSum)
        {
            maxSum = sum;
            bottomRight = i;
        }

        if (diff > maxDiff)
        {
            maxDiff = diff;
            topRight = i;
        }

        if (diff < minDiff)
        {
            minDiff = diff;
            bottomLeft = i;
        }
    }

    ordered[0] = pts[topLeft];
    ordered[1] = pts[topRight];
    ordered[2] = pts[bottomRight];
    ordered[3] = pts[bottomLeft];

    return ordered;
}

bool deskewRegion(
    const cv::Mat& original,
    const TextLocation& region,
    cv::Mat& output)
{
    if (original.empty())
    {
        std::cout
            << "Original image is empty."
            << std::endl;

        return false;
    }

    std::cout
        << "Angle: "
        << region.rotatedBox.angle
        << std::endl;

    cv::Point2f corners[4];
    region.rotatedBox.points(corners);

    // Visualize the rotated bounding box.
    cv::Mat debugImage =
        original.clone();

    for (int i = 0; i < 4; ++i)
    {
        cv::line(
            debugImage,
            corners[i],
            corners[(i + 1) % 4],
            cv::Scalar(0, 255, 0),
            2
        );

        cv::circle(
            debugImage,
            corners[i],
            5,
            cv::Scalar(0, 0, 255),
            -1
        );
    }

    cv::imwrite(
        "debug/07_rotated_box.png",
        debugImage
    );

    float width =
        region.rotatedBox.size.width;

    float height =
        region.rotatedBox.size.height;

    // Ensure the output region is wider than it is tall.
    if (width < height)
    {
        std::swap(width, height);
    }

    // Order the source points for perspective correction.
    std::vector<cv::Point2f> src =
        orderPoints(corners);

    // Define the destination rectangle.
    std::vector<cv::Point2f> dst =
    {
        cv::Point2f(0.0f, 0.0f),
        cv::Point2f(width - 1.0f, 0.0f),
        cv::Point2f(width - 1.0f, height - 1.0f),
        cv::Point2f(0.0f, height - 1.0f)
    };

    // Compute the perspective transformation matrix.
    cv::Mat transform =
        cv::getPerspectiveTransform(
            src,
            dst
        );

    // Warp the selected region into a deskewed rectangle.
    cv::warpPerspective(
        original,
        output,
        transform,
        cv::Size(
            static_cast<int>(width),
            static_cast<int>(height)
        ),
        cv::INTER_CUBIC,
        cv::BORDER_REPLICATE
    );

    // Save the deskewed region for debugging.
    cv::imwrite(
        "debug/08_deskewed.png",
        output
    );

    return true;
}