# NoomiClone-Mod — integration scaffold

This archive contains the Step 4/5 native and config scaffolding plus an Android Gradle build skeleton.

## Important scope
- The APK inspected so far exposes `global-metadata.dat` and assembly-name metadata, but not the class/field/method definitions needed to bind actual game controllers.
- `Offsets.h` therefore contains editable placeholders. Do not treat them as verified offsets or verified game symbols.
- `UnityBridge::ApplyMenuState` must be called from a Unity-main-thread integration point inside a project you own or are authorized to modify.
- The floating overlay from the earlier step is not reconstructed here because its source files were not present in the workspace. Add those existing Java/C++ files under `app/src/main/` before expecting the overlay UI to appear.
- The Gradle project is a bootstrap scaffold, not a reconstruction of missing Steps 1–3.

## Build
GitHub Actions installs Gradle, creates the wrapper if needed, then runs:
```bash
./gradlew assembleDebug
```
Locally, with Gradle installed:
```bash
gradle wrapper --gradle-version 8.9
./gradlew assembleDebug
```

## IL2CPP integration
1. Extract the matching `libil2cpp.so`, metadata and `dump.cs` from the installed split APK set.
2. Fill in the class/method/field strings in `app/src/main/cpp/Offsets.h`.
3. Implement project-specific target providers in `UnityBridge.cpp` or register them through `UnityBridge::SetTargets`.
4. Call `UnityBridge::ApplyMenuState(state)` from the Unity main thread. Do not call Unity APIs from the Android overlay service thread.

## Config
`Config::Save` / `Config::Load` use `nlohmann/json` fetched by CMake. Config files are stored under the app's internal files directory. The Java layer should pass `getFilesDir().getAbsolutePath()` to native code; do not hardcode `/data/data/...` because Android package IDs and storage layouts can differ.

## CI Android SDK selection
The workflow uses the SDK/NDK/CMake already installed on `ubuntu-latest`, discovers the newest installed NDK and CMake directories and passes their versions to Gradle. It does not run `android-actions/setup-android` or request the removed `tools` package.
