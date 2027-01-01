#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>

#define LOG_TAG "AcodeSDL3Loader"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

std::mutex g_mutex;
std::string g_libPath;
std::string g_projectDir;
std::string g_entrySymbol = "SDL_main";
std::string g_logFilePath;

std::string jstringToString(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) return {};
    std::string result(chars);
    env->ReleaseStringUTFChars(value, chars);
    return result;
}

void appendLogLine(const std::string& path, const char* level, const char* line) {
    if (path.empty()) return;
    std::ofstream out(path, std::ios::app);
    if (out.is_open()) {
        out << "[" << level << "] " << line << "\n";
    }
}

void startStdioRedirect(int fdTarget, const char* level, const std::string& logFilePath) {
    int pipeFds[2];
    if (pipe(pipeFds) != 0) return;

    dup2(pipeFds[1], fdTarget);
    close(pipeFds[1]);

    const int readFd = pipeFds[0];
    std::thread([readFd, level, logFilePath]() {
        char buf[512];
        std::string line;
        while (true) {
            const ssize_t n = read(readFd, buf, sizeof(buf) - 1);
            if (n <= 0) break;
            for (ssize_t i = 0; i < n; ++i) {
                if (buf[i] == '\n') {
                    __android_log_print(
                        level[0] == 'E' ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO,
                        "SDL3User",
                        "%s",
                        line.c_str()
                    );
                    appendLogLine(logFilePath, level, line.c_str());
                    line.clear();
                } else {
                    line.push_back(buf[i]);
                }
            }
        }
        if (!line.empty()) {
            __android_log_print(ANDROID_LOG_INFO, "SDL3User", "%s", line.c_str());
            appendLogLine(logFilePath, level, line.c_str());
        }
        close(readFd);
    }).detach();
}

} // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_acodesdl3_runner_RunnerActivity_nativeSetTarget(
    JNIEnv* env,
    jclass /*clazz*/,
    jstring libPath,
    jstring projectDir,
    jstring entrySymbol,
    jstring logFilePath
) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_libPath = jstringToString(env, libPath);
    g_projectDir = jstringToString(env, projectDir);
    std::string sym = jstringToString(env, entrySymbol);
    g_entrySymbol = sym.empty() ? "SDL_main" : sym;
    g_logFilePath = jstringToString(env, logFilePath);

    LOGI("Target configured: lib=%s dir=%s entry=%s",
         g_libPath.c_str(), g_projectDir.c_str(), g_entrySymbol.c_str());
}

using MainFn = int (*)(int, char**);
using AppInitFn = SDL_AppResult (*)(void**, int, char**);
using AppIterateFn = SDL_AppResult (*)(void*);
using AppEventFn = SDL_AppResult (*)(void*, SDL_Event*);
using AppQuitFn = void (*)(void*, SDL_AppResult);

extern "C" int SDL_main(int argc, char* argv[]) {
    std::string libPath;
    std::string projectDir;
    std::string entrySymbol;
    std::string logFilePath;

    {
        std::lock_guard<std::mutex> lock(g_mutex);
        libPath = g_libPath;
        projectDir = g_projectDir;
        entrySymbol = g_entrySymbol;
        logFilePath = g_logFilePath;
    }

    if (!logFilePath.empty()) {
        std::ofstream truncate(logFilePath, std::ios::trunc);
        truncate << "[INFO] Starting libmain: " << libPath << "\n";
    }

    // Redirect stdout/stderr into Android Logcat + run.log file
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    startStdioRedirect(STDOUT_FILENO, "I", logFilePath);
    startStdioRedirect(STDERR_FILENO, "E", logFilePath);

    if (!projectDir.empty()) {
        setenv("ACODE_PROJECT_DIR", projectDir.c_str(), 1);
        chdir(projectDir.c_str());
    }

    if (libPath.empty()) {
        LOGE("No shared library path provided.");
        appendLogLine(logFilePath, "E", "No shared library path provided.");
        return 1;
    }

    dlerror(); // Clear prior errors
    void* handle = dlopen(libPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        const char* err = dlerror();
        LOGE("dlopen(%s) failed: %s", libPath.c_str(), err ? err : "unknown error");
        appendLogLine(logFilePath, "E", err ? err : "dlopen failed");
        return 2;
    }

    // 1. Classic SDL_main or standard main symbol
    MainFn userMain = reinterpret_cast<MainFn>(dlsym(handle, entrySymbol.c_str()));
    if (!userMain && entrySymbol != "main") {
        userMain = reinterpret_cast<MainFn>(dlsym(handle, "main"));
    }

    int exitCode = 0;
    if (userMain) {
        LOGI("Invoking %s()", entrySymbol.c_str());
        exitCode = userMain(argc, argv);
    } else {
        // 2. SDL3 callback lifecycle fallback (SDL_AppInit/Iterate/Event/Quit)
        auto appInit = reinterpret_cast<AppInitFn>(dlsym(handle, "SDL_AppInit"));
        auto appIterate = reinterpret_cast<AppIterateFn>(dlsym(handle, "SDL_AppIterate"));
        auto appEvent = reinterpret_cast<AppEventFn>(dlsym(handle, "SDL_AppEvent"));
        auto appQuit = reinterpret_cast<AppQuitFn>(dlsym(handle, "SDL_AppQuit"));

        if (appInit && appIterate && appEvent && appQuit) {
            LOGI("Invoking SDL3 App Callbacks");
            exitCode = SDL_EnterAppMainCallbacks(argc, argv, appInit, appIterate, appEvent, appQuit);
        } else {
            LOGE("Could not find '%s', 'main', or SDL_AppInit in %s",
                 entrySymbol.c_str(), libPath.c_str());
            appendLogLine(logFilePath, "E", "Missing entry symbol in libmain.so");
            exitCode = 3;
        }
    }

    LOGI("User library exited with code %d", exitCode);
    appendLogLine(logFilePath, "I", ("Exit code: " + std::to_string(exitCode)).c_str());
    return exitCode;
}
