# SDL3 Runner — Android Runner APK (GitHub Actions Ready)

Aplikasi Android kustom berbasis **SDL3 (release-3.2.8)** dengan dukungan penuh:
- **SDL_GPU (Vulkan)** pada Android API 26+
- **Audio** (AAudio + fallback OpenSL ES lewat `SDL_OpenAudioDeviceStream`)
- **Multitouch** penuh hingga 10+ jari (`SDL_EVENT_FINGER_*`)
- **Multi-file C++20** (`libmain.so` dinamis via `dlopen` di proses terpisah `:runner`)
- **Keamanan Android 14+**: `libmain.so` disalin ke `getCodeCacheDir()` dan di-set `read-only` (`chmod 0444`)
- **Demo bawaan** (`libdemo_sample.so`) agar Anda bisa langsung mengetes GPU + Audio + Multitouch begitu APK terpasang

## Cara Build .APK dengan GitHub Actions
1. Buat repository baru di GitHub.
2. Ekstrak seluruh isi ZIP ini ke root repository, lalu `git push` ke branch `main`.
3. Buka tab **Actions** → workflow **Build SDL3 Runner APK & SDK** akan berjalan otomatis.
4. Setelah selesai, unduh **2 artifact**:
   - `SDL3Runner-debug-apk` → pasang di HP Android Anda.
   - `acode-sdl3-sdk-arm64` → ekstrak ke `~/.acode-sdl3/sdk` di terminal Acode/Termux agar header & `libSDL3.so` 100% cocok dengan APK.

## Identitas Build
- App Name: `SDL3 Runner`
- Package Name: `com.acodesdl3.runner`
- Min/Target SDK: `26` / `35`
- ABI: `arm64-v8a`
- Orientasi: `sensorLandscape`
