#include "PNGImgWrite.h"
#include "CameraInitException.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <libcamera/camera_manager.h>
#include <libyuv/convert_argb.h>
#include <map>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>
#include <filesystem>
#include <cstdio>
#include <future>

#include <libcamera/libcamera.h>
#include <libcamera/framebuffer.h>
#include <libcamera/request.h>

#include <sys/mman.h>
#include <linux/dma-buf.h>
#include <sys/ioctl.h>
#include <cerrno>

#include <libyuv.h>
#include <pngwriter.h>

using namespace libcamera;
using namespace std::chrono_literals;

namespace RPiCamera{
    class RPiCamera{
    private:
        // Old Statics
        std::shared_ptr<Camera> camera; /** Pointer to active camera in use */
        std::promise<std::unique_ptr<PNGImgWrite>> writerPromise; /** Promise of PNGwriter object */

        // Camera Locals
        std::unique_ptr<CameraManager> camManager; /** Camera system information */
        std::vector<std::shared_ptr<Camera>> cameras; /** Cameras that are available */
        std::string camID = ""; /** System ID of camera currently in use */

        // Configurations
        std::unique_ptr<CameraConfiguration> config; /** Basic configurator object */
        StreamConfiguration &streamConfig; /** Stream configurator */

    public:
        /**
        Construct a RPiCamera object. Initialize CameraManager and populate
        list of available cameras

        \brief Construct a RPiCamera object
         */
        RPiCamera(){
            // Initialize CameraManager
            camManager = std::make_unique<CameraManager>();
            camManager->start();

            // Get all cameras
            cameras = camManager->cameras();
        }

        /**
        Get @c std::vector of cameras available
         */
        std::vector<std::shared_ptr<Camera>> getAvailableCameras(){
            return cameras;
        }

        /**
        Set the active camera and initialize current ID

        @param availableCameraIndex @c int Index of \ref getAvailableCameras() camera
        object of the camera to use
        \throws CameraInitException Throw exception if either no cameras were
        found or if there is already an active camera set
        \throws out_of_range Throw out of range exception if given index is outside
        the range of \ref getAvailableCameras() vector
         */
        void setActiveCamera(int availableCameraIndex){
            if(cameras.empty()){
                throw CameraInitException("No cameras available to set", 15);
            }

            if(camID != ""){
                throw CameraInitException("Active camera already set", 15);
            }

            if(availableCameraIndex > cameras.size() || availableCameraIndex < 0){
                throw std::out_of_range("Index must be inside range of getAvailableCameras() vector");
            }

            camID = cameras[availableCameraIndex]->id();
            camera = camManager->get(camID);
            camera->acquire();
        }

        /**
        Close all resources used by RPiCamera. The object destructor
        calls this method.

        \brief Close all resources used by RPiCamera
         */
        void close(){
            camera->stop();
            camera->release();
            camera.reset();
            cameras.clear();
            camManager->stop();
        }

        ~RPiCamera(){
            close();
        }
    };
}