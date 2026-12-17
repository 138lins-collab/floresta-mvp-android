# Floresta MVP

Jogo 3D minimalista em primeira pessoa (C++, SDL2 + OpenGL legado). Codigo-fonte em `floresta-mvp-0.22.6/`.

- **Windows (.exe):** workflow `EXE Windows` (aba Actions) -> artefato `floresta-mvp-windows` (exe + DLLs). Ao criar uma tag `v*` o exe sai tambem em Releases.
- **Android (APK):** workflow `APK Android` (`floresta-android-leve.zip`).
- **Linux (.deb):** `cd floresta-mvp-0.22.6 && bash build-deb.sh` (requer g++, libsdl2-dev, libgl1-mesa-dev, dpkg-dev).

Compilacao manual no Windows (MSYS2 MINGW64): `g++ -std=c++17 -O2 -s main.cpp -o floresta-mvp.exe $(sdl2-config --cflags --libs) -lopengl32 -pthread`.
