# Relatório de testes — Floresta 0.23.2 (somente o que foi medido)

Ambiente: renderização por SOFTWARE (Mesa llvmpipe), -O1, 2 núcleos (a própria rasterização e o Xvfb competem com o trabalhador assíncrono). NÃO é um Celeron com iGPU.
Cena: Pântano de Cororia (X 2177200, Z 352500), qualidade Média, caminhada contínua cruzando 6 trocas de janela, mesma semente/rota/horário/resolução. Execuções sequenciais (uma de cada vez).

| | 0.23.2 sem async (`FL_NOASYNC=1`, = 0.23.1 b) | 0.23.2 async |
|---|---|---|
| Construção de uma janela (tempo corrido) | 417–739 ms | 276–466 ms |
| Pior fatia na thread principal por troca | 10,8–13,7 ms | 10,8–22,5 ms (maior ruído: 2 núcleos compartilhados) |
| Fase 3 (malha distante) na thread principal | até 13,7 ms | ~0 (só dispara a tarefa) |
| Maior fase isolada (restante) | terreno 24,4 ms | terreno 24,2 ms |
| Tempo da malha distante na thread auxiliar | — | ~430 ms (-O1, em paralelo) |
| Triângulos da malha distante | 92–109 mil | idêntico |
| Correção | — | `FL_FARCMP`: 100 % das malhas assíncronas (vértices, normais, cores, índices, estradas) IDÊNTICAS à versão síncrona (≈25 trocas, incl. voo rápido FL_WALK=300 e savana com estradas) |
| Estabilidade | — | caminhada normal e voo rápido: sem travamentos/crashes, encerramento limpo |

NÃO medidos: FPS médio, 1 % low, p95/p99 do quadro, RAM, CPU, tempo de carga inicial real, chamadas de desenho, desempenho em Celeron, teletransporte, cavernas, corrida/diagonal/rotação de câmera.
O ganho real num Celeron de 2 núcleos depende de a thread auxiliar encontrar um núcleo livre; em hardware com 1 núcleo útil o benefício será menor.
