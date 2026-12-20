# cam0

A modular Linux camera application built with C++20, Qt 6 / QML and native V4L2.

## Current milestone: V4L2 live preview

The application currently provides:

- V4L2 device discovery and capability summaries.
- Identification of video capture nodes versus metadata/output nodes.
- Native single-plane V4L2 streaming using MMAP buffers.
- A dedicated capture thread; the Qt Quick UI thread does not perform blocking V4L2 I/O.
- MJPEG/JPEG decoding through `QImage`, YUYV-to-RGB conversion and GREY preview.
- Start/stop lifecycle and basic stream error reporting.

The first capture implementation intentionally targets single-plane `V4L2_BUF_TYPE_VIDEO_CAPTURE` devices with streaming I/O. Multiplanar capture is discovered by the scanner but is not yet implemented by the capture engine. The current preview supports MJPEG, JPEG, YUYV and GREY pixel formats.

## Build on Void Linux

Required development packages include Qt 6 (Core, Gui, Qml, Quick, QuickControls2), CMake, Ninja, a C++20 compiler and V4L2 headers (`linux-headers`). The user must have read/write access to the relevant `/dev/video*` nodes, usually through the `video` group.

```sh
cmake --preset void-musl-debug
cmake --build --preset debug -j2
./build/debug/cam0
```

## Capture design

`V4L2CaptureSession` opens a selected device, validates its capabilities, reads the current format, requests MMAP buffers, queues them, starts streaming, dequeues completed buffers, converts supported pixel data to `QImage`, and requeues the buffers. The worker thread is joined during stop/destruction. Frames are delivered to the Qt Quick preview item through a queued Qt signal.

The camera's current driver-selected format is used in this milestone. Format/resolution/FPS selection, multiplanar capture, hardware-accelerated conversion, zero-copy presentation, recording, camera controls and audio synchronization are later milestones.

## Camera source filtering

The camera selector uses `CameraSourceProxyModel`, which exposes only V4L2
nodes advertising Video Capture or Video Capture Multiplanar capability.
The device inventory intentionally continues to show every discovered V4L2
node, including metadata interfaces, for diagnostics.
