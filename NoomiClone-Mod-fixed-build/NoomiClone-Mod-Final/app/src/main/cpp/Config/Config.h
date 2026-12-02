#pragma once
#include "../UnityBridge.h"
#include <string>
#include <vector>

namespace Config {
    struct Waypoint {
        std::string name;
        UnityBridge::Vec3 position{0, 0, 0};
        float yaw = 0.0f;
    };

    struct Settings {
        UnityBridge::MenuState menu;
        bool flyEnabled = false;
        bool ragdollEnabled = false;
        bool swingEnabled = false;
        bool spinEnabled = false;
        bool freeCameraEnabled = false;
        float cameraFov = 60.0f;
        std::vector<Waypoint> waypoints;
    };

    enum class Preset { Default, Realism, Space, VideoEdit };

    Settings Defaults(Preset preset = Preset::Default);
    bool Save(const std::string& directory, const std::string& fileName,
              const Settings& settings, std::string* error = nullptr);
    bool Load(const std::string& directory, const std::string& fileName,
              Settings& settings, std::string* error = nullptr);
    bool ApplyPreset(Settings& settings, Preset preset);
}
