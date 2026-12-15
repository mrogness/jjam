#include "gtest/gtest.h"
#include <gtest/gtest.h>
#include <libcamera/libcamera.h>
#include "../camera/RPiCamera.h"

namespace RPiCamera::Test{
class CameraTest : public testing::Test {
protected:
    RPiCamera cam;
    std::string vID = "";
    
    CameraTest(){
        for(std::string &id : cam.getAvailableCameras()){
            if(id.find("Sensor A") != std::string::npos){
                vID = id;
            }
        }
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
        GTEST_SKIP() << "Could not find camera";
    }

    cam.makeConfiguration(cam.createConfig(libcamera::StreamRole::StillCapture));
    EXPECT_THROW(cam.startCamera(), CameraInitException);
}

TEST_F(CameraTest, TestSetActiveCam){
    std::string thisID;

    if(vID != ""){
        thisID = vID;
    }
    else if(cam.getAvailableCameras().size() > 0){
        thisID = cam.getAvailableCameras()[0];
    }
    else{
        GTEST_SKIP() << "Could not find camera";
    }

    cam.setActiveCamera(thisID);
    EXPECT_EQ(cam.getActiveCameraID(), thisID);
}

}