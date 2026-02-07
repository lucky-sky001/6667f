#ifndef MINIDUMP_H
#define MINIDUMP_H
#if defined(__cplusplus)
extern "C" {
#endif
#ifdef MINIDUMP_EXPORTS
#ifdef _MSC_VER
#define MINIDUMP_API __declspec(dllexport)
#else
#define MINIDUMP_API __attribute__ ((visibility ("default")))
#endif
#else
#define MINIDUMP_API
#endif

typedef void (*MINIDUMP_CALLBACK)(void* context, const char* path);

MINIDUMP_API void InitCrashMinidumpHandler(const char* directory, MINIDUMP_CALLBACK callback, void* context);

#if defined(__cplusplus)
}
namespace minidump {
    struct CrashHandler {
        static void init(const char* directory, MINIDUMP_CALLBACK callback = nullptr, void* context = nullptr) {
            InitCrashMinidumpHandler(directory, callback, context);
        }
    };
}
#endif

#endif //MINIDUMP_H
