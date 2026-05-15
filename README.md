# Pool Shot Predictor - C++ Version

A Pool shot predictor using opencv

## Features

- **Table Detection**: Automatically detects the pool table using HSV color space analysis
- **Object Recognition**: Identifies cue ball, target balls, and cue stick position
- **Trajectory Prediction**: Calculates ball collision points and predicted trajectories  
- **Reflection Handling**: Accounts for ball bouncing off table edges (up to 2 reflections)
- **Visual Feedback**: Draws prediction lines and indicates whether the shot will be successful
- **Real-time Processing**: Processes video streams frame by frame

## Requirements

### Dependencies
- **OpenCV 4.x** (recommended) or **OpenCV 3.x**
- **CMake 3.10+** (for CMake build)
- **C++14** compatible compiler (GCC, Clang, or MSVC)

### Ubuntu/Debian Installation
```bash
sudo apt update
sudo apt install build-essential cmake
sudo apt install libopencv-dev pkg-config
```

### macOS Installation (using Homebrew)
```bash
brew install opencv cmake pkg-config
```

### Windows Installation
- Install Visual Studio with C++ support
- Install OpenCV from [opencv.org](https://opencv.org/releases/)
- Install CMake from [cmake.org](https://cmake.org/download/)

## Building the Project

### Option 1: CMake Build (Recommended)
```bash
# Create build directory
mkdir build && cd build

# Configure project
cmake ..

# Build
make -j$(nproc)

# Or on Windows with Visual Studio
# cmake --build . --config Release
```

### Option 2: Simple Makefile Build
```bash
# Direct compilation
make

# Or for debug version
make debug

# Clean build files
make clean
```

### Option 3: Manual Compilation
```bash
g++ -std=c++14 -O3 main.cpp pool_shot_predictor.cpp utils.cpp \
    `pkg-config --cflags --libs opencv4` -o PoolShotPredictor
```

## Usage

### Video Processing
```bash

# Example with sample video
./PoolShotPredictor -v video/Shot-Predictor-Video.mp4
```

### Interactive Controls
While the program is running:
- **Space**: Pause/Resume playback
- **'q' or ESC**: Quit application
- **'s'**: Save current frame as image
- **'r'**: Reset prediction (feature in development)

### Expected Output
- **Display Window**: Shows processed video with prediction overlays
- **Output Video**: `prediction.avi` - processed video with predictions

## Code Structure

### Core Classes

#### `PoolShotPredictor`
Main class handling the pool shot prediction logic:
- `processFrame()`: Main processing pipeline for each video frame
- `findTable()`: Detects pool table using HSV color filtering
- `findTableHoles()`: Locates pocket positions using contour analysis
- `findCueBallStick()`: Identifies cue ball and stick positions
- `detectTargetBalls()`: Finds target balls using HoughCircles
- `getCollisionPoint()`: Calculates where cue ball will hit target ball
- `makePrediction()`: Predicts final ball position including reflections
- `drawPrediction()`: Renders visual prediction overlay

#### Utility Functions (`utils.h/cpp`)
Geometric calculation helpers:
- `calculateDistance()`: Distance between two points
- `extendLine()`: Extends line within table boundaries  
- `getLinePoints()`: Generates points along a line
- `getLineIntersection()`: Finds intersection of two lines
- `checkLineIntersection()`: Line intersection with boundary checking
- `reflectLine()`: Calculates line reflection off surfaces

### Data Structures
- `Point2D`: 2D coordinate representation
- `Line2D`: Line segment with start/end points
- `TableLimits`: Table boundary rectangle
- `PredictionResult`: Complete prediction outcome

## Algorithm Overview

1. **Table Detection**: Uses HSV color space to identify the green felt
2. **Geometry Analysis**: Locates table corners and pocket positions
3. **Object Detection**: 
   - Cue ball: Circular contour with specific size constraints
   - Target balls: HoughCircles detection with exclusion filtering
   - Cue stick: Elongated contour analysis with orientation detection
4. **Physics Simulation**:
   - Ray casting from cue stick through cue ball
   - Collision detection when ray intersects target ball
   - Trajectory calculation from collision point
   - Reflection handling for table edge bounces
5. **Visualization**: Color-coded prediction lines (green=success, red=miss)








