#!/usr/bin/env bash
# SPDX-License-Identifier: MIT (veja floresta-mvp-0.23.2/LICENSE)
# Baixa as duas bibliotecas que o port Android usa, nas versoes testadas, e copia as classes Java do SDL:
#   app/jni/SDL    <- SDL 2.30.12 (janela, toque, som)              github.com/libsdl-org/SDL      (zlib)
#   app/jni/gl4es  <- gl4es (OpenGL 2.1 -> OpenGL ES 2.0)          github.com/ptitSeb/gl4es       (MIT)
# Rode uma vez antes de abrir no Android Studio ou de compilar (o GitHub Actions ja roda sozinho).
# Requer: git e bash (no Windows, use o Git Bash).
set -euo pipefail
cd "$(dirname "$0")"

SDL_COMMIT=0aef2c3612294b8ed4fb9626b8426f4c9c835c6d     # branch release-2.30.x (2.30.12)
GL4ES_COMMIT=806c8089e60c2a266588f2580a4a3d90452c7b6d

fetch() {   # pasta, url, commit
    if [ ! -d "$1/.git" ]; then rm -rf "$1"; git init -q "$1"; git -C "$1" remote add origin "$2"; fi
    echo "baixando $2 ($3)..."
    git -C "$1" fetch -q --depth 1 origin "$3"
    git -C "$1" checkout -q -f FETCH_HEAD
}
fetch app/jni/SDL   https://github.com/libsdl-org/SDL.git "$SDL_COMMIT"
fetch app/jni/gl4es https://github.com/ptitSeb/gl4es.git  "$GL4ES_COMMIT"

# gl4es: o jogo chama initialize_gl4es() depois de criar o contexto, entao desliga a inicializacao automatica
sed -i.bak 's/^#LOCAL_CFLAGS += -DNO_INIT_CONSTRUCTOR/LOCAL_CFLAGS += -DNO_INIT_CONSTRUCTOR/' app/jni/gl4es/Android.mk
rm -f app/jni/gl4es/Android.mk.bak
# o Android.mk do gl4es esqueceu o accum.c (glAccum); sem ele o link do libmain.so falha
grep -q 'src/gl/accum.c' app/jni/gl4es/Android.mk || sed -i.bak 's|^LOCAL_SRC_FILES := \\$|LOCAL_SRC_FILES := \\\n\tsrc/gl/accum.c \\|' app/jni/gl4es/Android.mk
rm -f app/jni/gl4es/Android.mk.bak
grep -q 'src/gl/accum.c' app/jni/gl4es/Android.mk || { echo "ERRO: nao consegui incluir accum.c no gl4es"; exit 1; }
grep -q '^LOCAL_CFLAGS += -DNO_INIT_CONSTRUCTOR' app/jni/gl4es/Android.mk || { echo "ERRO: nao consegui ajustar app/jni/gl4es/Android.mk"; exit 1; }
# NOEGL: o gl4es testa a GPU no contexto que o SDL ja criou. Sem isso ele abre um contexto EGL proprio e no fim chama
# eglTerminate, que derruba o contexto do jogo (o app fechava sozinho ao abrir)
grep -q '^LOCAL_CFLAGS += -DNOEGL' app/jni/gl4es/Android.mk || \
    sed -i.bak 's|^LOCAL_CFLAGS += -DNO_INIT_CONSTRUCTOR$|LOCAL_CFLAGS += -DNO_INIT_CONSTRUCTOR\nLOCAL_CFLAGS += -DNOEGL|' app/jni/gl4es/Android.mk
rm -f app/jni/gl4es/Android.mk.bak
grep -q '^LOCAL_CFLAGS += -DNOEGL' app/jni/gl4es/Android.mk || { echo "ERRO: nao consegui ligar NOEGL no gl4es"; exit 1; }

# classes Java do SDL (precisam ser da MESMA versao do SDL nativo)
rm -rf app/src/main/java/org/libsdl
mkdir -p app/src/main/java/org/libsdl
cp -r app/jni/SDL/android-project/app/src/main/java/org/libsdl/app app/src/main/java/org/libsdl/

echo "pronto. Agora: ./gradlew assembleRelease   (ou abra a pasta no Android Studio)"
