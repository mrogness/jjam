#include "RequestHandler.h"
#include <libcamera/libcamera.h>

#include <iomanip>

using namespace libcamera;

namespace RPiCamera::RequestHandler {

/**
 * @class Empty Empty.cpp
 * @brief Empty, testing RequestHandler
 *
 * This is an empty implementation of a RequestHandler that fulfills
 * requests without touching anything within memory
 */
class Empty : AbstractRequestHandler{
    void setup(){}

    void fulfillRequest(Request *request){
        // Ignore if the request was cancelled
        if(request->status() == Request::RequestCancelled){
            return;
        }

        // Get map of frame buffers
        const std::map<const Stream *, FrameBuffer *> &buffers = request->buffers();

        // Iterate to access metadata and contents of buffers
        for(auto bufferPair : buffers){
            FrameBuffer *buffer = bufferPair.second;
            const FrameMetadata &metadata = buffer->metadata();

            // Print details
            std::cout << "seq: " << std::setw(6) << std::setfill('0') << metadata.sequence << " bytesused: ";
            unsigned int nplane = 0;
            for(const FrameMetadata::Plane &plane : metadata.planes()){
                std::cout << plane.bytesused;
                if(++nplane < metadata.planes().size()){
                    std::cout << "/";
                }
            }

            std::cout << std::endl;
        }
    }

    void end(){}
    void finish(){}
};

}