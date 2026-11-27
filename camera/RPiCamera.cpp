#include "PNGImgWrite.h"
#include "CameraInitException.h"
#include "CameraConfig.h"
#include "RequestHandler.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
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
#include <libcamera/camera.h>
#include <libcamera/camera_manager.h>
#include <libcamera/framebuffer_allocator.h>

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
        // std::promise<std::unique_ptr<PNGImgWrite>> writerPromise; /** Promise of PNGwriter object */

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

        // Request handler
        std::shared_ptr<RequestHandler> requestHandler;

        // Keep track of running camera
        bool running = false;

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

        @brief Set and validate configurations of this camera
        
        @throws CameraInitException If there is no active camera or the configs aren't for
        the active camera (use @ref setActiveCamera() and @ref createConfig() before this method).
        Also thrown if frame buffers couldn't be allocated.
        @param configs \ref CameraConfig Configurations to validate with the active camera.
        
        @returns @c true if operation completes successfully, @c false otherwise
         */
        bool makeConfiguration(CameraConfig configs){
            if(camID == ""){
                throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
            }

            if(!configs.camerasEqual(camera)){
                throw CameraInitException("Given configuration doesn't match this camera. Try the createConfig() method.", 21);
            }

            if(running){
                return false;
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

            return true;
        }

        /**
        @brief Set the @ref RequestHandler object to use when handling requests

        @param handler @c std::shared_ptr<RequestHandler> New RequestHandler
        
        @throws CameraInitException If no camera or configuration is initialized

        @return @c true if action is completed successfully, @c false otherwise
         */
        bool setRequestHandler(std::shared_ptr<RequestHandler> handler){
            if(camID == ""){
                throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
            }

            if(!config.getInit()){
                throw CameraInitException("Camera configurations must be made before request handling", 30);
            }

            if(running){
                return false;
            }

            // Disconnect if we've already initialized a requestHandler before
            // connecting a new one
            if(requestHandler){
                camera->requestCompleted.disconnect(requestHandler.get());
            }

            requestHandler = handler;

            // Run request setup code before connecting
            requestHandler->setup();
            camera->requestCompleted.connect(requestHandler.get(), &RequestHandler::fulfillRequest);

            return true;
        }

        /**
        @brief Start the camera and queue requests.

        @throws @ref CameraInitException if unready (this should be the last step in initialization)
         */
        void startCamera(){
            if(camID == ""){
                throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
            }

            if(!config.getInit()){
                throw CameraInitException("Camera configurations must be made before request handling", 30);
            }

            if(!requestHandler){
                throw CameraInitException("Camera cannot run without a request handler", 31);
            }

            if(running){
                throw CameraInitException("Camera already started; cannot start again", 30);
            }

            // All ready
            running = true;
            camera->start();
            for(std::unique_ptr<Request> &request : allocatorRequests){
                camera->queueRequest(request.get());
            }

            requestHandler->end();
        }

        /**
        Close all resources used by RPiCamera. The object destructor
        calls this method.

        \brief Close all resources used by RPiCamera
         */
        void close(){
            if(camera){
                camera->stop();
            }

            if(allocator){
                allocator->free(bufferStream);
                allocator.reset();
            }

            if(requestHandler){
                camera->requestCompleted.disconnect(requestHandler.get());
            }

            if(config.getInit()){
                config.close();
            }

            if(camera){
                camera->release();
                camera.reset();
            }
            
            cameras.clear();
            camManager->stop();

            // Run finish code in request handler
            if(requestHandler){
                requestHandler->finish();
            }
        }

        ~RPiCamera(){
            if(camera){
                camera->stop();
            }

            if(allocator){
                allocator->free(bufferStream);
                allocator.reset();
            }

            if(requestHandler){
                camera->requestCompleted.disconnect(requestHandler.get());
            }

            if(config.getInit()){
                config.close();
            }

            if(camera){
                camera->release();
                camera.reset();
            }
            
            cameras.clear();
            camManager->stop();
        }
    };
}