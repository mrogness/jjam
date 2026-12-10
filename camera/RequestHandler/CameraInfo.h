#ifndef RPICAMERA_REQUESTHANDLER_CAMERA_TYPE_H
#define RPICAMERA_REQUESTHANDLER_CAMERA_TYPE_H

#include "RequestHandler.h"

#include <libcamera/libcamera.h>

#include <iomanip>
#include <iostream>
#include <map>

namespace RPiCamera::RequestHandler {

/**
 * @class CameraInfo
 * @brief Empty, testing RequestHandler that gives camera information
 *
 * This is an empty implementation of a RequestHandler that is only used
 * to print camera metadata info
 */
class CameraInfo : public AbstractRequestHandler {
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

            const libcamera::StreamConfiguration &cfg = bufferPair.first->configuration();
            std::cout << "Format: " << cfg.pixelFormat.toString()
                        << ", width: " << cfg.size.width
                        << ", height: " << cfg.size.height
                        << ", stride: " << cfg.stride
                        << ", memory planes: " << buffer->planes().size()
                        << '\n';
            
            break;
        }
    }

    void end() override {}
    void finish() override {}
};

} // namespace RPiCamera::RequestHandler

#endif // RPICAMERA_REQUESTHANDLER_CAMERA_TYPE_H