# Floresta 0.23.2 — arquitetura de carregamento (o que existe de fato)

## Implementado
**Streaming assíncrono da malha distante (clipmap de 8 anéis + LOD adaptativo + faixas de estrada)**
- `FarCtx` = contexto imutável (origem gOx/gOz, nível do mar gYoff, caverna, cópia da grade de alturas da janela ~160 KB). Acessores `cOx()/cOz()/cYoff()/cWin()/cHeightAt()` substituem os globais nas funções distantes (`farProc`, `terrainH`, `farColor`, `farVar`, `farSurfaceH`, `buildRoadRibbons`, LOD); saída em `OUT()` (buffers da tarefa). Na thread principal os acessores caem nos globais (caminho antigo preservado).
- `FarAsync`: UMA thread persistente (criada na 1ª vez, nunca recriada), 1 vaga de tarefa (a mais recente vence), `jobGen` + flag de cancelamento cooperativo (`tAbort`, checada por linha/célula), `std::try_to_lock` no polling (a thread principal nunca bloqueia). Sem GL na thread auxiliar; a thread principal só move os vetores prontos (`farAsyncPoll`) e o desenho/upload segue no contexto GL principal.
- `phaseStep` fase 3 só dispara a tarefa; as demais fases seguem na thread principal enquanto o trabalhador gera; o mundo novo só é confirmado (`commitStage`) quando a malha chega. `stageCancel`/`generateWorld` cancelam; o destrutor encerra a thread.
- Orçamento por quadro (`stageSlice`): adaptativo 3–10 ms (mín. 6 ms com carga urgente), relógio checado dentro de `generateTerrain` (1 linha/passo), fim do terreno (blur/ecologia/malha d'água em 3 passos), `buildHeightGrids`, e (caminho síncrono) `farGridStep` por linha/célula.
- Comparação com o sistema antigo: `FL_NOASYNC=1` (malha na thread principal, incremental); `FL_FARCMP=1` constrói também a versão síncrona e compara byte a byte; `FL_LODDBG`, `FL_PHASELOG`.

## NÃO implementado nesta versão (pedido no prompt, fora do que coube com segurança)
- **Chunks de 32 × 32 m** com reaproveitamento entre janelas, cache LRU, estados UNLOADED…CACHED, orçamento de memória: o terreno próximo, árvores, grama, colisão, lightmap, sombras e água ainda são gerados para a janela inteira (400 × 400 m) e reconstruídos ao recentrar; não há reaproveitamento entre janelas.
- **Geometry clipmaps toroidais** com atualização incremental de linhas/colunas e buffers persistentes: os anéis continuam sendo reconstruídos por inteiro (agora fora da thread principal) a cada nova janela, ancorados à origem da janela.
- Geração assíncrona de terreno próximo, vegetação, colisão; fila de prioridades 1–6; pré-carregamento preditivo; pool com mais de uma thread; uploads de geometria distribuídos entre quadros.
- Geomorphing temporal.
Motivo: o terreno próximo e a vegetação dependem de dezenas de globais mutáveis trocados por `WorldSet::swapAll()`; separá-los em chunks é uma reforma maior, que exige testes extensos que não foram possíveis aqui.
