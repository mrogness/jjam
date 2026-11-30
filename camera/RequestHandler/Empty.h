#ifndef RPICAMERA_REQUESTHANDLER_EMPTY_H
#define RPICAMERA_REQUESTHANDLER_EMPTY_H

#include "RequestHandleException.h"
#include "RequestHandler.h"

#include <libcamera/libcamera.h>

#include <iomanip>
#include <iostream>
#include <map>

namespace RPiCamera::RequestHandler {

/**
 * @class Empty
 * @brief Empty, testing RequestHandler
 *
 * This is an empty implementation of a RequestHandler that fulfills
 * requests without touching anything within memory.
 */
class Empty : public AbstractRequestHandler {
public:
    void setup() override {}

    void fulfillRequest(libcamera::Request *request) override {
        // Ignore if the request was cancelled
        if (request->status() == libcamera::Request::RequestCancelled) {
            return;
        }

        // Get map of frame buffers
        const std::map<const libcamera::Stream *, libcamera::FrameBuffer *> &buffers =
            request->buffers();

        // Iterate to access metadata and contents of buffers
        for (const auto &bufferPair : buffers) {
            libcamera::FrameBuffer *buffer = bufferPair.second;
            const libcamera::FrameMetadata &metadata = buffer->metadata();

            // Print details
            std::cout << "seq: " << std::setw(6) << std::setfill('0')
                      << metadata.sequence << " bytesused: ";

            unsigned int nplane = 0;
            for (const libcamera::FrameMetadata::Plane &plane : metadata.planes()) {
                std::cout << plane.bytesused;
                if (++nplane < metadata.planes().size()) {
                    std::cout << "/";
                }
            }

            std::cout << std::endl;
        }

        if(!camera.lock()){
            throw RequestHandleException("Camera vanished before requests could requeue!", 10);
        }
        // Reuse buffers and request
        request->reuse(libcamera::Request::ReuseBuffers);
        camera.lock()->queueRequest(request);
    }

    void end() override {}
    void finish() override {}
};

} // namespace RPiCamera::RequestHandler

#endif // RPICAMERA_REQUESTHANDLER_EMPTY_H