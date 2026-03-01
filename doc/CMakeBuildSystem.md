# CMake Build System Design

## Overview
The project uses a layered CMake build system designed to maintain clean separation of concerns, standardized output directories, and encapsulated third-party dependencies.

## Directory Structure
- `CMakeLists.txt` (Root): Main entry point.
- `third/`: Contains third-party library build scripts.
- `common/`: Shared libraries (baseutil, pubsub).
- `module/`: Core business logic modules.
- `app/`: Applications and tests.
- `include/`: Public headers.
- `build/`: Build artifacts (bin, lib).

## Layered Design

### 1. Root CMake (`CMakeLists.txt`)
- **Responsibility**: Orchestrates the build process by loading first-level subdirectories.
- **Configuration**:
  - Sets global output directories:
    - Executables: `build/bin`
    - Libraries: `build/lib`
  - Defines global include paths (`include`, `include/third`).
- **Logic**: only loads `third`, `common`, `module`, and `app` subdirectories. Does not contain target definitions directly.

### 2. Third-Party Dependencies (`third/`)
- **Responsibility**: Manages the compilation and integration of external libraries.
- **Structure**:
  - `third/CMakeLists.txt`: Loads specific `.cmake` files from `third/cmake/`.
  - `third/cmake/*.cmake`: Individual build scripts for each library (ZeroMQ, GTest, sonic-cpp, shine_serial).
- **Output Specification**:
  - **Libraries**: Compiled shared/static libraries are placed in `build/lib`.
  - **Headers**: Required headers are copied to `include/third/<library_name>/`.
  - **Independence**: Once `third` is built, subsequent builds can rely solely on the artifacts in `build/lib` and `include/third`, decoupling the build process.
- **No Pollution**: No intermediate files or results are generated in the source directories.

### 3. First-Level Directories (`common`, `module`, `app`)
- **Responsibility**: Group related components.
- **Logic**: Their `CMakeLists.txt` files simply add their subdirectories (second-level).
- **Constraint**: Do not generate targets directly.

### 4. Second-Level Directories (Specific Components)
- **Responsibility**: Define specific build targets (executables, shared libraries).
- **Output**:
  - Targets are generated into `build/bin` or `build/lib` as appropriate.
- **Dependencies**:
  - Link against libraries in `build/lib`.
  - Include headers from `include` and `include/third`.
- **Constraint**: No intermediate files in source directories.

## Implementation Plan

1.  **Root CMake**: Configure global output paths and subdirectory loading order.
2.  **Third-Party Build**:
    - Implement `third/cmake/ZeroMQ.cmake`: Build/Copy ZeroMQ.
    - Implement `third/cmake/GTest.cmake`: Build/Copy GoogleTest.
    - Implement `third/cmake/SonicCpp.cmake`: Copy sonic-cpp headers.
    - Implement `third/cmake/ShineSerial.cmake`: Copy shine_serial headers.
    - Ensure `include/third` is populated correctly.
3.  **Common/Module/App Build**:
    - Update `CMakeLists.txt` to link against `build/lib` artifacts.
    - Update include paths to use `include/third`.
    - Ensure `RPATH` or library paths are correctly set for runtime resolution.

## Verification
- Verify that `build/lib` contains all third-party and internal shared libraries.
- Verify that `include/third` contains all third-party headers.
- Verify that `build/bin` contains all executables.
- Verify that `make clean` cleans the build directory but does not affect source directories.
- Verify that tests run successfully using the deployed libraries.
