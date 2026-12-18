# Floresta 0.23.1 — streaming, estradas distantes e cores (relatório de testes)

Ambiente: renderização por SOFTWARE (Mesa llvmpipe), compilação -O1, 2 núcleos compartilhados com o Xvfb e, às vezes, outra instância.
NÃO representa um Celeron com iGPU: use só para comparar antes x depois na mesma máquina. FPS/p95/p99/RAM reais NÃO foram medidos.

Cena: Pântano/Brejo (X 2177200, Z 352500), qualidade Média, voo/caminhada contínua (FL_WALK) cruzando 5–6 trocas de janela.

| Métrica (log "Janela trocada") | 0.23.1 base (antes) | 0.23.1 atualizada |
|---|---|---|
| Pior fatia de uma troca (stageSlice) | 245–515 ms (típico 365–392) | 10–24 ms |
| Maior fase isolada (fase 3, montanhas) | 515 ms | ~10 ms |
| Construção total da janela (em fatias) | 1,0–3,2 s | 0,4–0,65 s |
| Triângulos da malha distante | 94 544 | 77 144–83 216 (varia com a janela) |
| Troca (swap) | 0,8–8,8 ms (1ª: 319 ms) | 0,7–4,9 ms (1ª: 130–590 ms, ruído de software/Xvfb) |

Observação: o relatório da auditoria dava 200 ms (LOD) x 19 ms (FL_NOLOD) em máquina diferente; aqui o "antes" já saiu 515 ms.
Orçamento: stageSlice(4 ms); a malha distante, a geração do terreno, a malha d'água e os grids de altura checam o relógio por linha/célula/passo.

## Atualização (b): carga e terreno distante
Pântano (X 2177200, Z 352500), Média, software -O1, 5–6 trocas de janela:
- Malha distante: ~77 k → ~92 k triângulos; construção por janela 0,43–0,79 s (era 0,4–0,65 s); pior fatia 11–23 ms (com o orçamento adaptativo; em software o quadro já é lento, então o orçamento fica em ~3–6 ms — o ganho de velocidade em máquina com folga NÃO foi medido).
- Capturas "antes/depois" do terreno distante: câmeras não idênticas na linha da savana (antes yaw 90°, depois 0°).
