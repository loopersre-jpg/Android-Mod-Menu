#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <cstdint>
#include <sys/mman.h>
#include <unistd.h>

#define LOG_TAG "MODMENU"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// Feature toggles — the menu will point at these later.
bool g_GodMode      = false;
bool g_InfiniteAmmo = false;
bool g_NoRecoil     = false;

// IL2CPP exports we need.
typedef void* (*domain_get_t)(void);
typedef void* (*domain_assembly_open_t)(void*, const char*);
typedef void* (*assembly_get_image_t)(void*);
typedef void* (*class_from_name_t)(void*, const char*, const char*);
typedef void* (*class_get_method_from_name_t)(void*, const char*, int);

static domain_get_t                 il2cpp_domain_get;
static domain_assembly_open_t       il2cpp_domain_assembly_open;
static assembly_get_image_t         il2cpp_assembly_get_image;
static class_from_name_t            il2cpp_class_from_name;
static class_get_method_from_name_t il2cpp_class_get_method_from_name;

bool resolveIl2Cpp() {
    void* h = dlopen("libil2cpp.so", RTLD_LAZY);
    if (!h) { LOGE("libil2cpp.so not loaded"); return false; }

    il2cpp_domain_get                 = (domain_get_t)                 dlsym(h, "il2cpp_domain_get");
    il2cpp_domain_assembly_open       = (domain_assembly_open_t)       dlsym(h, "il2cpp_domain_assembly_open");
    il2cpp_assembly_get_image         = (assembly_get_image_t)         dlsym(h, "il2cpp_assembly_get_image");
    il2cpp_class_from_name            = (class_from_name_t)            dlsym(h, "il2cpp_class_from_name");
    il2cpp_class_get_method_from_name = (class_get_method_from_name_t) dlsym(h, "il2cpp_class_get_method_from_name");

    if (!il2cpp_domain_get || !il2cpp_domain_assembly_open || !il2cpp_assembly_get_image ||
        !il2cpp_class_from_name || !il2cpp_class_get_method_from_name) {
        LOGE("one or more il2cpp exports missing");
        return false;
    }
    LOGI("il2cpp resolved");
    return true;
}

// Look up a method address by class/method name. Returns nullptr if not found.
void* findMethod(const char* imageName, const char* ns, const char* klass,
                 const char* method, int argc) {
    void* domain = il2cpp_domain_get();
    void* asm_   = il2cpp_domain_assembly_open(domain, imageName);
    if (!asm_) { LOGE("assembly %s missing", imageName); return nullptr; }
    void* image  = il2cpp_assembly_get_image(asm_);
    void* cls    = il2cpp_class_from_name(image, ns, klass);
    if (!cls) { LOGE("class %s.%s missing", ns, klass); return nullptr; }
    void* mi     = il2cpp_class_get_method_from_name(cls, method, argc);
    if (!mi) { LOGE("method %s missing", method); return nullptr; }
    return *(void**)mi; // MethodInfo's first field is the function pointer
}

// Called once from the Java side after System.loadLibrary("modmenu").
extern "C" JNIEXPORT jint JNICALL
Java_com_yourpackage_MainActivity_menuOn(JNIEnv*, jclass) {
    if (!resolveIl2Cpp()) return -1;
    LOGI("menuOn: il2cpp ok");

    // Placeholder — swap these strings for real symbols from your dump.cs.
    void* addr = findMethod("Assembly-CSharp.dll", "", "Player", "TakeDamage", 2);
    if (addr) {
        LOGI("TakeDamage found at %p", addr);
    } else {
        LOGE("TakeDamage not found — update class/method names");
    }

    return 0;
}
