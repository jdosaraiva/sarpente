/* Vídeo e texto na tela (GRRLIB). Reaproveitável no S@rnentos. */
#ifndef TELA_H
#define TELA_H

#include <stdint.h>

int  tela_iniciar(void);          /* 0 = ok */
void tela_encerrar(void);

void tela_limpar(uint32_t cor);
void tela_retangulo(int x, int y, int largura, int altura, uint32_t cor);
void tela_moldura(int x, int y, int largura, int altura, int espessura, uint32_t cor);

/* Caixa centralizada em (cx, cy) com fundo e moldura. */
void tela_caixa(int cx, int cy, int largura, int altura, uint32_t fundo, uint32_t borda);

/* Milissegundos desde o início do programa. */
uint32_t tela_tempo_ms(void);

/* Texto em UTF-8: ASCII, @ e as letras acentuadas do português. */
void tela_texto(int x, int y, int escala, uint32_t cor, const char *texto);
int  tela_largura_texto(int escala, const char *texto);
void tela_texto_centralizado(int y, int escala, uint32_t cor, const char *texto);

void tela_mostrar(void);          /* apresenta o quadro e espera o retraço vertical */

#endif
