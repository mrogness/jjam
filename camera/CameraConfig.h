#ifndef RPICAMERA_CAMERA_CONFIG_H
#define RPICAMERA_CAMERA_CONFIG_H

#include <libcamera/libcamera.h>

#include <memory>

namespace RPiCamera {

/**
 * @class CameraConfig
 * @brief Separate class to manage camera configurations.
 */
class CameraConfig {
private:
    std::weak_ptr<libcamera::Camera> camera;               /**< Camera object to make configs */
    std::shared_ptr<libcamera::CameraConfiguration> config;  /**< libcamera configuration object */
    bool init = false;                                       /**< Boolean to check if object has been initialized */

public:
    /**
     * @brief Default constructor. Only use in class constructors.
     */
    CameraConfig() = default;

    /**
     * @brief Main constructor. Spins up config objects based on camera and role.
     *
     * @param camera std::weak_ptr<libcamera::Camera> to make configs for.
     * @param role   libcamera::StreamRole to configure this camera for.
     */
    CameraConfig(std::shared_ptr<libcamera::Camera> camera, libcamera::StreamRole role)
        : camera(camera), init(true) {
        config = camera->generateConfiguration({ role });
    }

    /** @brief Return if this object has been initialized properly */
    bool getInit(){ return init; }

    /**
     * @brief Compare another camera to this configured camera.
     *
     * @param otherCamera Other camera to compare.
     * @return true if both point to the same camera.
     */
    bool camerasEqual(const std::shared_ptr<libcamera::Camera> &otherCamera) const {
        return camera.lock() == otherCamera;
    }

    /**
     * @brief Get the StreamConfiguration for this camera configuration.
     */
    libcamera::StreamConfiguration &getStreamConfig() { return config->at(0); }

    /**
     * @brief libcamera CameraConfiguration getter.
     */
    std::shared_ptr<libcamera::CameraConfiguration> getConfiguration() { return config; }

    /**
     * @brief Configure the resolution of this camera.
     *
     * @param width  Width this camera should capture.
     * @param height Height this camera should capture.
     */
    void setResolution(int width, int height) {
        libcamera::StreamConfiguration &stream = getStreamConfig();
        stream.size.width = width;
        stream.size.height = height;
    }

    /**
     * @brief Close the libcamera CameraConfiguration object.
     *
     * This method is called in the CameraConfig destructor.
     */
    void close() { config.reset(); }

    ~CameraConfig() { close(); }
};

} // namespace RPiCamera

#endif // RPICAMERA_CAMERA_CONFIG_H