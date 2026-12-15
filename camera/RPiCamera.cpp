#include "RPiCamera.h"

#include <iostream>
#include <stdexcept>

using namespace libcamera;

namespace RPiCamera {

RPiCamera::RPiCamera() {
    camManager = std::make_unique<CameraManager>();
    camManager->start();
    cameras = camManager->cameras();
}

RPiCamera::~RPiCamera() {
    close();
}

std::vector<std::string> RPiCamera::getAvailableCameras() const {
    // Get ids, return those as a vector
    std::vector<std::string> result;
    result.reserve(cameras.size());
    for(const std::shared_ptr<Camera> &camera : cameras){
        result.push_back(camera->id());
    }

    return result;
}

void RPiCamera::setActiveCamera(std::string id) {
    if (cameras.empty()) {
        throw CameraInitException("No cameras available to set", 15);
    }

    if (!camID.empty()) {
        throw CameraInitException("Active camera already set", 15);
    }

    std::shared_ptr<Camera> selected = camManager->get(id);
    if (!selected || selected->acquire() < 0) {
        throw CameraInitException("Couldn't acquire camera " + id, 17);
    }

    camID = id;
    camera = selected;
    allocator = std::make_unique<FrameBufferAllocator>(camera);
}

CameraConfig RPiCamera::createConfig(StreamRole role) {
    if (camID.empty()) {
        throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
    }

    return CameraConfig(camera, role);
}

bool RPiCamera::makeConfiguration(CameraConfig configs) {
    if (camID.empty()) {
        throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
    }

    if (!configs.camerasEqual(camera)) {
        throw CameraInitException(
            "Given configuration doesn't match this camera. Try the createConfig() method.", 21);
    }

    if (running) {
        return false;
    }

    config = configs;

    if (config.getConfiguration()->validate() == CameraConfiguration::Invalid) {
        throw CameraInitException("Camera configuration is invalid", 22);
    }
    std::cout << "Validated config: " << config.getStreamConfig().toString() << std::endl;

    if (camera->configure(config.getConfiguration().get()) < 0) {
        throw CameraInitException("Couldn't apply configuration to camera", 23);
    }

    // Start from a clean slate if this is a reconfiguration
    allocatorRequests.clear();
    if (bufferStream) {
        allocator->free(bufferStream);
        bufferStream = nullptr;
    }

    std::cout << "Allocating frame buffers... ";
    for (StreamConfiguration &cfg : *config.getConfiguration()) {
        if (allocator->allocate(cfg.stream()) < 0) {
            throw CameraInitException("Couldn't allocate frame buffers", 25);
        }
    }
    std::cout << "...done" << std::endl;

    bufferStream = config.getStreamConfig().stream();
    const std::vector<std::unique_ptr<FrameBuffer>> &buffers = allocator->buffers(bufferStream);

    for (const std::unique_ptr<FrameBuffer> &buffer : buffers) {
        std::unique_ptr<Request> request = camera->createRequest();
        if (!request) {
            throw CameraInitException("Can't create request", 27);
        }

        if (request->addBuffer(bufferStream, buffer.get()) < 0) {
            throw CameraInitException("Can't set buffer for request", 26);
        }

        allocatorRequests.push_back(std::move(request));
    }

    return true;
}

bool RPiCamera::setRequestHandler(
        std::shared_ptr<RequestHandler::AbstractRequestHandler> handler) {
    if (camID.empty()) {
        throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
    }

    if (!config.getInit()) {
        throw CameraInitException("Camera configurations must be made before request handling", 30);
    }

    if (running) {
        return false;
    }

    if (!handler) {
        throw CameraInitException("Request handler must not be null", 32);
    }

    // Disconnect any previous handler before connecting a new one
    if (requestHandler) {
        camera->requestCompleted.disconnect(requestHandler.get());
    }

    // Prepare RequestHandler
    requestHandler = std::move(handler);
    requestHandler->setCamera(camera);

    // Run request setup code before connecting
    requestHandler->setup();
    camera->requestCompleted.connect(requestHandler.get(),
        &RequestHandler::AbstractRequestHandler::fulfillRequest);

    return true;
}

void RPiCamera::startCamera() {
    if (camID.empty()) {
        throw CameraInitException("No active camera. Try the setActiveCamera() method.", 16);
    }

    if (!config.getInit()) {
        throw CameraInitException("Camera configurations must be made before request handling", 30);
    }

    if (!requestHandler) {
        throw CameraInitException("Camera cannot run without a request handler", 31);
    }

    if (running) {
        throw CameraInitException("Camera already started; cannot start again", 30);
    }

    if (camera->start() < 0) {
        throw CameraInitException("Camera failed to start", 33);
    }
    running = true;

    for (std::unique_ptr<Request> &request : allocatorRequests) {
        if (camera->queueRequest(request.get()) < 0) {
            stopCamera();
            throw CameraInitException("Couldn't queue request", 34);
        }
    }
}

void RPiCamera::stopCamera() {
    if (!running) {
        return;
    }

    camera->stop();
    running = false;

    if (requestHandler) {
        requestHandler->end();
    }
}

void RPiCamera::close() {
    stopCamera();

    if (camera && requestHandler) {
        camera->requestCompleted.disconnect(requestHandler.get());
    }

    // Requests reference the buffers, so they go before the allocator frees them
    allocatorRequests.clear();
    if (allocator) {
        if (bufferStream) {
            allocator->free(bufferStream);
        }
        allocator.reset();
    }
    bufferStream = nullptr;

    if (config.getInit()) {
        config.close();
    }

    if (camera) {
        camera->release();
        camera.reset();
    }
    camID.clear();

    cameras.clear();
    if (camManager) {
        camManager->stop();
        camManager.reset();
    }

    // Run finish code now that resources are closed
    if (requestHandler) {
        requestHandler->finish();
        requestHandler.reset();
    }
}

std::string RPiCamera::getActiveCameraID(){
    return camera->id();
}

} // namespace RPiCamera