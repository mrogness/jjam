# Camera Management
The RPiCamera class was created to make a more easy to use interface for setting up and configuring a `libcamera` camera object.

## Basic usage
To keep RPiCamera as flexible as possible, its constructor is pretty bare and requires use of other methods to create a usable object.

To get to a functional object, the following steps should be followed:
1. **Construct a RPiCamera**. At this point the CameraManager and available cameras constructor will be initialized.
2. **Use the `getAvailableCameras()` method** to get a list of selectable cameras IDs available to the application. The ID of the camera will be needed to make it active later.
3. **Set a camera as active with `setActiveCamera()`** using its ID, available through `getAvailableCameras()`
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
* **CameraInfo**: Same as Empty, but also prints camera metadata for each frame in buffer. Doesn't use requeue.
* **StillFramePNG**: Saves as a still image, encoded as a PNG. This handler has a constructor, which takes a C-string to be used as the filename.

## Implementation Notes
### Exceptions
The classes in these namespaces will throw the `RPiCamera::CameraInitException` (and rarely the `RPiCamera::RequestHandler::RequestHandleException`) without there being any `catch` statements along the way.

Most `RPICamera::CameraInitException`s are thrown when client code failed to use the class in the right way (such as starting the camera before configurations have been made), though sometimes these may be used to report issues with libcamera.

A `RPiCamera::RequestHandler::RequestHandleException` is only thrown if its pointer to the active camera becomes stale, which should not happen in regular use. (Though you may want to catch to avoid core dumps)