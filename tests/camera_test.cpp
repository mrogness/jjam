#include "gtest/gtest.h"
#include <gtest/gtest.h>
#include <libcamera/libcamera.h>
#include "../camera/RPiCamera.h"
#include "camera/CameraInitException.h"

namespace RPiCamera::Test{
class CameraTest : public testing::Test {
protected:
    RPiCamera cam;
};

TEST_F(CameraTest, TestPrematureSetup){
    EXPECT_THROW(cam.startCamera(), CameraInitException);
}

TEST_F(CameraTest, TestPrematureSetup2){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    cam.makeConfiguration(cam.createConfig(libcamera::StreamRole::StillCapture));
    EXPECT_THROW(cam.startCamera(), CameraInitException);
}

TEST_F(CameraTest, TestSetActiveCam){
    std::string thisID;

    if(cam.getAvailableCameras().size() > 0){
        thisID = cam.getAvailableCameras()[0];
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    cam.setActiveCamera(thisID);
    EXPECT_EQ(cam.getActiveCameraID(), thisID);
}

TEST_F(CameraTest, TestCreateConfigNoCamera){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    EXPECT_THROW(cam.createConfig(libcamera::StreamRole::StillCapture), CameraInitException);
}

}