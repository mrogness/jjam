#include <gtest/gtest.h>

#include "textFinder.h"

TEST(TextFinderTest, ReturnsFalseForEmptyOriginal)
{
    cv::Mat original;
    cv::Mat working;
    std::vector<TextLocation> regions;

    EXPECT_FALSE(
        detectTextRegions(
            original,
            working,
            regions
        )
    );
}

TEST(TextFinderTest, DetectsSimpleTextRegion)
{
    cv::Mat original =
        cv::Mat::zeros(
            300,
            500,
            CV_8UC3
        );

    cv::putText(
        original,
        "TEST",
        cv::Point(50,150),
        cv::FONT_HERSHEY_SIMPLEX,
        2,
        cv::Scalar(255,255,255),
        3
    );

    cv::Mat working;

    ASSERT_TRUE(
        createWorkingImage(
            original,
            working
        )
    );

    std::vector<TextLocation> regions;

    EXPECT_TRUE(
        detectTextRegions(
            original,
            working,
            regions
        )
    );

    EXPECT_FALSE(regions.empty());
}