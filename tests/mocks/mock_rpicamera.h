#ifndef MOCK_RPICAMERA_H
#define MOCK_RPICAMERA_H

#include <gmock/gmock.h>
#include "../../camera/IRPiCamera.h"
#include <libcamera/libcamera.h>

namespace RPiCamera::Test{

class MockRPiCamera : public IRPiCamera {
public:
    MOCK_METHOD(std::vector<std::string>, getAvailableCameras, (), (const, override));
    MOCK_METHOD(void, setActiveCamera, (std::string id), (override));
    MOCK_METHOD(CameraConfig, createConfig, (libcamera::StreamRole role), (override));
    MOCK_METHOD(bool, makeConfiguration, (CameraConfig configs), (override));
    MOCK_METHOD(bool, setRequestHandler, (std::shared_ptr<RequestHandler::AbstractRequestHandler> handler), (override));
    MOCK_METHOD(void, startCamera, (), (override));
    MOCK_METHOD(void, stopCamera, (), (override));
    MOCK_METHOD(bool, isRunning, (), (const, override));
    MOCK_METHOD(void, close, (), (override));
    MOCK_METHOD(std::string, getActiveCameraID, (), (override));
};
}

#endif // MOCK_RPICAMERA_H