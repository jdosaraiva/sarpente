# S@rpente

Jogo da cobrinha homebrew para Nintendo Wii, de 1 a 4 jogadores revezando a vez.
É a prova de conceito do S@rnentos. A especificação está em [ESPECIFICACAO.md](ESPECIFICACAO.md).

O código fica no PC. A compilação roda na VPS (`ssh devsaraiva`), em um container
`devkitpro/devkitppc` que só existe durante a compilação. O teste é feito no Dolphin, no PC.

## Compilar

No Git Bash ou no PowerShell, na pasta do projeto:

```
bash compilar.sh
```

O script:

1. envia o `Makefile` e `source/` para `/docker/jogo-wii/sarpente/` na VPS;
2. compila com `docker run --rm --cpus 1 --memory 1g --network none devkitpro/devkitppc:20250527 make`,
   montando a GRRLIB de `/docker/jogo-wii/grrlib/instalado-2025/` (só leitura);
3. traz `sarpente.dol` e `sarpente.elf` para `build/`.

Ele usa o `ssh` e o `scp` do OpenSSH do Windows, que leem a chave do ssh-agent do Windows.
O `ssh` do Git Bash não enxerga esse agente. Se a chave não estiver carregada, o script para
(`BatchMode`) em vez de pedir a senha.

**A imagem é fixa: `devkitpro/devkitppc:20250527`** (gcc 15.1, libogc 2.11.0). Não troque
por `latest` sem testar no Wii de verdade: com a de nov/2026 (gcc 16, libogc 3.2.1) o jogo
funcionava no Dolphin, mas no console quebrava na abertura, cada versão num lugar diferente.
Os testes das regras (`testar.sh`) continuam na `latest`, porque só ela tem o gcc do PC.

A GRRLIB (v4.6.1) foi compilada uma vez na VPS com essa imagem, porque não vem nela, e tem
uma mudança: `GRRLIB_ExitTTF` não chama `FT_Done_FreeType`, que salta para o endereço 0 no
Wii com a FreeType dessa imagem (o jogo não usa TTF). Para refazer:

```
ssh devsaraiva
cd /docker/jogo-wii/grrlib && git clone --depth 1 --branch v4.6.1 https://github.com/GRRLIB/GRRLIB.git src-2025
# em src-2025/GRRLIB/GRRLIB/GRRLIB_ttf.c, deixe GRRLIB_ExitTTF vazia
mkdir -p instalado-2025/lib instalado-2025/include/grrlib
docker run --rm --cpus 1 --memory 1g --network none -v /docker/jogo-wii/grrlib:/g -w /g/src-2025/GRRLIB \
  devkitpro/devkitppc:20250527 bash -c "make && make install DESTDIR=/g/instalado-2025"
```

O mesmo comando monta `build/apps/sarpente/`, a pasta do Homebrew Channel, com `boot.dol`,
`meta.xml` (nome, descrição e controles) e `icon.png` (128 x 48). Os dois últimos vêm de `hbc/`.
O ícone usa a fonte do jogo e é gerado por `python hbc/gerar_icone.py`.

## Jogar no Wii

1. Faça antes uma cópia do cartão SD inteiro numa pasta do PC.
2. No cartão, copie a pasta `build/apps/sarpente/` para dentro de `apps/`, ao lado das que já
   existem. Não apague nem substitua nada.
3. Ponha o cartão no Wii e abra o Homebrew Channel: o S@rpente aparece na lista, com ícone e descrição.

Para atualizar o jogo, rode `compilar.sh` de novo e troque só a pasta `apps/sarpente/` no cartão.

## Testar as regras

```
bash testar.sh
```

O script roda `tests/testes.c` com o gcc comum que vem na imagem, na VPS, porque o PC não tem
compilador C. A compilação usa `-Wall -Wextra -Werror` e os sanitizadores de endereço e de
comportamento indefinido. Com um gcc no PC, também dá para rodar `make -C tests`.

Os testes cobrem:

- comando para o sentido oposto ignorado, também com duas direções na fila;
- comida nunca em cima da cobra, também com o campo quase cheio;
- velocidade subindo 0,5 a cada 5 comidas, até 12;
- cabeça no bloco que a cauda deixa: não é colisão, exceto se a cobra cresce no passo;
- vez em ordem com 2, 3 e 4 jogadores, pulando quem saiu;
- pontos e vidas separados por jogador;
- ranking com empate em pontos e com empate total;
- campo cheio: 1.000 pontos e fim da participação;
- efeitos sonoros: tamanho múltiplo de 32 bytes, sem estourar, começando e terminando em silêncio;
- música: andamento de 120 a 240 bpm conforme a velocidade, o dobro de notas no dobro do
  andamento, as mesmas notas avançando quadro a quadro ou de uma vez.

## Testar no Dolphin

1. Abra `build\sarpente.dol` em *Abrir*, ou rode `C:\dolphin-x64\Dolphin.exe -e build\sarpente.dol`.
2. Em *Controllers*, deixe o Wii Remote 1 como *Emulated Wii Remote*. Em *Configure*, marque
   **Sideways Wii Remote**. O jogo considera o Wiimote deitado; sem essa opção, as setas saem
   giradas 90°.
3. Opcional: em *Gráficos*, escolha *Aspect Ratio* **Force 4:3**. Com a TV emulada em 16:9,
   a imagem de 640 x 480 sai esticada para os lados.
4. A janela do jogo precisa estar em foco para receber as teclas.

Teclas padrão do Wiimote emulado no Dolphin:

| Wiimote | Teclado |
| --- | --- |
| Direcional | setas |
| 2 | `2` |
| 1 | `1` |
| + | `E` |
| HOME | `Enter` |

Num Wii de verdade, HOME volta para o Homebrew Channel. No Dolphin, ele encerra a emulação.

## Controles (Wiimote deitado)

| Botão | Ação |
| --- | --- |
| Direcional | guiar a cobra e navegar nos menus |
| 2 | confirmar, começar, nova vida |
| 1 | voltar nos menus (na pausa, volta ao jogo) |
| + | pausar e continuar |
| HOME | sair do jogo |

Cada jogador usa o Wiimote do seu número. Se o dele não estiver conectado, vale o primeiro
Wiimote conectado, para todos passarem o mesmo controle de mão em mão. Nos menus, vale qualquer Wiimote.

## Telas

- **Título:** escolha de 1 a 4 jogadores com o direcional; o 2 começa.
- **Troca de jogador** (2 ou mais jogadores): quem joga agora, com cor, pontos e vidas. O 2
  confirma e a cobra sai andando.
- **Jogo:** campo 20 x 20 à esquerda e painel à direita, com jogador, vidas, pontos, tamanho e os
  pontos dos outros. No começo e a cada nova vida do mesmo jogador, a cobra espera o 2. Uma
  batida deixa a cobra piscando por 1,2 segundo.
- **Pausa:** Continuar ou Sair para o título.
- **Resultado** (1 jogador) ou **Classificação** (2 a 4 jogadores): Nova partida ou Título.

## Som

Efeitos curtos, gerados no código e sem arquivos de áudio: comer, bater, campo cheio,
troca de jogador, fim de jogo, mover e confirmar nos menus, pausar.

Durante o jogo toca uma musiquinha original em loop (melodia e baixo, 32 colcheias), que
acelera junto com a cobra: 120 bpm a 6 blocos/s, até 240 a 12. Ela para na pausa e na batida e
recomeça a cada nova vida.

Os volumes e o pico das ondas ficam em `config.h` (`SOM_VOLUME`, `MUSICA_VOLUME`,
`SOM_AMPLITUDE`, `MUSICA_BPM`). As notas dos efeitos ficam em `source/efeitos.c`; a partitura,
em `source/musica.c`.

## Organização do código

| Arquivo | O que faz | Usa o Wii? |
| --- | --- | --- |
| `source/config.h` | todos os números ajustáveis: campo, velocidade, pontos, vidas, tempos, cores | não |
| `source/jogo.c/.h` | regras da cobra: andar, fila de direções, comida, colisão, velocidade | não |
| `source/partida.c/.h` | jogadores, vidas, pontos, maior tamanho, troca de vez, ranking | não |
| `source/fonte.c/.h` | fonte bitmap própria: ASCII, `@`, acentos do português, º e ª | não |
| `source/efeitos.c/.h` | efeitos e instrumentos: notas viram amostras de 16 bits | não |
| `source/musica.c/.h` | partitura e sequenciador: quando tocar cada nota, em qualquer andamento | não |
| `source/som.c/.h` | toca efeitos e notas com a `aesnd` da libogc | sim |
| `source/tela.c/.h` | vídeo e texto com GRRLIB | sim |
| `source/controle.c/.h` | Wiimotes deitados, com o primeiro conectado como reserva | sim |
| `source/main.c` | fluxo das telas | sim |
| `tests/` | testes das regras | não |

Para reaproveitar no S@rnentos: `Makefile`, `compilar.sh`, `testar.sh`, `tela`, `fonte`,
`controle`, `som`, `efeitos` (trocando as notas) e `partida` não sabem nada da cobra. A ligação com a cobra fica só em
`jogo_aplicar_passo` (`jogo.c`) e em `main.c`.

## Decisões técnicas

- **GRRLIB em vez de SDL2:** a primeira versão usava o SDL2 que vem na imagem (`wii-sdl2`).
  Funcionava no Dolphin, mas no Wii de verdade travava dentro de `SDL_Init` (tela preta; o
  diário de diagnóstico parou ali). A GRRLIB desenha direto com o GX do Wii e é a biblioteca
  mais usada em homebrew.
- **Abertura em passos, antes da GRRLIB** (`diario_tela` e `diario_testar_video`, chamados no
  `main`): vídeo, cartão SD, Wiimotes, som, discos e chip gráfico (GX), com uma espera de
  5 segundos antes da `GRRLIB_Init`. É a sequência do diagnóstico que funcionou no Wii; ainda
  não se sabe quais passos são necessários. O diário grava os passos e as trocas de tela em
  `sd:/apps/sarpente/log.txt` (mude `DIARIO_NA_TELA` para 1 em `diario.h` para vê-los na TV).
- **Margem de 20 px em volta do campo:** as TVs cortam as bordas da imagem (overscan), e a
  moldura de cima sumia no Wii. Os blocos têm 22 px.
- **`<ahb_access/>` no `meta.xml`:** estava na versão que funcionou e foi mantido.
- **Fonte própria:** a imagem não traz nenhuma fonte TTF. Os glifos ficam em `fonte.c` e viram
  uma textura na inicialização.
- **Wiimotes lidos direto pela libogc** (`WPAD_Init` e `WPAD_ScanPads`).
- **Relógio pela libogc** (`gettime`), sem depender da biblioteca gráfica.
- **Movimento por tempo:** o tempo de cada quadro se acumula, e a cobra anda um bloco a cada
  `10000 / velocidade` ms. Um quadro conta no máximo 100 ms.
- **Campo cheio:** a última comida vale os 10 pontos normais, e o bônus de 1.000 vem por cima.
- **Buffers alinhados em 32 bytes** (`memalign`): o da fonte e os do som. Os do som também
  saem do cache (`DCFlushRange`) antes de tocar, porque o DSP lê direto da memória. A textura da fonte sai do cache com `GRRLIB_FlushTex`.
- **Som pela `aesnd` da libogc**, não pelo SDL2_mixer: 4 vozes em rodízio para os efeitos e
  uma voz para cada instrumento da música. Cada som é gerado uma vez, na inicialização.
- **Música por notas agendadas:** cada instrumento é gravado numa nota só, e as outras notas
  tocam a gravação mais rápido ou mais devagar. A cada quadro, o sequenciador entrega as notas
  do quadro seguinte com o atraso em milissegundos, que a `aesnd` respeita. Assim o andamento
  muda sem mudar o tom.

## Fora desta versão

Recorde salvo no SD, obstáculos, fases e comida especial, conforme a especificação.