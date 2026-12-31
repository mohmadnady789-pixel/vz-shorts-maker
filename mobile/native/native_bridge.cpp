#include <jni.h>
#include <string>
#include "vz/json_value.hpp"

extern "C" JNIEXPORT jstring JNICALL
Java_cc_vzid_shortsmaker_NativeBridge_coreVersion(JNIEnv *env,jobject) {
    return env->NewStringUTF("0.1.0-m0");
}
