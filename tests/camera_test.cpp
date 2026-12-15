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

TEST_F(MockCameraTest, TestSetActiveCamEmptyList){
    MockRPiCamera mockCam;
    EXPECT_CALL(mockCam, getAvailableCameras())
        .WillOnce(testing::Return(std::vector<std::string>{}));

    EXPECT_CALL(mockCam, setActiveCamera(testing::_)).Times(0);

    EXPECT_FALSE(initFirstCam(mockCam));
}

TEST_F(MockCameraTest, TestSetActiveCam){
    MockRPiCamera mockCam;
    EXPECT_CALL(mockCam, getAvailableCameras())
        .WillOnce(testing::Return(std::vector<std::string>{"TestCam"}));

    EXPECT_CALL(mockCam, setActiveCamera(testing::_)).Times(1);

    EXPECT_TRUE(initFirstCam(mockCam));
}

}