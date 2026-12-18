// SPDX-License-Identifier: MIT (veja floresta-mvp-0.23.2/LICENSE)
package com.floresta.mvp;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.BufferedReader;
import java.io.File;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.List;

// Porta de entrada do app. Se o jogo fechou sozinho da ultima vez (ficou o arquivo rodando.flag), mostra o
// relatorio do log do Android (so as linhas deste app) com botoes para copiar ou compartilhar. Se nao, abre o jogo direto.
public class StartActivity extends Activity {
    static final String FLAG = "rodando.flag";
    private String report = "";

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        File flag = new File(getFilesDir(), FLAG);
        if (!flag.exists()) { openGame(); return; }
        flag.delete();
        showReport();
    }

    private void openGame() {
        startActivity(new Intent(this, FlorestaActivity.class));
        finish();
    }

    private static String readLog() {
        StringBuilder sb = new StringBuilder();
        sb.append("Aparelho: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
          .append(" | Android ").append(Build.VERSION.RELEASE).append(" (API ").append(Build.VERSION.SDK_INT).append(")")
          .append(" | ").append(Build.SUPPORTED_ABIS.length > 0 ? Build.SUPPORTED_ABIS[0] : "?").append('\n');
        List<String> lines = new ArrayList<>();
        try {
            Process p = Runtime.getRuntime().exec(new String[] { "logcat", "-d", "-v", "time", "-t", "4000" });
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            String l;
            while ((l = r.readLine()) != null) {
                // fora o barulho do proprio Android; fica o que interessa para achar a queda
                if (l.contains("Floresta") || l.contains("SDL") || l.contains("LIBGL") || l.contains("libc")
                        || l.contains("DEBUG") || l.contains("AndroidRuntime") || l.contains("linker")
                        || l.contains("FATAL") || l.contains("Fatal") || l.startsWith("F/") || l.startsWith("E/"))
                    lines.add(l);
            }
            r.close();
        } catch (Exception e) {
            sb.append("nao consegui ler o log: ").append(e).append('\n');
        }
        int from = Math.max(0, lines.size() - 300);
        for (int i = from; i < lines.size(); i++) sb.append(lines.get(i)).append('\n');
        if (lines.isEmpty()) sb.append("(o log veio vazio)\n");
        return sb.toString();
    }

    private Button button(String text, View.OnClickListener l) {
        Button bt = new Button(this);
        bt.setText(text);
        bt.setOnClickListener(l);
        bt.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        return bt;
    }

    private void showReport() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.rgb(14, 30, 22));
        root.setPadding(24, 24, 24, 24);

        TextView title = new TextView(this);
        title.setText("O Floresta MVP fechou sozinho da ultima vez.\nToque em COPIAR (ou COMPARTILHAR) e mande o relatorio para quem esta ajudando a consertar.");
        title.setTextColor(Color.WHITE);
        title.setTextSize(16f);
        root.addView(title);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.addView(button("Copiar", v -> {
            ClipboardManager cm = (ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
            cm.setPrimaryClip(ClipData.newPlainText("Relatorio Floresta MVP", report));
            Toast.makeText(this, "Relatorio copiado", Toast.LENGTH_SHORT).show();
        }));
        row.addView(button("Compartilhar", v -> {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType("text/plain");
            i.putExtra(Intent.EXTRA_SUBJECT, "Relatorio Floresta MVP");
            i.putExtra(Intent.EXTRA_TEXT, report);
            startActivity(Intent.createChooser(i, "Enviar relatorio"));
        }));
        row.addView(button("Abrir o jogo", v -> openGame()));
        root.addView(row);

        final TextView log = new TextView(this);
        log.setText("lendo o log...");
        log.setTextColor(Color.rgb(210, 230, 210));
        log.setTypeface(Typeface.MONOSPACE);
        log.setTextSize(10f);
        log.setTextIsSelectable(true);
        ScrollView sv = new ScrollView(this);
        sv.addView(log);
        sv.setLayoutParams(new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        root.addView(sv);
        setContentView(root);

        new Thread(() -> {
            final String r = readLog();
            runOnUiThread(() -> { report = r; log.setText(r); });
        }).start();
    }
}
