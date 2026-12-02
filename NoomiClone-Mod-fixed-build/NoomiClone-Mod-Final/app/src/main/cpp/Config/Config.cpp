#include "Config.h"
#include <nlohmann/json.hpp>
#include <android/log.h>
#include <sys/stat.h>
#include <fstream>
#include <cstdio>
#include <algorithm>

using json = nlohmann::json;

namespace {
    json VecToJson(const UnityBridge::Vec3& v) {
        return json{{"x", v.x}, {"y", v.y}, {"z", v.z}};
    }
    UnityBridge::Vec3 VecFromJson(const json& j, UnityBridge::Vec3 fallback) {
        if (!j.is_object()) return fallback;
        return {j.value("x", fallback.x), j.value("y", fallback.y), j.value("z", fallback.z)};
    }
    json ToJson(const Config::Settings& s) {
        json wps = json::array();
        for (const auto& w : s.waypoints)
            wps.push_back({{"name", w.name}, {"position", VecToJson(w.position)}, {"yaw", w.yaw}});
        const auto& m = s.menu;
        return {
            {"version", 1},
            {"menu", {
                {"gravityEnabled", m.gravityEnabled}, {"gravity", VecToJson(m.gravity)},
                {"timeScaleEnabled", m.timeScaleEnabled}, {"timeScale", m.timeScale},
                {"playerScaleEnabled", m.playerScaleEnabled}, {"playerScale", VecToJson(m.playerScale)},
                {"boneScaleEnabled", m.boneScaleEnabled}, {"boneScale", VecToJson(m.boneScale)},
                {"grabLimitEnabled", m.grabLimitEnabled}, {"grabLimit", m.grabLimit}
            }},
            {"features", {
                {"flyEnabled", s.flyEnabled}, {"ragdollEnabled", s.ragdollEnabled},
                {"swingEnabled", s.swingEnabled}, {"spinEnabled", s.spinEnabled},
                {"freeCameraEnabled", s.freeCameraEnabled}, {"cameraFov", s.cameraFov}
            }},
            {"waypoints", wps}
        };
    }
    bool SafeFileName(const std::string& name) {
        return !name.empty() && name.find('/') == std::string::npos &&
               name.find("..") == std::string::npos && name.size() <= 64;
    }
}

namespace Config {
    Settings Defaults(Preset preset) {
        Settings s{};
        switch (preset) {
            case Preset::Realism:
                s.menu.gravity = {0, -9.81f, 0};
                s.menu.timeScale = 1.0f;
                s.cameraFov = 60.0f;
                break;
            case Preset::Space:
                s.menu.gravityEnabled = true;
                s.menu.gravity = {0, -1.2f, 0};
                s.menu.timeScaleEnabled = true;
                s.menu.timeScale = 1.0f;
                s.flyEnabled = true;
                s.cameraFov = 85.0f;
                break;
            case Preset::VideoEdit:
                s.menu.timeScaleEnabled = true;
                s.menu.timeScale = 0.5f;
                s.freeCameraEnabled = true;
                s.cameraFov = 70.0f;
                break;
            case Preset::Default:
            default:
                s.menu.gravity = {0, -9.81f, 0};
                s.menu.timeScale = 1.0f;
                s.cameraFov = 60.0f;
                break;
        }
        return s;
    }

    bool ApplyPreset(Settings& settings, Preset preset) {
        settings = Defaults(preset);
        return true;
    }

    bool Save(const std::string& directory, const std::string& fileName,
              const Settings& settings, std::string* error) {
        if (!SafeFileName(fileName)) {
            if (error) *error = "Invalid config filename";
            return false;
        }
        mkdir(directory.c_str(), 0700);
        const std::string path = directory + "/" + fileName;
        const std::string temp = path + ".tmp";
        try {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            if (!out) throw std::runtime_error("Cannot open temporary config file");
            out << ToJson(settings).dump(2);
            out.flush();
            if (!out) throw std::runtime_error("Failed writing config");
            out.close();
            if (std::rename(temp.c_str(), path.c_str()) != 0)
                throw std::runtime_error("Atomic config rename failed");
            return true;
        } catch (const std::exception& e) {
            std::remove(temp.c_str());
            if (error) *error = e.what();
            return false;
        }
    }

    bool Load(const std::string& directory, const std::string& fileName,
              Settings& settings, std::string* error) {
        if (!SafeFileName(fileName)) {
            if (error) *error = "Invalid config filename";
            return false;
        }
        try {
            std::ifstream in(directory + "/" + fileName, std::ios::binary);
            if (!in) throw std::runtime_error("Config file not found");
            json j; in >> j;
            if (j.value("version", 0) != 1) throw std::runtime_error("Unsupported config version");
            Settings parsed = Defaults();
            const auto m = j.value("menu", json::object());
            parsed.menu.gravityEnabled = m.value("gravityEnabled", false);
            parsed.menu.gravity = VecFromJson(m.value("gravity", json::object()), parsed.menu.gravity);
            parsed.menu.timeScaleEnabled = m.value("timeScaleEnabled", false);
            parsed.menu.timeScale = std::clamp(m.value("timeScale", 1.0f), 0.05f, 3.0f);
            parsed.menu.playerScaleEnabled = m.value("playerScaleEnabled", false);
            parsed.menu.playerScale = VecFromJson(m.value("playerScale", json::object()), parsed.menu.playerScale);
            parsed.menu.boneScaleEnabled = m.value("boneScaleEnabled", false);
            parsed.menu.boneScale = VecFromJson(m.value("boneScale", json::object()), parsed.menu.boneScale);
            parsed.menu.grabLimitEnabled = m.value("grabLimitEnabled", false);
            parsed.menu.grabLimit = std::clamp(m.value("grabLimit", 1), 0, 100);

            const auto f = j.value("features", json::object());
            parsed.flyEnabled = f.value("flyEnabled", false);
            parsed.ragdollEnabled = f.value("ragdollEnabled", false);
            parsed.swingEnabled = f.value("swingEnabled", false);
            parsed.spinEnabled = f.value("spinEnabled", false);
            parsed.freeCameraEnabled = f.value("freeCameraEnabled", false);
            parsed.cameraFov = std::clamp(f.value("cameraFov", 60.0f), 20.0f, 120.0f);

            const auto wps = j.value("waypoints", json::array());
            if (wps.is_array()) {
                for (const auto& w : wps) {
                    if (!w.is_object() || parsed.waypoints.size() >= 256) continue;
                    Waypoint p;
                    p.name = w.value("name", std::string("Waypoint"));
                    p.position = VecFromJson(w.value("position", json::object()), {0,0,0});
                    p.yaw = w.value("yaw", 0.0f);
                    parsed.waypoints.push_back(std::move(p));
                }
            }
            settings = std::move(parsed);
            return true;
        } catch (const std::exception& e) {
            if (error) *error = e.what();
            return false;
        }
    }
}
