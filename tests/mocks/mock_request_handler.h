#pragma once

#include <gmock/gmock.h>
#include "camera/RequestHandler/RequestHandler.h"

namespace RPiCamera::Test{
class MockRequestHandler : public RPiCamera::RequestHandler::AbstractRequestHandler{
public:
    MOCK_METHOD(void, setup, ());
    MOCK_METHOD(void, fulfillRequest, (libcamera::Request *request));
    MOCK_METHOD(void, end, ());
    MOCK_METHOD(void, finish, ());
};
}