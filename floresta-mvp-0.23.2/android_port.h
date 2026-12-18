// SPDX-License-Identifier: MIT (veja LICENSE)
// android_port.h - v0.22.5-android: o que muda quando o jogo roda no Android.
//  * O celular so tem OpenGL ES; o jogo usa OpenGL 2.1 (glBegin/glEnd, display lists, luz e nevoa fixas).
//    A biblioteca gl4es (MIT, github.com/ptitSeb/gl4es) traduz uma coisa na outra. Ela e ligada estaticamente
//    e precisa ser inicializada logo depois de criar o contexto (flAndroidInitGL).
//  * As funcoes de GL 2.0 que o jogo busca por nome (shaders etc.) tem de vir do gl4es, nao do driver GLES:
//    por isso SDL_GL_GetProcAddress vira gl4es_GetProcAddress daqui para frente.
// No desktop este arquivo nao faz nada.
#pragma once

#if defined(__ANDROID__) && !defined(FLORESTA_TOUCH)
#define FLORESTA_TOUCH 1          // controles de toque (touch.h)
#endif

#ifdef FLORESTA_GL4ES
#include <gl4esinit.h>
#include <cstdlib>
inline void flAndroidInitGL() {
    // Opcoes do gl4es (lidas no initialize_gl4es). Um valor ja definido no ambiente vale mais (setenv sem sobrescrever).
    setenv("LIBGL_NOBANNER", "1", 0);
    setenv("LIBGL_NOERROR", "1", 0);    // nao rastreia glGetError a cada chamada (o jogo nao depende dele)
    setenv("LIBGL_FASTMATH", "1", 0);   // contas mais rapidas na conversao dos shaders
    set_getprocaddress(reinterpret_cast<void* (*)(const char*)>(SDL_GL_GetProcAddress));
    initialize_gl4es();
}
#define SDL_GL_GetProcAddress gl4es_GetProcAddress
#else
inline void flAndroidInitGL() {}
#endif

// Contexto de video: no Android pede OpenGL ES 2.0 (o gl4es emula o GL 2.1 em cima dele).
inline void flGLAttributes() {
#ifdef __ANDROID__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
}

// ------------------------------------------------------------------ diagnostico (v0.22.5-android)
// No Android o stdout/stderr some; aqui eles viram linhas do logcat (tag "Floresta"), e flStage marca ate onde a
// inicializacao chegou. A tela de relatorio do app (StartActivity.java) le essas linhas depois de uma queda.
#ifdef __ANDROID__
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <string>
inline void flStage(const char* s) { __android_log_print(ANDROID_LOG_INFO, "Floresta", "[etapa] %s", s); }
inline void flRedirectStdio() {
    static int pfd[2] = {-1, -1};
    if (pfd[0] >= 0 || pipe(pfd) != 0) return;
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    dup2(pfd[1], 1);
    dup2(pfd[1], 2);
    pthread_t t;
    if (pthread_create(&t, nullptr, [](void*) -> void* {
            char buf[512]; std::string line; ssize_t n;
            while ((n = read(pfd[0], buf, sizeof buf)) > 0)
                for (ssize_t i = 0; i < n; ++i) {
                    if (buf[i] == '\n') { __android_log_write(ANDROID_LOG_INFO, "Floresta", line.c_str()); line.clear(); }
                    else line += buf[i];
                }
            return nullptr;
        }, nullptr) == 0) pthread_detach(t);
}
// Erro que impede o jogo de abrir: mostra uma janela com a mensagem antes de fechar (senao o app so "some").
inline void flFatal(const char* what) {
    std::string m = std::string(what) + " falhou:\n" + SDL_GetError();
    __android_log_print(ANDROID_LOG_ERROR, "Floresta", "%s", m.c_str());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Floresta MVP", m.c_str(), nullptr);
}
#else
inline void flStage(const char*) {}
inline void flRedirectStdio() {}
inline void flFatal(const char*) {}
#endif

// Dicas do SDL que precisam vir ANTES do SDL_Init.
inline void flAndroidHints() {
#ifdef FLORESTA_TOUCH
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");   // o toque vira mouse so onde touch.h decidir (menus)
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
#endif
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");   // VOLTAR do Android = ESC
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
}
