// Read-only OpenXR instance/system capability probe. No session or game hooks.
#define XR_NO_PROTOTYPES
#include <windows.h>
#include <openxr/openxr.h>
#include <cstdio>
#include <cstring>
#include <vector>

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) { std::fprintf(stderr, "Usage: xr_probe <absolute loader DLL>\n"); return 2; }
    HMODULE loader = LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (!loader) { std::fprintf(stderr, "Load loader failed: %lu\n", GetLastError()); return 3; }
    auto get = reinterpret_cast<PFN_xrGetInstanceProcAddr>(reinterpret_cast<void*>(GetProcAddress(loader, "xrGetInstanceProcAddr")));
    if (!get) return 4;
    PFN_xrEnumerateInstanceExtensionProperties enumerate = nullptr;
    PFN_xrCreateInstance create = nullptr;
    get(XR_NULL_HANDLE, "xrEnumerateInstanceExtensionProperties", reinterpret_cast<PFN_xrVoidFunction*>(&enumerate));
    get(XR_NULL_HANDLE, "xrCreateInstance", reinterpret_cast<PFN_xrVoidFunction*>(&create));
    if (!enumerate || !create) return 5;
    uint32_t count = 0;
    XrResult result = enumerate(nullptr, 0, &count, nullptr);
    if (XR_FAILED(result) || count > 4096) { std::printf("extensions_result=%d\n", result); return 6; }
    std::vector<XrExtensionProperties> extensions(count, {XR_TYPE_EXTENSION_PROPERTIES});
    result = enumerate(nullptr, count, &count, extensions.data());
    if (XR_FAILED(result)) return 7;
    for (const auto& extension : extensions) std::printf("extension=%s version=%u\n", extension.extensionName, extension.extensionVersion);
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    std::strcpy(ci.applicationInfo.applicationName, "BunkerVR capability probe");
    std::strcpy(ci.applicationInfo.engineName, "HPL3.5");
    ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    XrInstance instance = XR_NULL_HANDLE;
    result = create(&ci, &instance);
    std::printf("create_instance=%d\n", result);
    if (XR_FAILED(result)) return 8;
    PFN_xrDestroyInstance destroy = nullptr;
    PFN_xrGetInstanceProperties properties = nullptr;
    PFN_xrGetSystem getSystem = nullptr;
    PFN_xrGetSystemProperties systemProperties = nullptr;
    PFN_xrEnumerateViewConfigurationViews views = nullptr;
    get(instance, "xrDestroyInstance", reinterpret_cast<PFN_xrVoidFunction*>(&destroy));
    get(instance, "xrGetInstanceProperties", reinterpret_cast<PFN_xrVoidFunction*>(&properties));
    get(instance, "xrGetSystem", reinterpret_cast<PFN_xrVoidFunction*>(&getSystem));
    get(instance, "xrGetSystemProperties", reinterpret_cast<PFN_xrVoidFunction*>(&systemProperties));
    get(instance, "xrEnumerateViewConfigurationViews", reinterpret_cast<PFN_xrVoidFunction*>(&views));
    if (!destroy || !properties || !getSystem || !systemProperties || !views) return 9;
    XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
    result = properties(instance, &ip);
    if (XR_SUCCEEDED(result)) std::printf("runtime=%s version=%llu\n", ip.runtimeName, static_cast<unsigned long long>(ip.runtimeVersion));
    XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
    si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XrSystemId system = XR_NULL_SYSTEM_ID;
    result = getSystem(instance, &si, &system);
    std::printf("get_system=%d\n", result);
    int code = XR_FAILED(result) ? 10 : 0;
    if (!code) {
        XrSystemProperties sp{XR_TYPE_SYSTEM_PROPERTIES};
        result = systemProperties(instance, system, &sp);
        if (XR_SUCCEEDED(result)) std::printf("system=%s orientation=%u position=%u max_texture=%ux%u\n", sp.systemName,
            sp.trackingProperties.orientationTracking, sp.trackingProperties.positionTracking,
            sp.graphicsProperties.maxSwapchainImageWidth, sp.graphicsProperties.maxSwapchainImageHeight);
        count = 0;
        result = views(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &count, nullptr);
        if (XR_SUCCEEDED(result) && count < 64) {
            std::vector<XrViewConfigurationView> v(count, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
            result = views(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, count, &count, v.data());
            if (XR_SUCCEEDED(result)) for (uint32_t i=0; i<count; ++i) std::printf("eye=%u recommended=%ux%u samples=%u\n", i,
                v[i].recommendedImageRectWidth, v[i].recommendedImageRectHeight, v[i].recommendedSwapchainSampleCount);
        }
    }
    destroy(instance);
    FreeLibrary(loader);
    return code;
}
