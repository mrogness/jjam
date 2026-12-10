#ifndef REQUEST_HANDLE_EXCEPTION_H
#define REQUEST_HANDLE_EXCEPTION_H

#include <exception>
#include <string>

namespace RPiCamera::RequestHandler {

/**
\class CameraInitException

Custom exception that can be thrown when initializing a camera
 */
class RequestHandleException : public std::exception {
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
    RequestHandleException(const std::string& message, int code)
        : msg("Error while carrying out camera request: " + message), errCode(code) {}

    const char* what() const noexcept override { return msg.c_str(); }
    int code() const noexcept { return errCode; }
};

}

#endif // REQUEST_HANDLE_EXCEPTION_H