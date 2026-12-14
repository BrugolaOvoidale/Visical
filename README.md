<p align="center">
  <img src="docs/assets/logo.png" width=256>
</p>

**A cross-platform C++ application for camera calibration with modular quality evaluation and multi-source image acquisition.**

---

[Introduction](#introduction) • [Features](#features) • [Installation](#installation) • [Quick Start](#quick-start) • [Architecture](#architecture) • [License](#license)

![C++](https://img.shields.io/badge/C++-23-blue)
![OpenCV](https://img.shields.io/badge/OpenCV-4.x-green)
![Ceres](https://img.shields.io/badge/Ceres-2.x-orange)
![wxWidgets](https://img.shields.io/badge/wxWidgets-3.x-purple)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey)
![Release](https://img.shields.io/github/v/release/BrugolaOvoidale/Visical)

# Introduction

Visical is a cross-platform camera calibration tool built with [OpenCV](https://opencv.org/) and [wxWidgets](https://www.wxwidgets.org/). It combines a calibration pipeline (OpenCV for monocular, [Ceres Solver](https://github.com/ceres-solver/ceres-solver) for multi-camera) with a non-blocking evaluation framework, where calibration can proceed even if individual evaluations fail. In this design, the calibration backend remains the authoritative source of the process, while evaluation acts as an independent quality-assessment layer.

<p align="center">
  <img src="docs/assets/app_preview.png" width=1000>
</p>

## Features

- **Multi-source acquisition** - load images from disk, capture from webcams, or connect to GigE/USB3 Vision cameras via [Aravis](https://github.com/AravisProject/aravis).
- **Full calibration pipeline** - OpenCV-driven board detection and pose estimation, with intrinsics and extrinsics optimization in a single workflow.
  - **Monocular** calibration via OpenCV.
  - **Multi-camera** (2+ cameras) calibration via Ceres, solving extrinsics between cameras.
  - Supports **chessboard, circles grid, ArUco, ChArUco**, and **AprilTag** patterns.
- **Modular evaluation framework** - quality plugins assess boards and calibration results.
Plugins can be enabled, disabled, configured, and persisted as JSON; covers individual boards, board sequence, frame-sets, frame-sets sequence, and final calibrations metrics.
- **Cross-platform** - runs on Linux and Windows, built with C++23, CMake, and vcpkg

# Installation

## Quick Installation (Recommended)

Prebuilt binaries are available for supported platforms through the GitHub Releases page.

1. Open the repository's [**Releases**](https://github.com/BrugolaOvoidale/Visical/releases) page.
2. Download the latest package for your platform.
3. Extract the archive.
4. Launch Visical.

No compilation or dependency installation is required.

<details>
<summary><strong>Build from Source (Advanced)</strong></summary>

This project uses CMake as its build system, with configuration managed through CMakePresets.json. Dependencies are handled via vcpkg, defined in vcpkg.json.

The project is primarily developed and tested with Clang, but other C++ compilers may work with minimal adjustments.

---

### Prerequisites

Before building, ensure you have the following installed:

- CMake (≥ 3.20 recommended)  
- Clang (or another C++23-compatible compiler)  
- Git  
- vcpkg  

---

### Setup vcpkg

If vcpkg is not already installed:

```bash
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh   # Linux
.\bootstrap-vcpkg.bat   # Windows
```

Make sure that environment variable `VCPKG_ROOT` is correctly set.

---

### Clone the Repository

```bash
git clone https://github.com/BrugolaOvoidale/Visical.git
cd Visical
```

---

### Install Dependencies

Dependencies are automatically resolved via vcpkg.json during CMake configuration.

---

### Configure & Build

Using CMake presets (recommended):

```bash
cmake --preset <preset-name>
cmake --build --preset <preset-name>
```

To list available presets:

```bash
cmake --list-presets
```

Alternatively, you can configure manually:

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build
```

---

### Notes

On Linux, vcpkg may not be able to install all third-party dependencies automatically. If this happens, install the missing dependencies manually. Check the CMake configuration output for details.

</details>

---

# Quick Start
## Monocular

Before starting, make sure your calibration board is properly printed and mounted.
Refer to the official OpenCV guide: [**Create Calibration Pattern**](https://docs.opencv.org/4.x/da/d0d/tutorial_camera_calibration_pattern.html).
Mount it rigidly on a flat surface before acquisition.

- **Configure** - on the Setup page, click on the camera, set the image size in pixels ("Camera intrinsics" box). Then navigate to the Monocular → Detection → Setup sub-page, choose the image source, and set the board parameters ("Pattern" and "Geometry" boxes).

- **Detect** - navigate to the Operation sub-page and load images using the folder icon. The app will display images on the left and detection and evaluation results on the right.

<p align="center">
  <img src="docs/assets/monocular_detection.gif">
</p>

- **Evaluate** - quality assessments per board and per sequence are also displayed.

<p align="center">
  <img src="docs/assets/monocular_evaluation.gif">
</p>

- **Calibrate** - once satisfied with the dataset, click "Accept dataset": Visical will automatically move to the Calibration page. Here in the Setup sub-page you can edit the parameters if needed. In the Operation sub-page you can run the calibration, and return the camera parameters, evaluation results, and the option to see the images undistorted.

<p align="center">
  <img src="docs/assets/monocular_calibration.gif">
</p>

<p align="center">
  <img src="docs/assets/monocular_calibration_evaluation.gif">
</p>

- **Save** - export the calibration result to a JSON file using the save button on the left.

Example of a calibration result in a JSON file:

```json
{
  "image_width": 640,
  "image_height": 480,
  "reprojection_error": 0.24050785885599088,
  "intrinsics": {
    "camera": {
      "fx": 631.2788951057872,
      "fy": 631.4647312167695,
      "cx": 307.74734572407203,
      "cy": 235.98546616261908
    },
    "distortion_model": {
      "distortion_type": "standard",
      "standard": {
        "k1": -0.04075783990346881,
        "k2": -0.051230778161706195,
        "p1": 0.002654685072346473,
        "p2": -0.000319860658608659,
        "k3": -0.09004209648872687
      }
    }
  }
}
```

---

# Architecture 

Visical is organized into four layers:
- **Acquisition**: where images are loaded or grabbed, ready to be analyzed by the board detector.
- **Detection**: where OpenCV will try to find board on images and estimate their pose.
- **Calibration**: where backend will optimize the camera using detected entries.
- **Evaluation**: runs along both Detection and Calibration layers.
It behaves as a non-authoritative guide, giving only advice to get a good calibration, but does not block it, even if evaluations fails.

<p align="center">
  <img src="docs/assets/arch.svg">
</p>

## Acquisition Layer
Visical supports two image acquisition modes:

- **Disk loading** - import existing images from the filesystem for offline calibration workflows.
- **Live camera capture** - acquire images directly from hardware:
  - **GenICam-compliant cameras** via Aravis.
  - **Webcams** via OpenCV's `VideoCapture` interface.

## Detection Layer
During detection, OpenCV will try to find a board on image and estimate its pose. The Visical system will store all detection result (found or not), to allow re-detection or re-evaluation.

## Calibration Layer
After collecting a dataset, Visical will run calibration using only detected entries. This is the only constraint by calibration backend, entries with failed or sub-par evaluation are still used.

## Evaluation Framework
Quality evaluation is organized around a set of modular, composable plugins that can assess:

- **Single board** - evaluates the geometric quality of an individual calibration board.
- **Board sequence** - assesses the collected board set as a whole.
- **Single calibrated board** - inspects each board's contribution to the final calibration result.
- **Frame-set** - evaluates the quality of an individual set of frames.
- **Frame-set sequence** - assesses the collected frame-sets as a whole.
- **Single calibrated frame-set** - inspects each frame-set's contribution to the final calibration result.
- **Calibration result** - evaluates the calibration outcome through reprojection errors and related metrics.

The evaluation system is intentionally decoupled from the calibration pipeline, in order to keep the latter as the sole authoritative source.

### Examples
The **Contrast check** calculates contrast metrics to ensure that markers are sufficiently distinguishable from the background.

<p align="center">
  <img src="docs/assets/contrast_check.png" width=1000>
</p>

The **FOV Coverage check** analyzes the board sequence to determine if the detected points sufficiently cover the Field of View (FOV).

<p align="center">
  <img src="docs/assets/fov_check.png" width=1000>
</p>

The **Co-visibility check** counts how many cameras in the frame set successfully detect the board within a frame set.

<p align="center">
  <img src="docs/assets/covisibility_check.png" width=1000>
</p>

The **Connectivity check** compute score based on how many shared frame sets connect camera pairs.

<p align="center">
  <img src="docs/assets/connectivity_check.png" width=1000>
</p>

A **3D calibrated rig reconstruction** is available after multi-camera calibration.

<p align="center">
  <img src="docs/assets/3d_calibrated_rig.png" width=1000>
</p>

---

# Contributing

Feedback and bug reports are very welcome.

## Reporting Issues

If you encounter a bug or unexpected behavior, please open an issue and include:

- A clear description of the problem
- Steps to reproduce it
- Your platform (Linux / Windows) and compiler version (if built from source)
- Any relevant error output or screenshots

## Pull Requests

If you'd like to contribute code, please **open an issue first** to discuss the change.
This avoids wasted effort on PRs that may not align with the project's direction.

---

# Limitations & Roadmap

Visical is actively developed but currently scoped to a specific set of use cases.
The following lists what is not yet supported and what may be addressed in the future.

## Current Limitations

- **Fisheye / omnidirectional models** - not supported, only pinhole.

## Possible Future Directions

These are not commitments, just honest candidates for future work based on
current gaps:

- No formal roadmap at the moment.

Contributions addressing any of the above are welcome. See [Contributing](#contributing).

---

# License

This project is licensed under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0).

You may use, distribute, and modify this software under the terms of the Apache 2.0 license. See the [LICENSE](LICENSE) file for the full license text.
