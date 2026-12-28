/* Regras da cobra. C puro, sem nada do Wii: compila e é testado no PC.
 *
 * Só a cobra de UMA vida: andar, virar, comer, crescer, acelerar e bater.
 * Pontos, vidas, vez e ranking ficam em partida.c, que o S@rnentos reaproveita. */
#ifndef JOGO_H
#define JOGO_H

#include <stdint.h>
#include "config.h"
#include "partida.h"

typedef enum { DIR_CIMA, DIR_BAIXO, DIR_ESQUERDA, DIR_DIREITA } Direcao;

typedef struct { int8_t x, y; } Ponto;

typedef enum {
    PASSO_ANDOU,          /* andou sem comer */
    PASSO_COMEU,          /* comeu: vale PONTOS_COMIDA */
    PASSO_BATEU,          /* parede ou corpo: perde uma vida */
    PASSO_CAMPO_CHEIO,    /* comeu e ocupou o campo todo: vale PONTOS_COMIDA + PONTOS_CAMPO_CHEIO */
} ResultadoPasso;

#define CAMPO_BLOCOS (CAMPO_L * CAMPO_A)

typedef struct {
    Ponto    corpo[CAMPO_BLOCOS];       /* corpo[0] é a cabeça */
    int      tamanho;
    uint8_t  ocupado[CAMPO_A][CAMPO_L]; /* 1 onde há cobra */

    Direcao  direcao;                   /* direção do último passo */
    Direcao  fila[FILA_DIRECOES];       /* comandos ainda não usados */
    int      n_fila;

    Ponto    comida;
    int      tem_comida;

    int      comidas;                   /* comidas nesta vida (define a velocidade) */
    int      velocidade;                /* décimos de bloco por segundo */
    uint32_t sorteio;                   /* estado do gerador de números */
} Cobra;

/* Cobra inicial: COBRA_INICIAL blocos no centro, andando para a direita,
   velocidade inicial e uma comida sorteada. A semente não pode ser 0. */
void cobra_iniciar(Cobra *c, uint32_t semente);

/* Põe uma direção na fila. Ignora o sentido oposto e a mesma direção
   (comparando com o último comando da fila, ou com a direção atual) e
   ignora quando a fila está cheia. Retorna 1 se aceitou. */
int cobra_comando(Cobra *c, Direcao d);

/* Anda um bloco. */
ResultadoPasso cobra_passo(Cobra *c);

/* Tempo entre dois passos, em milissegundos. */
int cobra_intervalo_ms(const Cobra *c);

/* Velocidade (décimos de bloco/s) depois de um número de comidas. */
int jogo_velocidade(int comidas);

/* Para testes: troca o corpo (cabeça primeiro), zera a fila e sorteia uma
   nova comida. A direção deve ser a do último passo. */
void cobra_definir_corpo(Cobra *c, const Ponto *corpo, int tamanho, Direcao direcao);

/* Sorteia a comida em um bloco livre. Sem bloco livre, fica sem comida. */
void cobra_sortear_comida(Cobra *c);

/* Leva o resultado de um passo para o jogador da vez: pontos, maior tamanho,
   vida perdida (BATEU) ou fim da participação (CAMPO_CHEIO, que soma
   PONTOS_COMIDA + PONTOS_CAMPO_CHEIO). Retorna 1 quando a vez desta cobra
   acabou; aí p->vez diz quem joga agora (-1 = fim da partida). */
int jogo_aplicar_passo(Partida *p, const Cobra *c, ResultadoPasso r);

#endif
