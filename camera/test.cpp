#include "CameraInitException.h"
#include "RPiCamera.h"
#include "CameraConfig.h"
#include "RequestHandler/CameraInfo.h"
#include "RequestHandler/RequestHandleException.h"
#include "RequestHandler/StillFramePNG.h"
#include <libcamera/libcamera.h>

#include <memory>
#include <vector>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

int main(){
    RPiCamera::RPiCamera cam;

    std::vector<std::string> cameras = cam.getAvailableCameras();
    std::cout << "Cameras:" << std::endl;
    for(const std::string &id : cameras){
        std::cout << id << std::endl;
    }
    std::cout << std::endl;
    
    if(cameras.empty()){
        std::cout << "Camera list empty!" << std::endl;
        cam.close();
        return 0;
    }

    try{
        cam.setActiveCamera(cameras[0]);

        // Configure
        RPiCamera::CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
        cam.makeConfiguration(config);
        cam.setRequestHandler(std::make_shared<RPiCamera::RequestHandler::StillFramePNG>("capture.png", true));

        cam.startCamera();
        std::this_thread::sleep_for(3000ms);
        cam.close();
        
        return 0;
    }
    catch(RPiCamera::CameraInitException e){
        std::cerr << e.what() << std::endl;
        cam.close();
        return e.code();
    }
    catch(RPiCamera::RequestHandler::RequestHandleException e){
        std::cerr << e.what() << std::endl;
        cam.close();
        return e.code();
    }
}