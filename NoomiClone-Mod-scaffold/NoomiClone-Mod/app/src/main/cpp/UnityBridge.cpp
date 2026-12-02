#include "UnityBridge.h"
#include "Offsets.h"

#include <android/log.h>
#include <dlfcn.h>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "NoomiBridge", __VA_ARGS__)

namespace {
    using Il2CppDomain = void;
    using Il2CppAssembly = void;
    using Il2CppImage = void;
    using Il2CppClass = void;
    using Il2CppObject = void;
    using Il2CppField = void;
    using Il2CppMethod = void;
    using Il2CppString = void;

    struct Api {
        Il2CppDomain* (*domain_get)() = nullptr;
        const Il2CppAssembly** (*domain_get_assemblies)(Il2CppDomain*, size_t*) = nullptr;
        const Il2CppImage* (*assembly_get_image)(const Il2CppAssembly*) = nullptr;
        const char* (*image_get_name)(const Il2CppImage*) = nullptr;
        Il2CppClass* (*class_from_name)(const Il2CppImage*, const char*, const char*) = nullptr;
        Il2CppField* (*class_get_field_from_name)(Il2CppClass*, const char*) = nullptr;
        void (*field_set_value)(Il2CppObject*, Il2CppField*, void*) = nullptr;
        const Il2CppMethod* (*class_get_method_from_name)(Il2CppClass*, const char*, int) = nullptr;
        Il2CppObject* (*runtime_invoke)(const Il2CppMethod*, void*, void**, Il2CppObject**) = nullptr;
    } g;
    void* g_lib = nullptr;
    std::mutex g_mutex;
    UnityBridge::Targets g_targets;
    std::string g_error;

    template <typename T>
    bool Resolve(T& out, const char* name) {
        out = reinterpret_cast<T>(dlsym(g_lib, name));
        if (!out) {
            g_error = std::string("Missing IL2CPP export: ") + name;
            return false;
        }
        return true;
    }

    const Il2CppImage* FindImage(const char* wanted) {
        size_t count = 0;
        auto domain = g.domain_get ? g.domain_get() : nullptr;
        if (!domain || !g.domain_get_assemblies) return nullptr;
        auto assemblies = g.domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; ++i) {
            auto image = g.assembly_get_image(assemblies[i]);
            const char* name = image && g.image_get_name ? g.image_get_name(image) : nullptr;
            if (name && (std::strcmp(name, wanted) == 0 ||
                         (std::string(name) + ".dll") == wanted)) return image;
        }
        return nullptr;
    }

    Il2CppClass* FindClass(const char* assembly, const char* namesp, const char* klass) {
        auto image = FindImage(assembly);
        if (!image) {
            g_error = std::string("Assembly not found: ") + assembly;
            return nullptr;
        }
        auto result = g.class_from_name(image, namesp, klass);
        if (!result) g_error = std::string("Class not found: ") + namesp + "." + klass;
        return result;
    }

    bool Invoke(const char* assembly, const char* namesp, const char* klass,
                const char* methodName, void* instance, int argc, void** args) {
        auto klassPtr = FindClass(assembly, namesp, klass);
        if (!klassPtr) return false;
        auto method = g.class_get_method_from_name(klassPtr, methodName, argc);
        if (!method) {
            g_error = std::string("Method not found: ") + klass + "::" + methodName;
            return false;
        }
        Il2CppObject* exception = nullptr;
        g.runtime_invoke(method, instance, args, &exception);
        if (exception) {
            g_error = std::string("Exception invoking: ") + klass + "::" + methodName;
            return false;
        }
        return true;
    }

    bool InvokeStatic(const char* assembly, const char* namesp, const char* klass,
                      const char* methodName, int argc, void** args) {
        return Invoke(assembly, namesp, klass, methodName, nullptr, argc, args);
    }

    bool SetTransformScale(void* transform, const UnityBridge::Vec3& scale) {
        if (!transform) return true; // target not registered; skip rather than dereference.
        void* args[] = { const_cast<UnityBridge::Vec3*>(&scale) };
        return Invoke("UnityEngine.CoreModule", Offsets::Methods::TimeNamespace,
                      Offsets::Methods::TransformClass,
                      Offsets::Methods::SetLocalScale, transform, 1, args);
    }
}

namespace UnityBridge {
    bool Initialize() {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_lib) return g.domain_get && g.domain_get();
        g_lib = dlopen("libil2cpp.so", RTLD_NOW);
        if (!g_lib) {
            g_error = "libil2cpp.so is not loaded/visible in this process";
            return false;
        }
        bool ok =
            Resolve(g.domain_get, "il2cpp_domain_get") &&
            Resolve(g.domain_get_assemblies, "il2cpp_domain_get_assemblies") &&
            Resolve(g.assembly_get_image, "il2cpp_assembly_get_image") &&
            Resolve(g.image_get_name, "il2cpp_image_get_name") &&
            Resolve(g.class_from_name, "il2cpp_class_from_name") &&
            Resolve(g.class_get_field_from_name, "il2cpp_class_get_field_from_name") &&
            Resolve(g.field_set_value, "il2cpp_field_set_value") &&
            Resolve(g.class_get_method_from_name, "il2cpp_class_get_method_from_name") &&
            Resolve(g.runtime_invoke, "il2cpp_runtime_invoke");
        if (!ok) {
            dlclose(g_lib);
            g_lib = nullptr;
            return false;
        }
        if (!g.domain_get()) {
            g_error = "IL2CPP domain is not initialized yet";
            return false;
        }
        return true;
    }

    bool IsReady() { return g_lib && g.domain_get && g.domain_get(); }

    void SetTargets(const Targets& targets) {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_targets = targets;
    }

    bool ApplyMenuState(const MenuState& state, std::string* error) {
        if (!IsReady()) {
            if (error) *error = "Call Initialize after IL2CPP startup.";
            return false;
        }
        std::lock_guard<std::mutex> lock(g_mutex);
        bool ok = true;

        if (state.timeScaleEnabled) {
            float value = std::clamp(state.timeScale, 0.05f, 3.0f);
            void* args[] = { &value };
            ok &= InvokeStatic("UnityEngine.CoreModule", Offsets::Methods::TimeNamespace,
                               Offsets::Methods::TimeClass, Offsets::Methods::SetTimeScale, 1, args);
        }
        if (state.gravityEnabled) {
            Vec3 value = state.gravity;
            void* args[] = { &value };
            ok &= InvokeStatic("UnityEngine.PhysicsModule", Offsets::Methods::TimeNamespace,
                               Offsets::Methods::PhysicsClass, Offsets::Methods::SetGravity, 1, args);
        }
        if (state.playerScaleEnabled && g_targets.playerTransform)
            ok &= SetTransformScale(g_targets.playerTransform, state.playerScale);

        if (state.boneScaleEnabled) {
            for (void* bone : g_targets.boneTransforms)
                if (bone) ok &= SetTransformScale(bone, state.boneScale);
        }

        if (state.grabLimitEnabled && g_targets.grabController) {
            auto grabClass = FindClass(Offsets::Assemblies::Grab,
                                       Offsets::Classes::GrabNamespace,
                                       Offsets::Classes::GrabController);
            auto field = grabClass ? g.class_get_field_from_name(grabClass, Offsets::Fields::GrabLimit) : nullptr;
            if (!field) {
                g_error = "Grab-limit field not found; fill Offsets.h from dump.cs";
                ok = false;
            } else {
                int32_t limit = std::clamp(state.grabLimit, 0, 100);
                g.field_set_value(static_cast<Il2CppObject*>(g_targets.grabController), field, &limit);
            }
        }

        if (!ok && error) *error = g_error;
        return ok;
    }

    const char* LastError() { return g_error.c_str(); }
}
