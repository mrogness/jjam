#include <libcamera/libcamera.h>

using namespace libcamera;

namespace RPiCamera{
/**
\class CameraConfig
Separate class to manage camera configurations
*/
class CameraConfig{
private:
    std::shared_ptr<Camera> camera; /** Camera object to make configs */
    std::shared_ptr<CameraConfiguration> config; /** libcamera configuration object */

public:
    /**
    Default constructor. Only use in class constructors
    \brief Default constructor
    */
    CameraConfig() = default;

    /**
    Main constructor. Spins up config objects based on camera and role
    \brief Main constructor

    @param camera @c std::shared_ptr<Camera> libcamera object to make configs for
    @param role @c StreamRole Role to configure this camera for
        */
    CameraConfig(std::shared_ptr<Camera> camera, StreamRole role) : camera(camera){
        config = camera->generateConfiguration({ role });
    }

    /**
    Easy method to check if a camera matches the camera this config is for
    \brief Compare another camera to this configured camera

    @param otherCamera @c std::shared_ptr<Camera> Other camera to compare
        */
    bool camerasEqual(std::shared_ptr<Camera> otherCamera){
        return camera == otherCamera;
    }
    
    /**
    Get a @c StreamConfiguration configurator for this camera configuration
        */
    StreamConfiguration &getStreamConfig(){ return config->at(0); }

    /**
    libcamera @c CameraConfiguration getter
        */
    std::shared_ptr<CameraConfiguration> getConfiguration(){ return config; }

    /**
    Configure the resolution of this camera

    @param width @c int width this camera should capture
    @param height @c int height this camera should capture
        */
    void setResolution(int width, int height){
        getStreamConfig().size.width = width;
        getStreamConfig().size.height = height;
    }

    /**
    Close the libcamera @c CameraConfiguration object. This method is called
    in the @c CameraConfig deconstructor
        */
    void close(){
        config.reset();
    }

    ~CameraConfig(){
        close();
    }
};

}