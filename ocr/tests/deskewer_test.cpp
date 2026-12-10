#include <gtest/gtest.h>

#include "deskewer.h"
TEST(DeskewerTest, ReturnsFalseForEmptyImage)
{
    cv::Mat image;
    cv::Mat output;

    TextLocation region;

    EXPECT_FALSE(
        deskewRegion(
            image,
            region,
            output
        )
    );
}

TEST(DeskewerTest, ProducesOutputImage)
{
    cv::Mat image =
        cv::Mat::zeros(
            300,
            300,
            CV_8UC3
        );

    TextLocation region;

    region.rotatedBox =
        cv::RotatedRect(
            cv::Point2f(150,150),
            cv::Size2f(100,40),
            15.0f
        );

    cv::Mat output;

    EXPECT_TRUE(
        deskewRegion(
            image,
            region,
            output
        )
    );

    EXPECT_FALSE(output.empty());
}