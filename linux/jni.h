#ifndef SHIM_JNI_H
#define SHIM_JNI_H
typedef int jint;
typedef float jfloat;
typedef unsigned char jboolean;
typedef void *jclass;
typedef jint *jintArray;
#define JNIEXPORT
#define JNICALL
struct JNIN;
typedef const struct JNIN *JNIEnv;
struct JNIN {
    void (*SetIntArrayRegion)(JNIEnv *env, jintArray arr, jint start, jint len, const jint *buf);
};
#endif
