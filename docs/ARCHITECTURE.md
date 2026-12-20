# cam0 architecture — initial implementation

## Current dependency direction

```text
QML presentation
      |
      v
CameraListModel (Qt model adapter)
      |
      v
V4L2DeviceScanner
      |
      v
Linux V4L2 ioctl API
```

The QML layer does not call Linux APIs. The scanner returns plain C++ device
records, and `CameraListModel` exposes those records as Qt model roles.

## Current limitations

- Discovery scans `/dev/videoN` nodes.
- `VIDIOC_QUERYCAP` is used to inspect each node.
- Nodes that cannot be opened or queried are skipped.
- No frame buffers are allocated.
- No streaming thread exists yet.
- No camera controls are changed.
- No device permissions are modified.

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
