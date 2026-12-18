# Build Render for Android64

Requirements:
- Geode SDK 6.1.0
- Android NDK configured by the Geode build action
- Geometry Dash Android 2.2.1 / 2.2091

Render is built from the `render` branch. The `main` branch is maintained separately and is not the source of the Render Android64 package.

GitHub Actions runs the Render Android64 build on pushes to `render` and through manual workflow dispatch.

The Geode release version, including prerelease suffixes such as `-test.3`, is stored in `mod.json`. `CMakeLists.txt` stores the matching numeric base version (for example, `0.10.1`). GitHub Actions checks that both agree before compiling.
