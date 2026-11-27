# Camera Management
The RPiCamera class was created to make a more easy to use interface for setting up and configuring a `libcamera` camera object.

## Basic usage
To keep RPiCamera as flexible as possible, its constructor is pretty bare and requires use of other methods to create a usable object.

To get to a functional object, the following steps should be followed:
1. **Construct a RPiCamera**. At this point the CameraManager and available cameras constructor will be initialized.
2. **Use the `getAvailableCameras()` method** to get a list of selectable cameras available to the application. The index of this vector will be used to select an active camera.
3. **Set a camera as active with `setActiveCamera()`** using its index from within `getAvailableCameras()`
4. **Get a `CameraConfig` object** for the active camera using the `createConfig()` method. Give the method the desired `libcamera::StreamRole` that the configuration should follow.
5. **Make extra configurations** using the methods inside `CameraConfig`, then **set camera configurations** using `makeConfiguration()`. Frame buffers will be created and allocated at this time.
6. **Set the request handler with `setRequestHandler()`**. This may be run multiple times until the camera is started if necessary. Use any request handler for the necessary task (such as exporting a PNG)
7. **Start the camera with `startCamera()`**. At this point all other methods except `close()` are disabled.
8. **Stop and close camera and resources with `close()`**

## CameraConfig
More advanced configurations can be set (and added) with a `CameraConfig` object. It should be constructed through the factory method in `RPiCamera` rather than constructed for itself. Look at `CameraConfig.h` documentation for more information.

## Request Handlers
Request handlers are used to perform camera operations while it runs. The main `requestComplete()` libcamera method (the `fulfillRequest()` method) is provided by a request handler.

Request handlers also have `setup()`, `end()`, and `finish()` methods that are run before requests are handled, after requests are handled, and after resources are closed respectively. These methods can be used by request handlers for additional data processing, such as file encoding.

Current request handlers are as follows:
* **Empty**: Displays request information but doesn't try to touch data. This is a good libcamera diagnostic handler.
* **StillFramePNG**: Saves as a still image, encoded as a PNG