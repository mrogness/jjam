#include <iostream>
#include <vector>

#include <opencv2/opencv.hpp>

#include "ocr/imageSetup.h"
#include "ocr/preprocessor.h"
#include "ocr/textFinder.h"
#include "ocr/deskewer.h"
#include "ocr/pipeline.h"
#include "ocr/ocr.h"

int main()
{
    try
    {
        const std::string imagePath =
            "ocr/images/debug_MVP.png";

        const std::string processedPath =
            "ocr/images/processed.png";

        const std::string textPath =
            "ocr/text/text_out.txt";

        if (!runPipeline(
                imagePath,
                processedPath))
        {
            throw std::runtime_error(
                "Pipeline failed");
        }

        if (!runOCR(
                processedPath,
                textPath))
        {
            throw std::runtime_error(
                "OCR failed");
        }

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr
            << "Exception: "
            << e.what()
            << std::endl;

        return -1;
    }
}