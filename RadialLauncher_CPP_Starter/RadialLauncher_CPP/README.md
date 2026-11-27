# Radial Launcher — native C++ / Direct2D starter

## Open in Visual Studio
1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Ensure the Windows 10/11 SDK and CMake tools are selected in the installer.
3. Extract this folder.
4. In Visual Studio choose **File → Open → Folder** and select this folder.
5. Select the x64-Debug or x64-Release configuration and build.

This is a CMake project, so it does not require a manually-created `.sln`.

## Current prototype
- Native Win32 window
- Direct2D radial wheel rendering
- DirectWrite text rendering
- Ctrl + Space global toggle using RegisterHotKey
- Escape closes the launcher
- Hover highlighting and click-to-launch
- Uses ShellExecute to launch the configured Windows commands

## Important current limitations
- The first prototype is a compact topmost wheel window, not yet a per-pixel transparent full-screen overlay. This keeps the initial rendering path simple and reliable.
- Application names/commands are currently compiled into `src/main.cpp`.
- Media and system-monitor wheels are not implemented in this native version yet.
- Some app commands (for example Chrome or Spotify) depend on Windows PATH/app registration. Replace them with full executable paths if needed.
- The code is a starting point and should be compiled/tested in Visual Studio before adding more features.

## Performance direction
- Single native process; no browser runtime, Python interpreter, or JVM.
- Event-driven message loop; no permanent polling loop.
- Direct2D resources are created on demand and recreated after device loss.
- Release build should be measured with Task Manager / Process Explorer after implementation.
