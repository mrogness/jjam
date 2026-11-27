#include "PNGImgWrite.h"
#include "CameraInitException.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <libcamera/camera.h>
#include <libcamera/camera_manager.h>
#include <libcamera/framebuffer_allocator.h>
#include <libcamera/stream.h>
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
#include <libcamera/stream.h>

#include <sys/mman.h>
#include <linux/dma-buf.h>
#include <sys/ioctl.h>
#include <cerrno>

#include <libyuv.h>
#include <pngwriter.h>

using namespace libcamera;
using namespace std::chrono_literals;

namespace RPiCamera{

    /**
    \class CameraConfig
    Separate class to manage camera configurations
     */
    class CameraConfig{
    private:
        std::shared_ptr<Camera> camera; /** Camera object to make configs */
        std::shared_ptr<CameraConfiguration> config; /** libcamera configuration object */
    
    public:
        /**
        Default constructor. Only use in class constructors
        \brief Default constructor
         */
        CameraConfig() = default;

        /**
        Main constructor. Spins up config objects based on camera and role
        \brief Main constructor

        @param camera @c std::shared_ptr<Camera> libcamera object to make configs for
        @param role @c StreamRole Role to configure this camera for
         */
        CameraConfig(std::shared_ptr<Camera> camera, StreamRole role) : camera(camera){
            config = camera->generateConfiguration({ role });
        }

        /**
        Easy method to check if a camera matches the camera this config is for
        \brief Compare another camera to this configured camera

        @param otherCamera @c std::shared_ptr<Camera> Other camera to compare
         */
        bool camerasEqual(std::shared_ptr<Camera> otherCamera){
            return camera == otherCamera;
        }
        
        /**
        Get a @c StreamConfiguration configurator for this camera configuration
         */
        StreamConfiguration &getStreamConfig(){ return config->at(0); }

        /**
        libcamera @c CameraConfiguration getter
         */
        std::shared_ptr<CameraConfiguration> getConfiguration(){ return config; }

        /**
        Configure the resolution of this camera

        @param width @c int width this camera should capture
        @param height @c int height this camera should capture
         */
        void setResolution(int width, int height){
            getStreamConfig().size.width = width;
            getStreamConfig().size.height = height;
        }

        /**
        Close the libcamera @c CameraConfiguration object. This method is called
        in the @c CameraConfig deconstructor
         */
        void close(){
            config.reset();
        }

        ~CameraConfig(){
            close();
        }
    };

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
        CameraConfig config; /** Configuration holder object */

        // Frame buffers
        std::unique_ptr<libcamera::FrameBufferAllocator> allocator;
        Stream *bufferStream;
        std::vector<std::unique_ptr<Request>> allocatorRequests;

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
        Set the active camera and initialize current ID. Also initializes @c FrameBufferAllocator
        for the camera.

        \brief Set the active camera and initialize current ID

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

            // Initialize frame buffer allocator
            allocator = std::make_unique<FrameBufferAllocator>(camera);
        }

        /**
        Create and return a \ref CameraConfig object for the selected camera

        \throws CameraInitException Throw if there is no active camera
        @param role @c libcamera::StreamRole StreamRole that the camera should use
         */
        CameraConfig createConfig(StreamRole role){
            if(camID == ""){
                throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
            }

            return CameraConfig(camera, role);
        }

        /**
        Set and validate configurations of this camera based on configurations provided.
        Configurations should apply to the same camera as the active camera. Also allocates
        frame buffers according to config.

        \brief Set and validate configurations of this camera
        
        \brief Set and validate configurations of this camera
        \throws CameraInitException If there is no active camera or the configs aren't for
        the active camera (use \ref setActiveCamera() and \ref createConfig() before this method).
        Also thrown if frame buffers couldn't be allocated.
        @param configs \ref CameraConfig Configurations to validate with the active camera.
         */
        void makeConfiguration(CameraConfig configs){
            if(camID == ""){
                throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
            }

            if(!configs.camerasEqual(camera)){
                throw CameraInitException("Given configuration doesn't match this camera. Try the createConfig() method.", 21);
            }

            config = configs;

            config.getConfiguration()->validate();
            std::cout << "Validated config: " << config.getStreamConfig().toString() << std::endl;
            camera->configure(config.getConfiguration().get());

            // Allocate frame buffers
            std::cout << "Allocating frame buffers... ";
            for(StreamConfiguration &cfg : *config.getConfiguration()){
                int ret = allocator->allocate(cfg.stream());
                if(ret < 0){
                    throw CameraInitException("Couldn't allocate frame buffers", 25);
                }

                size_t allocated = allocator->buffers(cfg.stream()).size();
            }
            std::cout << "...done" << std::endl;

            // Set frame buffer pointers
            bufferStream = config.getStreamConfig().stream();
            const std::vector<std::unique_ptr<FrameBuffer>> &buffers = allocator->buffers(bufferStream);

            // Create requests
            for(unsigned int i = 0; i < buffers.size(); ++i){
                std::unique_ptr<Request> request = camera->createRequest();
                if(!request){
                    throw CameraInitException("Can't create allocate request", 27);
                }

                const std::unique_ptr<FrameBuffer> &buffer = buffers[i];
                int ret = request->addBuffer(bufferStream, buffer.get());
                if(ret < 0){
                    throw CameraInitException("Can't set buffer for request", 26);
                }

                allocatorRequests.push_back(std::move(request));
            }
        }

        /**
        Close all resources used by RPiCamera. The object destructor
        calls this method.

        \brief Close all resources used by RPiCamera
         */
        void close(){
            camera->stop();
            allocator->free(bufferStream);
            allocator.reset();
            config.close();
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