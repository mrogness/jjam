#include "RPiCamera.h"
#include "CameraConfig.h"
#include "RequestHandler/Empty.h"
#include <libcamera/libcamera.h>

#include <memory>
#include <vector>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

int main(){
    RPiCamera::RPiCamera cam = RPiCamera::RPiCamera();

    std::vector<std::shared_ptr<libcamera::Camera>> cameras = cam.getAvailableCameras();
    std::cout << "Cameras:" << std::endl;
    for(const std::shared_ptr<libcamera::Camera> &camera : cameras){
        std::cout << camera->id() << std::endl;
    }
    std::cout << std::endl;
    
    if(cameras.empty()){
        std::cout << "Camera list empty!" << std::endl;
        cam.close();
        return 0;
    }

    cam.setActiveCamera(0);

    // Configure
    RPiCamera::CameraConfig config = cam.createConfig(libcamera::StreamRole::StillCapture);
    cam.makeConfiguration(config);
    cam.setRequestHandler(std::make_shared<RPiCamera::RequestHandler::Empty>());

    cam.startCamera();
    std::this_thread::sleep_for(3000ms);
    cam.close();
}