#include <jni.h>
#include "UnityBridge.h"

extern "C" JNIEXPORT jstring JNICALL
Java_com_noomi_mod_MainActivity_nativeVersion(JNIEnv* env, jobject) {
    return env->NewStringUTF("Native bridge scaffold 0.1 — IL2CPP binding requires dump.cs");
}
