#ifndef RPICAMERA_RPICAMERA_H
#define RPICAMERA_RPICAMERA_H

#include "CameraConfig.h"
#include "CameraInitException.h"
#include "RequestHandler/RequestHandler.h"
#include "IRPiCamera.h"

#include <libcamera/libcamera.h>

#include <memory>
#include <string>
#include <vector>

namespace RPiCamera {

/**
 * @class RPiCamera
 * @brief Object-oriented wrapper around libcamera for Raspberry Pi cameras.
 *
 * Typical order: setActiveCamera(), createConfig(), makeConfiguration(),
 * setRequestHandler(), startCamera(), then stopCamera()/close().
 */
class RPiCamera : IRPiCamera {
private:
    std::shared_ptr<libcamera::Camera> camera;                    /**< Camera in use */
    std::unique_ptr<libcamera::CameraManager> camManager;         /**< Camera system information */
    std::vector<std::shared_ptr<libcamera::Camera>> cameras;      /**< Available cameras */
    std::string camID = "";                                       /**< ID of camera in use */

    CameraConfig config;                                          /**< Configuration holder */

    std::unique_ptr<libcamera::FrameBufferAllocator> allocator;   /**< Frame buffer allocator */
    libcamera::Stream *bufferStream = nullptr;                    /**< Stream buffers are made for */
    std::vector<std::unique_ptr<libcamera::Request>> allocatorRequests; /**< Requests to queue */

    std::shared_ptr<RequestHandler::AbstractRequestHandler> requestHandler; /**< Handles requests */

    bool running = false;                                         /**< True while camera is started */

public:
    /**
     * @brief Construct a RPiCamera object.
     *
     * Initializes the CameraManager and populates the list of available cameras.
     */
    RPiCamera();

    RPiCamera(const RPiCamera &) = delete;
    RPiCamera &operator=(const RPiCamera &) = delete;

    ~RPiCamera();

    /** @brief Get the ids of cameras available on this system. */
    std::vector<std::string> getAvailableCameras() const override;

    /**
     * @brief Set the active camera, acquire it, and create its frame buffer allocator.
     *
     * @param id ID of camera to set active. A list of these can be retrieved from @ref getAvailableCameras().
     * @throws CameraInitException If no cameras exist, a camera is already set,
     *         or the camera can't be acquired.
     * @throws std::out_of_range If the index is outside getAvailableCameras().
     */
    void setActiveCamera(std::string id) override;

    /**
     * @brief Create a CameraConfig for the active camera.
     *
     * @param role StreamRole the camera should use.
     * @throws CameraInitException If there is no active camera.
     */
    CameraConfig createConfig(libcamera::StreamRole role) override;

    /**
     * @brief Validate and apply a configuration, allocate buffers, and create requests.
     *
     * @param configs Configuration made for the active camera.
     * @throws CameraInitException If there is no active camera, the configuration is
     *         for another camera or invalid, or buffers/requests can't be created.
     * @return true on success, false if the camera is already running.
     */
    bool makeConfiguration(CameraConfig configs) override;

    /**
     * @brief Set the handler for completed requests. Calls its setup() method.
     *
     * @param handler New handler. Must not be null.
     * @throws CameraInitException If there is no active camera or no configuration yet.
     * @return true on success, false if the camera is already running.
     */
    bool setRequestHandler(std::shared_ptr<RequestHandler::AbstractRequestHandler> handler) override;

    /**
     * @brief Start the camera and queue requests. This is the last initialization step.
     *
     * @throws CameraInitException If the camera isn't ready or is already running.
     */
    void startCamera() override;

    /**
     * @brief Stop the camera, then run the request handler's end() method.
     *
     * Does nothing if the camera isn't running.
     */
    void stopCamera() override;

    /** @brief Whether the camera is currently started. */
    bool isRunning() const override { return running; }

    /**
     * @brief Close all resources used by RPiCamera. Safe to call more than once.
     *
     * The destructor calls this method.
     */
    void close() override;

    /**
     * @brief Return ID of active camera
     *
     * Returns ID of active camera, not just the camID attribute. Useful for
     * unit testing.
     * @returns @c std::string ID of active camera
     */
     std::string getActiveCameraID() override;
};

} // namespace RPiCamera

#endif // RPICAMERA_RPICAMERA_H