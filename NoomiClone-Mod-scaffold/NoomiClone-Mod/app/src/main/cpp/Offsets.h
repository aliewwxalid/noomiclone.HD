#pragma once

// Fill these strings from the matching dump.cs / metadata for the exact build.
// These are names/placeholders, NOT verified symbols or byte offsets.
namespace Offsets {
    namespace Assemblies {
        inline constexpr char Grab[]       = "NoomiClone.Grab";
        inline constexpr char Noomi[]      = "NoomiClone.Noomi";
        inline constexpr char Cameras[]    = "NoomiClone.Cameras";
        inline constexpr char Trampoline[] = "NoomiClone.Trampoline";
    }

    namespace Classes {
        // Replace with namespace + class names from dump.cs.
        inline constexpr char GrabNamespace[] = "REPLACE_NAMESPACE";
        inline constexpr char GrabController[] = "REPLACE_GRAB_CONTROLLER";
        inline constexpr char PlayerNamespace[] = "REPLACE_NAMESPACE";
        inline constexpr char PlayerController[] = "REPLACE_PLAYER_CONTROLLER";
        inline constexpr char CameraNamespace[] = "REPLACE_NAMESPACE";
        inline constexpr char CameraController[] = "REPLACE_CAMERA_CONTROLLER";
        inline constexpr char TrampolineNamespace[] = "REPLACE_NAMESPACE";
        inline constexpr char TrampolineController[] = "REPLACE_TRAMPOLINE_CONTROLLER";
    }

    namespace Fields {
        inline constexpr char GrabLimit[] = "REPLACE_GRAB_LIMIT_FIELD";
        inline constexpr char PlayerTransform[] = "REPLACE_PLAYER_TRANSFORM_FIELD";
        inline constexpr char BoneTransforms[] = "REPLACE_BONE_TRANSFORMS_FIELD";
    }

    namespace Methods {
        // UnityEngine methods/properties; verify names/signatures against target Unity version.
        inline constexpr char TimeClass[] = "Time";
        inline constexpr char TimeNamespace[] = "UnityEngine";
        inline constexpr char SetTimeScale[] = "set_timeScale";
        inline constexpr char PhysicsClass[] = "Physics";
        inline constexpr char SetGravity[] = "set_gravity";
        inline constexpr char TransformClass[] = "Transform";
        inline constexpr char SetLocalScale[] = "set_localScale";
    }
}
