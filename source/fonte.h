/* Fonte bitmap própria, 5 x 8 pontos em células de 6 x 10. Sem nada do Wii. */
#ifndef FONTE_H
#define FONTE_H

#include <stdint.h>

#define FONTE_CEL_L     6
#define FONTE_CEL_A    10
#define FONTE_GLIFOS  128          /* posições no atlas */

/* Converte um código Unicode em índice de glifo (0 a FONTE_GLIFOS-1).
   Caracteres sem glifo viram '?'. */
int fonte_indice(uint32_t codigo);

/* Preenche a célula do glifo: celula[linha][coluna] = 1 se aceso. */
void fonte_celula(int indice, uint8_t celula[FONTE_CEL_A][FONTE_CEL_L]);

/* Lê um caractere UTF-8 e avança o ponteiro. Retorna 0 no fim do texto. */
uint32_t fonte_utf8(const char **texto);

#endif
