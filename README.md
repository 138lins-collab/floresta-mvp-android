# Floresta MVP

Jogo 3D minimalista em primeira pessoa (C++, SDL2 + OpenGL legado). Código-fonte em `floresta-mvp-0.23.2/`.

- **Android (APK):** workflow `APK Android` (aba Actions) → artefato `floresta-mvp-apk`. Projeto em `android/` (SDL2 + gl4es + controles de toque); detalhes em `android/LEIA-ME.md`.
- **Windows (.exe):** workflow `EXE Windows` → artefato `floresta-mvp-windows` (exe + DLLs). Ao criar uma tag `v*` o exe sai também em Releases.
- **Linux (.deb):** `cd floresta-mvp-0.23.2 && bash build-deb.sh` (requer g++, libsdl2-dev, libgl1-mesa-dev, dpkg-dev).

Compilação manual no Windows (MSYS2 MINGW64): `g++ -std=c++17 -O2 -s main.cpp -o floresta-mvp.exe $(sdl2-config --cflags --libs) -lopengl32 -pthread`.
