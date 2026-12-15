# cmake_minimum_required(VERSION 3.20)
# project(JJAM LANGUAGES C CXX)

# set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)

# option(JJAM_BUILD_APP "Build the Raspberry Pi application and device backends" ON)
# include(CTest)

# # The same loop is linked by the application and by hardware-free unit tests.
# add_library(hardware_loop src/hardware_loop.cpp src/button_input.cpp
#   src/command_input.cpp)
# target_include_directories(hardware_loop PUBLIC
#   "${CMAKE_CURRENT_SOURCE_DIR}/src"
#   "${CMAKE_CURRENT_SOURCE_DIR}/tts/include"
# )

# add_subdirectory(display)

# if(JJAM_CAMERA AND NOT JJAM_BUILD_APP)
#   find_package(PkgConfig REQUIRED)
#   add_subdirectory(camera)
# endif()

# if(JJAM_BUILD_APP)
#   find_package(PkgConfig REQUIRED)
#   # Existing camera sources are linked directly; camera/ remains unchanged.
#   pkg_check_modules(LIBCAMERA REQUIRED IMPORTED_TARGET libcamera)
#   list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/camera/pngwriter")
#   find_package(PNGwriter 0.7.0 CONFIG REQUIRED)
#   find_library(LIBYUV_LIBRARY NAMES yuv REQUIRED)
#   add_subdirectory(camera)
#   add_subdirectory(tts)
#   pkg_check_modules(TESSERACT REQUIRED IMPORTED_TARGET tesseract)
#   pkg_check_modules(LEPTONICA REQUIRED IMPORTED_TARGET lept)
#   find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)

#   add_executable(ocr_app src/main.cpp src/buttons_lgpio.cpp ocr/ocr.cpp
#     ocr/pipeline.cpp ocr/ImageSetup.cpp ocr/preprocessor.cpp
#     ocr/textFinder.cpp ocr/deskewer.cpp camera/RPiCamera.cpp
#     camera/PNGImgWrite.cpp)
#   target_include_directories(ocr_app PRIVATE ${OpenCV_INCLUDE_DIRS})
#   target_link_libraries(ocr_app PRIVATE hardware_loop display tts ${LGPIO_LIBRARY}
#     PkgConfig::TESSERACT PkgConfig::LEPTONICA
#     PkgConfig::LIBCAMERA PNGwriter::PNGwriter ${LIBYUV_LIBRARY}
#     ${OpenCV_LIBS})
#   target_compile_features(ocr_app PRIVATE cxx_std_20)
#   target_compile_definitions(ocr_app PRIVATE
#     PIPER_EXECUTABLE_DEFAULT="${PIPER_EXECUTABLE}"
#     PIPER_MODEL_DEFAULT="${PIPER_MODEL}"
#   )
# endif()

# if(BUILD_TESTING)
#   add_subdirectory(tests)
# endif()

cmake_minimum_required(VERSION 3.20)


project(TextPipeline)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(OpenCV REQUIRED)
find_package(Tesseract CONFIG REQUIRED)


add_executable(
    TextPipeline
    main.cpp
    ocr/imageSetup.cpp
    ocr/preprocessor.cpp
    ocr/textFinder.cpp
    ocr/deskewer.cpp
    ocr/pipeline.cpp
    ocr/ocr.cpp
)


target_link_libraries(
    TextPipeline
    PRIVATE
    ${OpenCV_LIBS}
    Tesseract::libtesseract
)
