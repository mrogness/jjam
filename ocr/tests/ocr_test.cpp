#include <gtest/gtest.h>

#include "ocr.h"

TEST(OCRTest, ReturnsFalseForMissingImage)
{
    EXPECT_FALSE(
        runOCR(
            "missing.png",
            "output.txt"
        )
    );
}