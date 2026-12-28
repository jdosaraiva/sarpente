/* Leitura dos Wiimotes, segurados deitados. Reaproveitável no S@rnentos.
 *
 * Cada jogador (0 a 3) usa o Wiimote do mesmo número. Se o dele não estiver
 * conectado, vale o primeiro Wiimote conectado, para todos poderem passar o
 * mesmo controle de mão em mão. */
#ifndef CONTROLE_H
#define CONTROLE_H

typedef enum {
    BOTAO_CIMA     = 1 << 0,
    BOTAO_BAIXO    = 1 << 1,
    BOTAO_ESQUERDA = 1 << 2,
    BOTAO_DIREITA  = 1 << 3,
    BOTAO_1        = 1 << 4,   /* voltar */
    BOTAO_2        = 1 << 5,   /* confirmar */
    BOTAO_MAIS     = 1 << 6,   /* pausar */
    BOTAO_HOME     = 1 << 7,   /* sair do jogo */
} Botao;

void     controle_iniciar(void);
void     controle_atualizar(void);         /* uma vez por quadro */

/* Botões apertados neste quadro (borda de descida). */
unsigned controle_apertou(int jogador);
/* Apertado em qualquer Wiimote conectado. */
unsigned controle_apertou_qualquer(void);
#endif
