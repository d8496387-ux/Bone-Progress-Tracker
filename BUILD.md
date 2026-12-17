# Build Render for Android64

Requirements:
- Geode SDK 6.0.0
- Android NDK configured by the Geode build action
- Geometry Dash Android 2.2091

GitHub Actions runs the Android64 build on pushes to main and render, and through manual workflow dispatch.

The output is named Render-v<VERSION>.geode. Update both mod.json and the CMake project version for each release.
