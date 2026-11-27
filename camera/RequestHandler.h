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

    /**
     * @brief Handles a request.
     * @param request The request to fulfill.
     */
    virtual void fulfillRequest(libcamera::Request *request) = 0;

    RequestHandler() = default;
};

} // namespace RPiCamera

#endif // RPICAMERA_REQUEST_HANDLER_H