#include <gtest/gtest.h>

#include "imageSetup.h"


TEST(ImageSetupTest, ReturnsFalseForMissingFile)
{
    cv::Mat image;

    EXPECT_FALSE(
        loadImage(
            "does_not_exist.png",
            image
        )
    );
}

TEST(ImageSetupTest, LoadsValidImage)
{
    cv::Mat input =
        cv::Mat::zeros(
            100,
            100,
            CV_8UC3
        );

    cv::imwrite(
        "test_image.png",
        input
    );

    cv::Mat image;

    EXPECT_TRUE(
        loadImage(
            "test_image.png",
            image
        )
    );

    EXPECT_FALSE(image.empty());
}