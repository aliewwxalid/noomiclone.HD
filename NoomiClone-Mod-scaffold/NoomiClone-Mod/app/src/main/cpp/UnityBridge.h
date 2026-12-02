#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace UnityBridge {
    struct Vec3 { float x, y, z; };

    struct MenuState {
        bool gravityEnabled = false;
        Vec3 gravity{0.0f, -9.81f, 0.0f};
        bool timeScaleEnabled = false;
        float timeScale = 1.0f;
        bool playerScaleEnabled = false;
        Vec3 playerScale{1.0f, 1.0f, 1.0f};
        bool boneScaleEnabled = false;
        Vec3 boneScale{1.0f, 1.0f, 1.0f};
        bool grabLimitEnabled = false;
        int32_t grabLimit = 1;
    };

    // Target pointers must be acquired by a project-specific, authorized
    // Unity-side adapter. The bridge deliberately does not guess object locations.
    struct Targets {
        void* playerTransform = nullptr;
        std::vector<void*> boneTransforms;
        void* grabController = nullptr;
    };

    bool Initialize();
    bool IsReady();
    void SetTargets(const Targets& targets);

    // Call only from the Unity main thread after IL2CPP is initialized.
    bool ApplyMenuState(const MenuState& state, std::string* error = nullptr);

    const char* LastError();
}
