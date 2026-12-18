# Floresta MVP 0.23.2 para Android

Port do Floresta MVP (C++17 + SDL2 + OpenGL 2.1) para celulares e tablets Android 5.0 ou mais novo.
O jogo é o mesmo: o código fica em `../floresta-mvp-0.23.2/` (raiz do repositório) e ainda gera o `.deb` com `./build-deb.sh`.

## Como gerar o APK

### Opção 1: GitHub Actions (nada para instalar)
1. Crie um repositório no GitHub e envie esta pasta inteira (com `git push`, para manter a pasta `.github/`).
2. Abra a aba **Actions**. A execução **APK Android** começa sozinha a cada push; também dá para rodar pelo botão **Run workflow**.
3. Quando terminar (uns 10 a 20 minutos), baixe **floresta-mvp-apk** em **Artifacts**. Dentro do zip está o arquivo `floresta-mvp_0.23.2_android.apk`.
4. No celular, abra o APK e permita "instalar apps desconhecidos" quando o Android perguntar.

### Opção 2: no seu PC (Linux, Windows ou Mac)
    ./preparar.sh               # baixa o SDL2 2.30.12 e o gl4es nas versões testadas (precisa de git; no Windows, use o Git Bash)
    ./gradlew assembleRelease   # precisa do Android SDK 34 e do NDK 27.2.12479018 (o Android Studio instala os dois)
O APK fica em `app/build/outputs/apk/release/app-release.apk`.
Se for usar o Android Studio: rode o `preparar.sh` primeiro e depois abra a pasta. Na aba Build Variants, escolha **release**,
porque o modo debug compila o C++ sem otimização e o jogo fica lento.

O APK release já vem assinado com a chave de debug, então instala direto no celular. Para publicar na Play Store, crie
uma chave sua (`keytool`) e troque `signingConfig` em `app/build.gradle`.

## Controles de toque
| Onde | O que faz |
|---|---|
| Metade esquerda | Joystick para andar. Arrastar além do anel faz correr (equivale a SHIFT) |
| Metade direita | Arrastar o dedo para olhar em volta |
| PULAR / USAR / FALAR / SOCO | ESPAÇO / E / F / clique esquerdo |
| AGACHAR | Liga e desliga (equivale a segurar CTRL) |
| TOCHA ↔ MÃO | Aparece quando você tem uma tocha (teclas 2 e 1) |
| MENU MAPA INV CAM HORA QUAL | ESC, M, I, V, T, Q |
| RES | Resolução da cena 3D: 50, 60, 70, 85 ou 100% (fica salva; tecla F2) |
| Nos menus | Tocar equivale a clicar; arrastar equivale a arrastar com o mouse (inventário) |
| VOLTAR (ou o botão Voltar do Android) | ESC |
| Mapa | Arrastar move o mapa, um toque curto faz a viagem rápida, + e − dão zoom |
| Inventário | GIRAR equivale à tecla R |
| Nova partida | `<` e `>` mudam a semente |

Com um teclado e um mouse ligados no celular (USB ou Bluetooth), os controles do PC continuam funcionando.

## O que mudou no código (`floresta-mvp-0.23.2/`)
- `android_port.h` (novo): no Android, cria um contexto OpenGL ES 2.0 e liga o **gl4es** (MIT), que traduz para o GLES as chamadas
  de OpenGL 2.1 do jogo (glBegin/glEnd, display lists, luz e névoa fixas, shaders GLSL 1.20). Também trata o botão Voltar e a orientação.
- `touch.h` (novo): joystick e botões. Transforma os dedos em eventos de tecla e de mouse do SDL, então a lógica do jogo não mudou.
  O teste fica em `touchtest.cpp`: `g++ -std=c++17 touchtest.cpp $(sdl2-config --cflags --libs) && SDL_VIDEODRIVER=dummy ./a.out`.
- `main.cpp`: contexto GL por `flGLAttributes()`, init do gl4es, toque no laço de eventos, joystick analógico (só a diagonal é normalizada),
  mapa arrastável com o dedo, rosto do HUD no alto quando há toque, e o save (`delta.bin`) na pasta interna do app.
- No desktop o comportamento continua igual: os blocos novos só são compilados no Android ou com `-DFLORESTA_TOUCH`
  (`--touch` liga os botões numa tela sensível ao toque do PC).

## Se o jogo fechar sozinho
Abra o app de novo: em vez do jogo aparece um relatório com o log do Android (só as linhas deste app,
incluindo até onde a inicialização chegou). Toque em **Copiar** ou **Compartilhar** e mande para quem está ajudando.

## Desempenho
No celular a cena 3D é desenhada numa textura em resolução reduzida e esticada para a tela. HUD e menus ficam
em resolução cheia. O padrão deixa o lado menor da cena perto de 720 px. O botão RES troca isso, e o FPS aparece no alto da tela.
A luz volumétrica e as sombras de contato (nível Alto) leem a profundidade direto dessa textura. Antes, a cópia da
profundidade virava leitura pela CPU no gl4es, e era isso que travava o Alto.

## Limitações conhecidas
- Esta versão foi feita sem um aparelho para testar. Os controles de toque passaram em testes automatizados, mas o desempenho e
  a compatibilidade dos shaders traduzidos pelo gl4es dependem da GPU do celular. Se os shaders falharem, o jogo já cai sozinho
  para o nível Baixo (pipeline fixo). O botão QUAL troca a qualidade na hora.
- Telas muito grandes (2400x1080 ou mais) pesam mais. Se ficar lento, use QUAL.
- O `textures.wad` opcional não é lido no Android (não há pasta do jogo acessível). As texturas embutidas são usadas normalmente.

## Licenças
Jogo: MIT (`floresta-mvp-0.23.2/LICENSE`). Fonte Inter: OFL (`floresta-mvp-0.23.2/LICENSE-Inter.txt`). SDL2: zlib. gl4es: MIT.
