/* Diagnóstico temporário: escreve cada passo da inicialização na TV (console
 * de texto da libogc) e em sd:/apps/sarpente/log.txt, para descobrir onde o
 * console trava. Cada linha do arquivo é gravada e fechada na hora. */
#ifndef DIARIO_H
#define DIARIO_H

#define DIARIO_VERSAO "S@rpente - diagnostico 8"
/* 1 = mostra os passos na TV; 0 = só prepara o vídeo e grava no cartão. */
#define DIARIO_NA_TELA 0

void diario_tela(void);          /* liga o texto na TV; chamar primeiro */
void diario_esperar(int segundos);
void diario(const char *formato, ...);
void diario_testar_video(void); /* passos internos da GRRLIB_Init, um a um */
void diario_fim_tela(void);      /* a partir daqui, só no arquivo */

#endif
