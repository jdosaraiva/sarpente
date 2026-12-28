/* Todos os números ajustáveis do S@rpente. */
#ifndef CONFIG_H
#define CONFIG_H

/* Tela */
#define TELA_LARGURA      640
#define TELA_ALTURA       480

/* Texto: cada caractere ocupa 6 x 10 pontos da fonte, multiplicados pela escala. */
#define TEXTO_ESCALA       2
#define TITULO_ESCALA      6

/* Campo */
#define CAMPO_L           20       /* blocos */
#define CAMPO_A           20
#define BLOCO_PX          22       /* 20 x 22 = 440 pixels */
/* Margem em volta do campo: as TVs cortam as bordas da imagem (overscan),
   e com o campo encostado na borda a moldura de cima sumia no Wii. */
#define CAMPO_MARGEM      20
#define CAMPO_X           CAMPO_MARGEM
#define CAMPO_Y           CAMPO_MARGEM

/* Cobra */
#define COBRA_INICIAL      3       /* blocos */
#define FILA_DIRECOES      2       /* comandos guardados para curvas rápidas */

/* Velocidade, em décimos de bloco por segundo (60 = 6,0 blocos/s) */
#define VEL_INICIAL       60
#define VEL_PASSO          5       /* +0,5 ... */
#define VEL_COMIDAS        5       /* ... a cada 5 comidas */
#define VEL_MAXIMA       120

/* Pontos e vidas */
#define PONTOS_COMIDA     10
#define PONTOS_CAMPO_CHEIO 1000
#define VIDAS_INICIAIS     3
#define MAX_JOGADORES      4

/* Painel lateral */
#define PAINEL_X          (CAMPO_X + CAMPO_L * BLOCO_PX + CAMPO_MARGEM)   /* 480 */
#define PAINEL_L          (TELA_LARGURA - PAINEL_X)     /* 160 */

/* Tempos, em milissegundos */
#define BATIDA_MS        1200      /* cobra parada mostrando a batida */
#define PASSO_MAX_MS      100      /* teto do tempo de um quadro (evita saltos) */

/* Som */
#define SOM_TAXA        32000      /* amostras por segundo */
#define SOM_AMPLITUDE    9000      /* pico das ondas (máximo 32767) */
#define SOM_VOLUME        200      /* volume das vozes do Wii, 0 a 255 */
#define SOM_VOZES           4      /* efeitos que podem tocar ao mesmo tempo */

/* Música: andamento proporcional à velocidade da cobra */
#define MUSICA_BPM        120      /* batidas por minuto na velocidade inicial */
#define MUSICA_VOLUME     110      /* abaixo dos efeitos, 0 a 255 */

/* Cores (0xRRGGBB) */
#define COR_FUNDO         0x101820
#define COR_TEXTO         0xF0F0F0
#define COR_TEXTO_FRACO   0x8090A0
#define COR_DESTAQUE      0x50D060
#define COR_CAMPO         0x182430
#define COR_GRADE         0x1C2A38
#define COR_PAREDE        0x607080
#define COR_PAINEL        0x0C1218
#define COR_CAIXA         0x0A0F14
#define COR_COMIDA        0xFF8C1A
#define COR_BATIDA        0xFFFFFF

/* Cores das cobras: verde, azul, amarela, vermelha */
#define COR_JOGADOR_1     0x40C040
#define COR_JOGADOR_2     0x4080FF
#define COR_JOGADOR_3     0xF0D020
#define COR_JOGADOR_4     0xE04040

#endif
