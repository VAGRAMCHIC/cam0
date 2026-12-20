# cam0

A modular camera application for Linux. The initial development target is
Void Linux (musl), Wayland and river.

## Current milestone

The first milestone provides:

- Qt 6 / QML application shell.
- Dark, opaque desktop UI.
- V4L2 video-device discovery through the Linux kernel API.
- Camera capability inspection using `VIDIOC_QUERYCAP`.
- A refresh action and a device list.
- No mandatory GStreamer, FFmpeg, libcamera or desktop-environment service.

This milestone does **not** capture frames yet. It establishes the application
structure and validates device discovery before adding streaming and capture.

## Requirements

- C++20 compiler
- CMake 3.25 or newer
- Ninja
- Qt 6.6 or newer:
  - Core
  - Gui
  - Qml
  - Quick
  - Quick Controls 2
- Linux V4L2 headers (`linux/videodev2.h`)

## Build on Void Linux

The audit indicates that the compiler, CMake, Ninja, Qt 6 base/declarative
development files and Qt Wayland support are already installed.

Build from the project directory:

```sh
cmake --preset void-musl-debug
cmake --build --preset debug
```

Run:

```sh
./build/debug/cam0
```

Alternatively, use the conventional CMake build directory:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/cam0
```

## Device permissions

The current user must have read access to `/dev/video*`. On Void, the usual
device group is `video`. The application does not change permissions or invoke
privileged commands.

Check:

```sh
id
ls -l /dev/video*
```

## Project principles

- Hardware backends are independent of the QML presentation layer.
- Device discovery and capture must not block the UI thread.
- Native camera data must be preserved where the hardware/API exposes it.
- Optional backends must not become mandatory dependencies.
- No background daemon is required.
- The initial UVC backend uses V4L2 directly.

## Planned next milestones

1. V4L2 format enumeration and capability reporting.
2. Non-blocking frame streaming and preview.
3. Camera controls and auto/manual modes.
4. Still capture and storage.
5. GStreamer recording and PipeWire audio.
6. RAW, DSLR/PTP and industrial camera backends.
