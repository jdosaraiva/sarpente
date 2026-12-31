#include "diario.h"

#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#define DIARIO_ARQUIVO "sd:/apps/sarpente/log.txt"

static int na_tela;
static GXRModeObj *modo;
static void *xfb;

void diario_tela(void)
{
    /* Console de texto da libogc, sem biblioteca gráfica: mostra os passos
       na TV até a GRRLIB assumir o vídeo. */
    VIDEO_Init();
    modo = VIDEO_GetPreferredMode(NULL);
    xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(modo));
    VIDEO_ClearFrameBuffer(modo, xfb, COLOR_BLACK);
    /* A área encolhe junto com a margem de 20: com o tamanho da tela inteira,
       o texto passava do fim da imagem e estragava 25 KB da memória do jogo. */
    console_init(xfb, 20, 20, modo->fbWidth - 40, modo->xfbHeight - 40,
                 modo->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_Configure(modo);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(false);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (modo->viTVMode & VI_NON_INTERLACE)
        VIDEO_WaitVSync();
    na_tela = 1;
#if DIARIO_NA_TELA
    printf("\n\n   %s\n\n", DIARIO_VERSAO);
#endif
}

void diario_esperar(int segundos)
{
    for (int i = 0; i < segundos * 50; i++)
        VIDEO_WaitVSync();
}

void diario_testar_video(void)
{
    diario("  modo de video: tvmode %u, fb %ux%u, vi %u, aa %u",
           (unsigned)modo->viTVMode, (unsigned)modo->fbWidth, (unsigned)modo->xfbHeight,
           (unsigned)modo->viWidth, (unsigned)modo->aa);

    diario("7 chip grafico (GX_Init)");
    void *fifo = memalign(32, 256 * 1024);
    memset(fifo, 0, 256 * 1024);
    DCFlushRange(fifo, 256 * 1024);
    GX_Init(fifo, 256 * 1024);
    diario("  GX_Init: ok");

    diario("8 chip grafico responde (GX_DrawDone)");
    GX_SetCopyClear((GXColor){ 0, 0, 0, 0 }, GX_MAX_Z24);
    GX_DrawDone();
    diario("  GX_DrawDone: ok");

    diario("10 largura 16:9 (viWidth 678, VIDEO_Configure)");
    modo->viWidth = 678;
    modo->viXOrigin = (VI_MAX_WIDTH_NTSC - modo->viWidth) / 2;
    VIDEO_Configure(modo);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    VIDEO_WaitVSync();
    diario("  VIDEO_Configure: ok");
}

void diario_fim_tela(void)
{
    na_tela = 0;
}

void diario(const char *formato, ...)
{
    va_list ap;

    if (na_tela) {
#if DIARIO_NA_TELA
        printf("   ");
        va_start(ap, formato);
        vprintf(formato, ap);
        va_end(ap);
        printf("\n");
        fflush(stdout);
#endif
        VIDEO_WaitVSync();      /* o diagnóstico 5, que funcionou, esperava um quadro por linha */
    }

    static int primeira = 1;
    FILE *f = fopen(DIARIO_ARQUIVO, primeira ? "w" : "a");
    if (!f)
        return;
    primeira = 0;

    fprintf(f, "%8llu ms  ", (unsigned long long)ticks_to_millisecs(gettime()));
    va_start(ap, formato);
    vfprintf(f, formato, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}
