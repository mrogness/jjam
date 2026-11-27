#ifndef CAMERA_INIT_EXCEPTION_H
#define CAMERA_INIT_EXCEPTION_H

#include <exception>
#include <string>

namespace RPiCamera {

/**
\class CameraInitException

Custom exception that can be thrown when initializing a camera
 */
class CameraInitException : public std::exception {
private:
    std::string msg;
    int errCode;

public:
    /**
    Construct the exception. Add prefix "Error when initializing camera" to
    message string.

    @param message @c const @c std::string& Exception message
    @param code @c int Error code
     */
    CameraInitException(const std::string& message, int code)
        : msg("Error when initializing camera: " + message), errCode(code) {}

    const char* what() const noexcept override { return msg.c_str(); }
    int code() const noexcept { return errCode; }
};

}

#endif // CAMERA_INIT_EXCEPTION_H