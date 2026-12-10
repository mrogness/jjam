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