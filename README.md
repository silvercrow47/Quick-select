# Quick-select
quick select for windows like the one in games, by clicking / holding ctrl + space


# Quick-select

A Windows quick-access launcher inspired by radial menus found in games. Quick-select aims to provide fast access to applications and shortcuts through a simple keyboard-triggered interface.

> **Status:** In development

---

## Features

- Radial quick-access interface
- Keyboard activation using `Ctrl + Space`
- Designed for quick access to applications and shortcuts
- Lightweight Windows desktop utility

---

## Getting Started

There are two ways to run Quick-select: building it from source using Visual Studio, or running a prebuilt executable when one is available.

### Requirements

To build the application from source, you will need:

- Windows 10 or Windows 11
- Microsoft Visual Studio 2022
- Desktop development with C++ workload

---

## Building from Source

### 1. Download the project

1. Navigate to the Quick-select GitHub repository.
2. Click the green **Code** button.
3. Select **Download ZIP**.
4. Extract the downloaded ZIP file to a folder on your computer.

Alternatively, clone the repository using Git:

```bash
git clone https://github.com/silvercrow47/Quick-select.git
```

### 2. Install Visual Studio

1. Download and install Microsoft Visual Studio.
2. During installation, select the **Desktop development with C++** workload.
3. Ensure the necessary Windows SDK and C++ build tools are installed.

### 3. Open the project

1. Navigate to the extracted project folder.
2. Open the `RadialLauncher_CPP` directory.
3. Locate the Visual Studio solution file (`.sln`) or project file (`.vcxproj`).
4. Open it using Microsoft Visual Studio.

If no solution file is available, you may need to open the `.vcxproj` directly or create a solution around the project.

### 4. Build the application

1. In Visual Studio, select the build configuration.
2. Choose `Release` for an optimised build or `Debug` for development.
3. Select the appropriate platform, such as `x64`, if supported.
4. Navigate to **Build → Build Solution**.
5. Alternatively, press `Ctrl + Shift + B`.
6. Wait for the build to finish.

If the build succeeds, Visual Studio will generate the application files.

---

## Running Quick-select

To run the application from Visual Studio:

1. Ensure the project has successfully built.
2. Select **Debug → Start Without Debugging**.
3. Alternatively, press `Ctrl + F5`.
4. The application should launch.

---

## Creating the Executable (.exe)

To generate a build suitable for running outside Visual Studio:

1. Open the project in Visual Studio.
2. Set the build configuration to `Release`.
3. Select the target architecture, such as `x64`.
4. Go to **Build → Build Solution**.
5. Wait for the build to complete successfully.
6. Navigate to the project's build output directory.

The executable is commonly found in a directory such as:

```text
RadialLauncher_CPP/
    x64/
        Release/
            RadialLauncher_CPP.exe
```

> The actual output location and executable name may differ depending on the project's configuration.

The executable may require additional runtime components depending on how the project was built.

---

## Project Structure

```text
Quick-select/
│
├── RadialLauncher_CPP/
│   └── Source files and project configuration
│
└── README.md
```

---

## Project Status

Quick-select is currently under development. Features, functionality and design may change as development progresses.

---

## Technologies

- C++
- Microsoft Visual Studio
- Windows

---

## License

No license currently.
