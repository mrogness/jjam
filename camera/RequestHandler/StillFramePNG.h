#ifndef RPICAMERA_REQUESTHANDLER_STILL_FRAME_PNG_H
#define RPICAMERA_REQUESTHANDLER_STILL_FRAME_PNG_H

#include "RequestHandleException.h"
#include "RequestHandler.h"
#include "../PNGImgWrite.h"

#include <cstdlib>
#include <libcamera/libcamera.h>

#include <iomanip>
#include <iostream>
#include <map>
#include <vector>
#include <filesystem>
#include <future>

#include <sys/mman.h>
#include <linux/dma-buf.h>
#include <sys/ioctl.h>
#include <cerrno>
#include <libyuv/convert_argb.h>

#include <libyuv.h>
#include <pngwriter.h>

using namespace libcamera;

namespace RPiCamera::RequestHandler {

/**
 * @class StillFramePNG
 * @brief Take a PNG picture
 *
 * This RequestHandler takes 10 frames, then takes the information in the
 * last frame and encodes its LUV values to a PNG image. It only works
 * on cameras that provide raw LUV data in their frame buffers. (It works
 * for the Raspberry Pi camera.)
 */
class StillFramePNG : public AbstractRequestHandler {
private:
    std::promise<std::unique_ptr<PNGImgWrite>> writerPromise;
    std::future<std::unique_ptr<PNGImgWrite>> writerFuture;
    std::unique_ptr<PNGImgWrite> writer;
    std::vector<std::uint8_t> rgb;
    const char *filename;
    bool debug;

    int syncBuffer(int fileDescriptor, __u64 flags){
        // Create sync object to tell the kernel to sync the buffer. Give it our flags
        dma_buf_sync sync{};
        sync.flags = flags;

        // Send message to kernel. Continue to do so if necessary
        int result;
        do{
            result = ioctl(fileDescriptor, DMA_BUF_IOCTL_SYNC, &sync);
        }
        while(result == -1 && (errno == EINTR || errno == EAGAIN));

        return result;
    }

public:
    /**
     * @brief StillFramePNG constructor takes filename
     * 
     * To have a configurable filename, use this constructor to construct
     * the RequestHandler using a specified filename.
     *
     * @param filename @c const @c char @c * C-String of the file name of
     * the output file
     * @param debug @c bool (optional) Output debug messages
     */
    StillFramePNG(const char *filename, bool debug = false) :
            filename(filename), debug(debug) {}

    void setup() override {
        writerFuture = writerPromise.get_future();
    }

    void fulfillRequest(Request *request) override {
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
            if(debug){
                std::cout << "seq: " << std::setw(6) << std::setfill('0') << metadata.sequence << " bytesused: ";
                unsigned int nplane = 0;
                for(const FrameMetadata::Plane &plane : metadata.planes()){
                    std::cout << plane.bytesused;
                    if(++nplane < metadata.planes().size()){
                        std::cout << "/";
                    }
                }

                std::cout << std::endl;

                std::cout << "Get existing filename... " << std::endl;
            }

            const std::filesystem::path existingFile = filename;

            if(debug){
                std::cout << "...done. Handling buffer data" << std::endl;
            }
            if(metadata.sequence >= 10){
                const StreamConfiguration &cfg = bufferPair.first->configuration();
                if(debug){
                    std::cout << "Format: " << cfg.pixelFormat.toString()
                        << ", width: " << cfg.size.width
                        << ", height: " << cfg.size.height
                        << ", stride: " << cfg.stride
                        << ", memory planes: " << buffer->planes().size()
                        << '\n';
                }

                // Get data about storage in memory to prepare to read
                //
                // We're going to need the size of the full image for writing the file. We need the location of the end
                // of the image as well. Then, use the mmap Linux library with a nullptr to get the address of the
                // camera data.
                const FrameBuffer::Plane &plane = buffer->planes()[0];
                const std::size_t imgSize = metadata.planes()[0].bytesused;
                // const size_t mappingEnd = static_cast<std::size_t>(plane.offset) + plane.length;
                std::size_t mappingEnd = 0;

                for(const auto &thisPlane : buffer->planes()){
                    if (thisPlane.fd.get() != plane.fd.get()) {
                        throw std::runtime_error(
                            "Planes use different descriptors; map them separately"
                        );
                    }

                    const std::size_t thisEnd = static_cast<std::size_t>(thisPlane.offset) + thisPlane.length;
                    mappingEnd = std::max(mappingEnd, thisEnd);
                }

                void *mapping = mmap(nullptr, mappingEnd, PROT_READ, MAP_SHARED, plane.fd.get(), 0);

                // Check if mapping failed
                if(mapping == MAP_FAILED){
                    throw std::runtime_error("Failed to map camera buffer");
                }

                // Finally, get data pointer
                const unsigned char *data = static_cast<const unsigned char *>(mapping) + plane.offset;

                // Other guardrails. If these activate, unmap
                if(syncBuffer(plane.fd.get(), DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ) == -1){
                    munmap(mapping, mappingEnd);
                    throw std::runtime_error("Could not prepare buffer for reading");
                }

                // Properties of image data
                if(debug){
                    std::cout << "Get image property data\n";
                }
                const unsigned int width = static_cast<int>(cfg.size.width);
                const unsigned int height = static_cast<int>(cfg.size.height);
                const unsigned int stride = static_cast<int>(cfg.stride);
                const unsigned int uvStride = stride / 2;
                
                // Get mappings of all frames of YUV
                if(debug){
                    std::cout << "Get YUV mapings\n";
                }
                const unsigned char *baseMapping = static_cast<const unsigned char *>(mapping);
                const unsigned char *yData = baseMapping + buffer->planes()[0].offset;
                const unsigned char *uData = baseMapping + buffer->planes()[1].offset;
                const unsigned char *vData = baseMapping + buffer->planes()[2].offset;

                // Expected RGB properties
                if(debug){
                    std::cout << "Set RGB Expecteds\n";
                }
                const int rgbStride = width * 3;
                std::vector<std::uint8_t> rgbData(static_cast<std::size_t>(rgbStride) * height);

                if(debug){
                    std::cout << "Convert to RGB\n";
                }
                // Convert YUV to RGB with libyuv
                int rgbConversion = libyuv::I420ToRAW(
                    yData, stride,
                    uData, uvStride,
                    vData, uvStride,
                    rgbData.data(), rgbStride,
                    width, height
                );
                rgb = rgbData;

                if(debug){
                    std::cout << "Sync CPU cash, unmap\n";
                }
                // Sync up cache, done reading data from buffer
                const int syncResult = syncBuffer(plane.fd.get(), DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ);
                const int unmap = munmap(mapping, mappingEnd);

                if(rgbConversion != 0){
                    throw std::runtime_error("Error converting YUV to RGB");
                }
                
                // Set imgWriter
                //(rgbData, rgbData.size(), width, height, rgbStride, "capture.png");
                auto writer = std::make_unique<PNGImgWrite>(std::move(rgbData), static_cast<int>(width), static_cast<int>(height), rgbStride, filename);
                // Deliver the writer to main().
                writerPromise.set_value(std::move(writer));

                // This one-shot capture is finished.
                return;
            }
        }

        if(!camera.lock()){
            throw RequestHandleException("Camera vanished before requests could requeue!", 10);
        }
        // Reuse buffers and request
        request->reuse(libcamera::Request::ReuseBuffers);
        camera.lock()->queueRequest(request);
    }

    void end() override {
        writer = writerFuture.get();
    }

    void finish() override {
        std::cout << "write png\n";
        writer->writePNG();
        std::cout << "done writing png\n";
    }

    /**
     * @brief Get a formatted vector of RGB values
     *
     * Get a formatted vector of RGB values. Useful for unit tests
     * @returns @c std::vector<std::uint8_t> Vector of RGB data
     */
    std::vector<std::uint8_t> getFormattedRGB(){ return rgb; }
};

} // namespace RPiCamera::RequestHandler

#endif // RPICAMERA_REQUESTHANDLER_STILL_FRAME_PNG_H