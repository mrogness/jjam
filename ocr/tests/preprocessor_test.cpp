#include <gtest/gtest.h>

#include "preprocessor.h"

TEST(PreprocessorTest, ReturnsFalseForEmptyImage)
{
    cv::Mat original;
    cv::Mat working;

    EXPECT_FALSE(
        createWorkingImage(
            original,
            working
        )
    );
}

TEST(PreprocessorTest, CreatesWorkingImage)
{
    cv::Mat original =
        cv::Mat::zeros(
            100,
            100,
            CV_8UC3
        );

    cv::Mat working;

    EXPECT_TRUE(
        createWorkingImage(
            original,
            working
        )
    );

    EXPECT_FALSE(working.empty());
}

TEST(PreprocessorTest, ConvertsSixteenBitImageForThresholding)
{
    cv::Mat original =
        cv::Mat::zeros(
            100,
            100,
            CV_16UC3
        );
    cv::putText(
        original,
        "TEST",
        cv::Point(5, 65),
        cv::FONT_HERSHEY_SIMPLEX,
        1.5,
        cv::Scalar(65535, 65535, 65535),
        3
    );

    cv::Mat working;

    ASSERT_TRUE(createWorkingImage(original, working));
    EXPECT_EQ(working.type(), CV_8UC1);
}
