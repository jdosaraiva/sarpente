/* Efeitos sonoros gerados em código: só sequências de notas viram amostras.
 * C puro, sem nada do Wii: compila e é testado no PC. */
#ifndef EFEITOS_H
#define EFEITOS_H

#include <stdint.h>

typedef enum {
    SOM_COMER,
    SOM_BATER,
    SOM_CAMPO_CHEIO,
    SOM_TROCA,
    SOM_FIM,
    SOM_MENU,
    SOM_CONFIRMAR,
    SOM_PAUSA,
    SOM_INSTR_MELODIA,     /* nota da música, gravada em EFEITOS_BASE_MELODIA Hz */
    SOM_INSTR_BAIXO,       /* nota da música, gravada em EFEITOS_BASE_BAIXO Hz */
    N_SONS
} Som;

/* Os instrumentos são gravados numa nota só; outras notas tocam a gravação
   mais rápido ou mais devagar (taxa = SOM_TAXA * freq / base). */
#define EFEITOS_BASE_MELODIA 440
#define EFEITOS_BASE_BAIXO   110

/* Quantas amostras de 16 bits o efeito ocupa (múltiplo de 16, ou seja,
   de 32 bytes, como o áudio do Wii exige). */
int efeitos_amostras(Som s);

/* Gera o efeito em `saida`, mono, 16 bits, SOM_TAXA amostras por segundo,
   na ordem de bytes da máquina. `saida` precisa ter efeitos_amostras(s) posições. */
void efeitos_gerar(Som s, int16_t *saida);

#endif
