#include <gtest/gtest.h>

#include "pipeline.h"

TEST(PipelineTest, ReturnsFalseForMissingImage)
{
    EXPECT_FALSE(
        runPipeline(
            "missing.png",
            "output.png"
        )
    );
}