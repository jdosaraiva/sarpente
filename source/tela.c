/* Vídeo e texto com GRRLIB (sobre o GX do Wii). A fonte vira um atlas
 * (textura) na inicialização; cada caractere é um pedaço do atlas desenhado
 * com a cor do texto. */
#include "tela.h"
#include "fonte.h"
#include "config.h"
#include "diario.h"

#include <grrlib.h>
#include <ogc/lwp_watchdog.h>

#define ATLAS_COLUNAS  16
#define ATLAS_LINHAS   (FONTE_GLIFOS / ATLAS_COLUNAS)
#define ATLAS_L        (ATLAS_COLUNAS * FONTE_CEL_L)   /* 96: múltiplo de 4, como o GX pede */
#define ATLAS_A        (ATLAS_LINHAS * FONTE_CEL_A)    /* 80 */

static GRRLIB_texImg *atlas;
static u64            inicio;

/* As cores do jogo são 0xRRGGBB; a GRRLIB usa 0xRRGGBBAA. */
static u32 rgba(uint32_t cor)
{
    return (cor << 8) | 0xFF;
}

/* A GRRLIB zera a fila de comandos do chip gráfico e não tira esses zeros do
 * cache. No Wii eles podem ir para a memória depois, por cima de comandos ainda
 * não lidos, e o chip para. O Makefile desvia a GX_Init para cá. */
GXFifoObj *__real_GX_Init(void *fila, u32 tamanho);
GXFifoObj *__wrap_GX_Init(void *fila, u32 tamanho);
GXFifoObj *__wrap_GX_Init(void *fila, u32 tamanho)
{
    DCFlushRange(fila, tamanho);
    return __real_GX_Init(fila, tamanho);
}

static int criar_atlas(void)
{
    atlas = GRRLIB_CreateEmptyTexture(ATLAS_L, ATLAS_A);
    if (!atlas)
        return -1;
    /* Sem ponto de apoio nem deslocamento: a ampliação de tela_texto parte
       do centro de cada pedaço, e a compensação de lá conta com isso. */
    atlas->handlex = 0;
    atlas->handley = 0;
    atlas->offsetx = 0;
    atlas->offsety = 0;

    uint8_t cel[FONTE_CEL_A][FONTE_CEL_L];
    for (int g = 0; g < FONTE_GLIFOS; g++) {
        fonte_celula(g, cel);
        int ox = (g % ATLAS_COLUNAS) * FONTE_CEL_L;
        int oy = (g / ATLAS_COLUNAS) * FONTE_CEL_A;
        for (int l = 0; l < FONTE_CEL_A; l++)
            for (int c = 0; c < FONTE_CEL_L; c++)
                GRRLIB_SetPixelTotexImg(ox + c, oy + l, atlas,
                                        cel[l][c] ? 0xFFFFFFFF : 0x00000000);
    }
    GRRLIB_FlushTex(atlas);      /* tira a textura do cache para o GX ler */
    return 0;
}

int tela_iniciar(void)
{
    diario("tela: GRRLIB_Init");
    int erro = GRRLIB_Init();
    if (erro != 0 && erro != -2) {   /* -2 = sem cartão: a tela já está pronta */
        diario("tela: GRRLIB_Init falhou");
        return -1;
    }
    GRRLIB_SetAntiAliasing(false);   /* ampliação da fonte sem borrar */
    inicio = gettime();

    diario("tela: atlas da fonte");
    int r = criar_atlas();
    diario("tela: pronta (%d)", r);
    return r;
}

void tela_encerrar(void)
{
    if (atlas)
        GRRLIB_FreeTexture(atlas);
    atlas = NULL;
    GRRLIB_Exit();
}

void tela_limpar(uint32_t cor)
{
    GRRLIB_FillScreen(rgba(cor));
}

void tela_retangulo(int x, int y, int largura, int altura, uint32_t cor)
{
    GRRLIB_Rectangle((f32)x, (f32)y, (f32)largura, (f32)altura, rgba(cor), true);
}

void tela_moldura(int x, int y, int largura, int altura, int e, uint32_t cor)
{
    tela_retangulo(x, y, largura, e, cor);
    tela_retangulo(x, y + altura - e, largura, e, cor);
    tela_retangulo(x, y, e, altura, cor);
    tela_retangulo(x + largura - e, y, e, altura, cor);
}

void tela_caixa(int cx, int cy, int largura, int altura, uint32_t fundo, uint32_t borda)
{
    int x = cx - largura / 2, y = cy - altura / 2;
    tela_retangulo(x, y, largura, altura, fundo);
    tela_moldura(x, y, largura, altura, 2, borda);
}

uint32_t tela_tempo_ms(void)
{
    return (uint32_t)ticks_to_millisecs(diff_ticks(inicio, gettime()));
}

void tela_texto(int x, int y, int escala, uint32_t cor, const char *texto)
{
    uint32_t c;
    int cx = x;
    /* A GRRLIB amplia em torno do centro do pedaço: compensa para o canto
       superior esquerdo ficar em (cx, y). */
    f32 ajuste_x = (escala - 1) * FONTE_CEL_L / 2.0f;
    f32 ajuste_y = (escala - 1) * FONTE_CEL_A / 2.0f;

    while ((c = fonte_utf8(&texto)) != 0) {
        if (c == '\n') {
            cx = x;
            y += FONTE_CEL_A * escala;
            continue;
        }
        int g = fonte_indice(c);
        GRRLIB_DrawPart(cx + ajuste_x, y + ajuste_y,
                        (f32)((g % ATLAS_COLUNAS) * FONTE_CEL_L),
                        (f32)((g / ATLAS_COLUNAS) * FONTE_CEL_A),
                        FONTE_CEL_L, FONTE_CEL_A, atlas, 0, (f32)escala, (f32)escala, rgba(cor));
        cx += FONTE_CEL_L * escala;
    }
}

int tela_largura_texto(int escala, const char *texto)
{
    int n = 0, maior = 0;
    uint32_t c;
    while ((c = fonte_utf8(&texto)) != 0) {
        if (c == '\n') { n = 0; continue; }
        if (++n > maior) maior = n;
    }
    return maior * FONTE_CEL_L * escala;
}

void tela_texto_centralizado(int y, int escala, uint32_t cor, const char *texto)
{
    tela_texto((TELA_LARGURA - tela_largura_texto(escala, texto)) / 2, y, escala, cor, texto);
}

void tela_mostrar(void)
{
    GRRLIB_Render();             /* apresenta o quadro e espera o retraço vertical */
}
