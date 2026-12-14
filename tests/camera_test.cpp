#include <gtest/gtest.h>
#include "../camera/RPiCamera.h"

namespace RPiCamera::Test{
class CameraTest : public testing::Test {
protected:
    RPiCamera cam;
    std::string vID = "";
    
    CameraTest(){
        cam = RPiCamera();

        for(std::string &id : cam.getAvailableCameras()){
            if(id.find("Sensor A") != std::string::npos){
                vID = id;
            }
        }
    }
};
}