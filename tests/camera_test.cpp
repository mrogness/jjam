#include "gmock/gmock.h"
#include "libcamera/camera.h"
#include "mocks/mock_request_handler.h"
#include "gtest/gtest.h"
#include <gtest/gtest.h>
#include <libcamera/libcamera.h>
#include "camera/RPiCamera.h"
#include "camera/CameraInitException.h"
#include "camera/RequestHandler/Empty.h"

using namespace testing;

namespace RPiCamera::Test{
class CameraTest : public Test {
protected:
    RPiCamera cam;

    ~CameraTest(){
        cam.close();
    }
};

class TestRequestHandler : public Test {
protected:
    RPiCamera cam;

    void expectSequence(MockRequestHandler &mock){
        InSequence sequence;
        EXPECT_CALL(mock, setup());
        EXPECT_CALL(mock, fulfillRequest(_));
        EXPECT_CALL(mock, end());
        EXPECT_CALL(mock, finish());
    }

    ~TestRequestHandler(){ cam.close(); }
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
    EXPECT_THROW(cam.createConfig(libcamera::StreamRole::StillCapture), CameraInitException);
}

TEST_F(CameraTest, TestIsRunning1){
    EXPECT_FALSE(cam.isRunning());
}

TEST_F(TestRequestHandler, TestIsRunning2){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);
    cam.setRequestHandler(std::make_shared<MockRequestHandler>());
    cam.startCamera();

    EXPECT_TRUE(cam.isRunning());
    cam.close();
}

TEST_F(CameraTest, PrematureSetReqHandler1){
    EXPECT_THROW(cam.setRequestHandler(std::make_shared<RequestHandler::Empty>()), CameraInitException);
}

TEST_F(CameraTest, PrematureSetReqHandler2){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    EXPECT_THROW(cam.setRequestHandler(std::make_shared<RequestHandler::Empty>()), CameraInitException);
}

TEST_F(CameraTest, NullReqHandler){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);

    EXPECT_THROW(cam.setRequestHandler(nullptr), CameraInitException);
}

TEST_F(TestRequestHandler, RequestMethodsExecuted){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);
    cam.setRequestHandler(std::make_shared<MockRequestHandler>());
    cam.startCamera();

    EXPECT_TRUE(cam.isRunning());
    cam.close();
}

TEST_F(TestRequestHandler, SetReqHandlerFalseWhenRunnning){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);
    cam.setRequestHandler(std::make_shared<MockRequestHandler>());
    cam.startCamera();

    EXPECT_FALSE(cam.setRequestHandler(std::make_shared<MockRequestHandler>()));
}

TEST_F(TestRequestHandler, SetReqHandlerTrueOnSuccess){
    if(cam.getAvailableCameras().size() > 0){
        cam.setActiveCamera(cam.getAvailableCameras()[0]);
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);

    EXPECT_TRUE(cam.setRequestHandler(std::make_shared<MockRequestHandler>()));
}
}