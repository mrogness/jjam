#include "camera/IRPiCamera.h"
#include "mocks/mock_rpicamera.h"
#include "gtest/gtest.h"
#include <gtest/gtest.h>
#include "gmock/gmock.h"

#include <libcamera/libcamera.h>
#include "../camera/RPiCamera.h"

namespace RPiCamera::Test{
class CameraTest : public testing::Test {
protected:
    RPiCamera cam;
};

class MockCameraTest : public testing::Test{
protected:
    bool initFirstCam(IRPiCamera& cam){
        auto cameras = cam.getAvailableCameras();
        if(cameras.empty()){
            return false;
        }

        cam.setActiveCamera(cameras[0]);
        return true;
    }
};

TEST_F(CameraTest, TestUninitErr){
    EXPECT_THROW(cam.startCamera(), CameraInitException);
}

TEST_F(CameraTest, TestUninitErr2){
    if(vID != ""){
        cam.setActiveCamera(vID);
    }
    else if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find virtual camera";
    }
    
    cam.makeConfiguration(cam.createConfig(libcamera::StreamRole::StillCapture));
    EXPECT_THROW(cam.startCamera(), CameraInitException);
}

}