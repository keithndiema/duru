// =============================================================================
//  platform/Haptics.cpp — short vibrations on Android, and nothing elsewhere.
//
//  Android's vibrator can only be reached through Java, so this file calls Java from
//  C++ (JNI). It is the most specialised file here. Skip it on a first read.
// =============================================================================
#include "platform/Haptics.hpp"

#if defined(PLATFORM_ANDROID)

#include <android/log.h>
#include <android_native_app_glue.h>
#include <jni.h>

// raylib exposes the native app (not declared in raylib.h).
extern "C" struct android_app* GetAndroidApp(void);

namespace lumbra::haptics {

namespace {
// JNI handles are cached for the lifetime of the activity. They live in this
// translation unit only (internal linkage), wrapped in one struct.
struct Jni {
    JavaVM* vm = nullptr;
    jobject vibrator = nullptr;        // global ref
    jclass effectClass = nullptr;      // global ref: android.os.VibrationEffect (API 26+)
    jmethodID createOneShot = nullptr; // static VibrationEffect createOneShot(long,int)
    jmethodID vibrateEffect = nullptr; // void vibrate(VibrationEffect)
    jmethodID vibrateLegacy = nullptr; // void vibrate(long)  (API < 26)
    bool ok = false;
};
Jni& jni() {
    static Jni instance; // function-local static: created on first use
    return instance;
}

bool clearException(JNIEnv* env) {
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return true;
    }
    return false;
}

JNIEnv* attach() {
    JNIEnv* env = nullptr;
    if (!jni().vm) return nullptr;
    if (jni().vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK) return env;
    if (jni().vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return nullptr;
    return env;
}
} // namespace

void init() {
    Jni& j = jni();
    android_app* app = GetAndroidApp();
    if (!app || !app->activity) return;
    j.vm = app->activity->vm;
    JNIEnv* env = attach();
    if (!env) return;

    jobject activity = app->activity->clazz;
    jclass contextClass = env->FindClass("android/content/Context");
    if (clearException(env) || !contextClass) return;
    jfieldID field = env->GetStaticFieldID(contextClass, "VIBRATOR_SERVICE", "Ljava/lang/String;");
    if (clearException(env) || !field) return;
    jobject serviceName = env->GetStaticObjectField(contextClass, field);
    jclass activityClass = env->GetObjectClass(activity);
    jmethodID getService = env->GetMethodID(activityClass, "getSystemService",
                                            "(Ljava/lang/String;)Ljava/lang/Object;");
    if (clearException(env) || !getService) return;
    jobject vib = env->CallObjectMethod(activity, getService, serviceName);
    if (clearException(env) || !vib) return;

    jclass vibClass = env->GetObjectClass(vib);
    jmethodID hasVibrator = env->GetMethodID(vibClass, "hasVibrator", "()Z");
    if (clearException(env) || !hasVibrator) return;
    if (!env->CallBooleanMethod(vib, hasVibrator) || clearException(env)) return;

    j.vibrator = env->NewGlobalRef(vib);
    jclass effect = env->FindClass("android/os/VibrationEffect");
    if (!clearException(env) && effect) {
        j.effectClass = static_cast<jclass>(env->NewGlobalRef(effect));
        j.createOneShot =
            env->GetStaticMethodID(effect, "createOneShot", "(JI)Landroid/os/VibrationEffect;");
        j.vibrateEffect = env->GetMethodID(vibClass, "vibrate", "(Landroid/os/VibrationEffect;)V");
        clearException(env);
    }
    if (!j.createOneShot || !j.vibrateEffect) {
        j.vibrateLegacy = env->GetMethodID(vibClass, "vibrate", "(J)V");
        clearException(env);
    }
    j.ok = (j.createOneShot && j.vibrateEffect) || j.vibrateLegacy;
    __android_log_print(ANDROID_LOG_INFO, "Lumbra", "haptics %s", j.ok ? "ready" : "unavailable");
}

void shutdown() {
    Jni& j = jni();
    if (JNIEnv* env = attach()) {
        if (j.vibrator) env->DeleteGlobalRef(j.vibrator);
        if (j.effectClass) env->DeleteGlobalRef(j.effectClass);
    }
    j = Jni{};
}

bool available() {
    return jni().ok;
}

void pulse(int ms) {
    Jni& j = jni();
    if (!j.ok) return;
    ms = ms < 5 ? 5 : (ms > 100 ? 100 : ms);
    JNIEnv* env = attach();
    if (!env) return;
    if (j.createOneShot && j.vibrateEffect) {
        constexpr jint kDefaultAmplitude = -1; // VibrationEffect.DEFAULT_AMPLITUDE
        jobject effect = env->CallStaticObjectMethod(j.effectClass, j.createOneShot,
                                                     static_cast<jlong>(ms), kDefaultAmplitude);
        if (!clearException(env) && effect) {
            env->CallVoidMethod(j.vibrator, j.vibrateEffect, effect);
            env->DeleteLocalRef(effect);
        }
    } else {
        env->CallVoidMethod(j.vibrator, j.vibrateLegacy, static_cast<jlong>(ms));
    }
    if (clearException(env)) j.ok = false; // e.g. VIBRATE permission missing: stop trying
}

} // namespace lumbra::haptics

#else // Desktop / Web: no vibration motor.

namespace lumbra::haptics {
void init() {}
void shutdown() {}
void pulse(int) {}
bool available() {
    return false;
}
} // namespace lumbra::haptics

#endif
