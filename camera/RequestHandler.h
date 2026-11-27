#ifndef RPICAMERA_REQUEST_HANDLER_H
#define RPICAMERA_REQUEST_HANDLER_H

#include <libcamera/libcamera.h>

namespace RPiCamera {

/**
 * @brief Interface for objects that handle completed camera requests.
 */
class RequestHandler {
public:
    virtual ~RequestHandler() = default;

    /** @brief Run setup code before handling requests */
    virtual void setup() = 0;

    /**
     * @brief Handles a request.
     * @param request The request to fulfill.
     */
    virtual void fulfillRequest(libcamera::Request *request) = 0;

    /** @brief Run end code after requests are fulfilled */
    virtual void end() = 0;

    /** @brief Run finish code after resources are closed */
    virtual void finish() = 0;

    RequestHandler() = default;
};

} // namespace RPiCamera

#endif // RPICAMERA_REQUEST_HANDLER_H