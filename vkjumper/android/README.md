# VkJumper for Android

## Requirements

- Android Studio with Android SDK Platform 35, NDK, and CMake 3.22.1 installed.
- A 64-bit ARM Android device running Android 7.0 (API 24) or newer with Vulkan 1.0 support.
- Internet access for the first native build so CMake can fetch OpenAL Soft.

## Build and install

Open this `android/` directory in Android Studio, allow Gradle sync to finish, then build or run the `app` configuration. Android Studio installs the debug APK on a connected device. The APK is written to `app/build/outputs/apk/debug/`.

The app runs fullscreen in landscape. On-screen controls provide movement, jump, drop, saber, and labeled buttons for the one-use abilities. Buttons animate with a glow and press response, and a small live FPS counter appears in the upper-right. Use Android Back to open or close Settings.

The Vulkan shader binaries are packaged in `app/src/main/assets/shaders/`. If either shader source changes, rebuild the SPIR-V files with `glslc` and replace the packaged assets before building the APK.
