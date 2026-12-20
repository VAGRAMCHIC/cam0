# cam0 architecture

## Current layers

- **Device discovery:** `V4L2DeviceScanner` enumerates `/dev/video*`, queries device capabilities and creates a summary of supported formats, frame sizes and intervals.
- **Device model:** `CameraListModel` exposes discovered V4L2 nodes to QML.
- **Capture session:** `V4L2CaptureSession` owns the V4L2 file descriptor, MMAP buffers and streaming lifecycle. All blocking device operations run on a dedicated `std::thread`.
- **Pixel conversion:** MJPEG/JPEG is decoded by Qt image plugins; YUYV is converted to RGB; GREY is copied into an 8-bit grayscale `QImage`.
- **Preview:** `CameraPreviewItem` paints the most recently received frame in Qt Quick while preserving its aspect ratio.
- **UI:** QML selects a device, starts/stops preview and displays the device inventory and capture status.

## Current capture limitations

The capture engine currently supports single-plane `V4L2_BUF_TYPE_VIDEO_CAPTURE` with `V4L2_CAP_STREAMING`. It uses the format already selected by the driver (`VIDIOC_G_FMT`) and supports MJPEG, JPEG, YUYV and GREY. The scanner can identify multiplanar capture capabilities, but the capture engine rejects those devices for now. The preview path currently copies/converts each frame into a `QImage`; it is not a zero-copy GPU pipeline.

## Next engineering steps

1. Structured capability model and explicit format/size/frame-interval selection.
2. Multiplanar V4L2 capture.
3. Robust frame pacing, dropped-frame statistics and reconnect handling.
4. V4L2 controls with discovered ranges and auto/manual modes.
5. Recording pipeline and audio synchronization.
6. DSLR/PTP and industrial GenICam backends behind a common camera-device interface.
