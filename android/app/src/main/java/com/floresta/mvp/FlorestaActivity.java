// SPDX-License-Identifier: MIT (veja floresta-mvp-0.23.2/LICENSE)
package com.floresta.mvp;

import android.os.Bundle;

import org.libsdl.app.SDLActivity;

import java.io.File;

// A Activity do jogo: o SDL faz tudo (janela, toque, som). Carrega libSDL2.so e libmain.so (jogo + gl4es).
// rodando.flag existe enquanto o jogo esta na tela: se o app cair, a StartActivity encontra o arquivo na proxima vez
// e mostra o relatorio do log.
public class FlorestaActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }

    private void flag(boolean on) {
        File f = new File(getFilesDir(), StartActivity.FLAG);
        try {
            if (on) f.createNewFile(); else f.delete();
        } catch (Exception ignored) {
        }
    }

    @Override
    protected void onCreate(Bundle b) {
        flag(true);
        super.onCreate(b);
    }

    @Override
    protected void onResume() {
        flag(true);
        super.onResume();
    }

    @Override
    protected void onPause() {
        flag(false);
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        flag(false);
        super.onDestroy();
    }
}
