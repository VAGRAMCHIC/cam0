# cam0 architecture

## Current discovery architecture

```text
QML presentation
      |
      v
CameraListModel (Qt model adapter)
      |
      v
V4L2DeviceScanner
      |-- VIDIOC_QUERYCAP
      |-- VIDIOC_ENUM_FMT
      |-- VIDIOC_ENUM_FRAMESIZES
      |-- VIDIOC_ENUM_FRAMEINTERVALS
      v
Linux V4L2 ioctl API
```

The scanner distinguishes single-planar and multi-planar capture nodes. It
records the FourCC format, discrete frame sizes, stepwise/continuous size
ranges, and frame intervals for discrete sizes. Metadata-only nodes remain in
the device list but are not treated as preview sources.

## Current limitations

- Discovery scans `/dev/videoN` nodes.
- Capability enumeration is synchronous during a device refresh.
- No frame buffers are allocated.
- No streaming thread exists yet.
- No camera controls are changed.
- No device permissions are modified.
- Frame intervals are enumerated for discrete frame sizes; stepwise size
  ranges are reported as ranges and are not expanded into arbitrary sizes.

## Next architecture step

Introduce a V4L2 capture session with explicit lifecycle states:

```text
Closed -> Opening -> Configured -> Streaming -> Stopping -> Closed
                         |
                         +-> Error
```

The capture session will own the file descriptor, negotiated format,
streaming buffers and worker thread. QML must receive preview frames through
a bounded, non-blocking handoff; the UI thread must never perform blocking
V4L2 reads or ioctls.
