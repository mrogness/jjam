#ifndef RPICAMERA_IRPICAMERA_H
#define RPICAMERA_IRPICAMERA_H

#include "CameraConfig.h"
#include "RequestHandler/RequestHandler.h"

#include <libcamera/libcamera.h>

#include <memory>
#include <string>
#include <vector>

namespace RPiCamera {

/**
 * @class IRPiCamera
 * @brief Abstract interface for RPiCamera to support dependency injection and mocking.
 */
class IRPiCamera {
public:
    virtual ~IRPiCamera() = default;

    /** @brief Get the ids of cameras available on this system. */
    virtual std::vector<std::string> getAvailableCameras() const = 0;

    /**
     * @brief Set the active camera, acquire it, and create its frame buffer allocator.
     */
    virtual void setActiveCamera(std::string id) = 0;

    /**
     * @brief Create a CameraConfig for the active camera.
     */
    virtual CameraConfig createConfig(libcamera::StreamRole role) = 0;

    /**
     * @brief Validate and apply a configuration, allocate buffers, and create requests.
     */
    virtual bool makeConfiguration(CameraConfig configs) = 0;

    /**
     * @brief Set the handler for completed requests. Calls its setup() method.
     */
    virtual bool setRequestHandler(std::shared_ptr<RequestHandler::AbstractRequestHandler> handler) = 0;

    /**
     * @brief Start the camera and queue requests. This is the last initialization step.
     */
    virtual void startCamera() = 0;

    /**
     * @brief Stop the camera, then run the request handler's end() method.
     */
    virtual void stopCamera() = 0;

    /** @brief Whether the camera is currently started. */
    virtual bool isRunning() const = 0;

    /**
     * @brief Close all resources used by RPiCamera. Safe to call more than once.
     */
    virtual void close() = 0;

    /**
     * @brief Return ID of active camera.
     */
    virtual std::string getActiveCameraID() = 0;
};

} // namespace RPiCamera

#endif // RPICAMERA_IRPICAMERA_H