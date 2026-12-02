# Integration status

| Component | Status |
|---|---|
| `Offsets.h` symbol placeholders | Included; requires exact dump.cs names |
| IL2CPP export resolver | Included; resolves exported API symbols from in-process `libil2cpp.so` |
| Unity property calls | Scaffolded; validate Unity module assembly and signatures for target build |
| Player/bone target discovery | Intentionally left to project-specific Unity adapter |
| Grab controller field | Placeholder class/field names; requires dump.cs |
| JSON config save/load | Implemented, versioned JSON, atomic temp-file rename |
| Waypoints | Implemented in config schema |
| Presets | Default, Realism, Space, Video Edit |
| Gradle / GitHub Actions | Included; CI generates wrapper JAR if absent |
| Previous overlay Steps 1–3 | Not present in current workspace; must be copied into this project |

The C++ bridge currently applies Unity static properties and target transforms only when valid target pointers are registered. `Targets` must be populated by an integration layer running in the Unity process. This project does not discover or inject into another app.

## CI update
The workflow discovers preinstalled SDK/NDK/CMake on `ubuntu-latest`, runs the full Gradle `assembleDebug` task, verifies the APK, and uploads it as an Actions artifact.
