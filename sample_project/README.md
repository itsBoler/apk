# Sample Project: C++20 + SDL3 + SDL_GPU + Audio + Multitouch

Project contoh multi-file siap compile di terminal bawaan Acode menggunakan plugin **AcodeSDL3**.

## Struktur File
- `sdl3.json` — Konfigurasi build (nama project, standar C++20, folder sumber, shaders, flags).
- `src/main.cpp` — Entry point `main()` (menggunakan `<SDL3/SDL_main.h>`), menangani pause/resume Android.
- `src/input.hpp` / `src/input.cpp` — Penanganan multitouch hingga 10 jari (`SDL_EVENT_FINGER_*`) + fallback mouse.
- `src/audio.hpp` / `src/audio.cpp` — Synth polifonik pentatonik real-time lewat `SDL_OpenAudioDeviceStream` (AAudio di Android).
- `src/renderer.hpp` / `src/renderer.cpp` — Pipeline **SDL_GPU** (Vulkan SPIR-V) dengan fallback aman jika file `.spv` belum di-compile.
- `shaders/quad.vert` & `shaders/quad.frag` — Shader GLSL 450 (set 3 binding 0 sesuai konvensi `SDL_GPU`).

## Cara Menjalankan
1. Buka folder project ini di Acode.
2. Tekan tombol **Play (SDL3)** pada toolbar editor.
3. Acode akan meng-compile semua file `.cpp` secara paralel dan shader `.spv` (bila `glslc` tersedia), lalu membuka **SDL3 Runner**.
