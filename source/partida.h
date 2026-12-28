/* Jogadores, troca de vez e ranking. C puro, sem nada do Wii e sem nada da
 * cobra: o S@rnentos reaproveita este arquivo como está. */
#ifndef PARTIDA_H
#define PARTIDA_H

#include "config.h"

typedef struct {
    int vidas;
    int pontos;
    int maior_tamanho;
    int encerrou;          /* encerrou a participação (ex.: campo cheio) */
} Jogador;

typedef struct {
    Jogador jogador[MAX_JOGADORES];
    int     n;             /* 1 a MAX_JOGADORES */
    int     vez;           /* índice do jogador da vez; -1 = partida acabou */
} Partida;

typedef struct {
    int jogador;           /* índice */
    int posicao;           /* 1 = primeiro; empatados dividem a posição */
} Classificado;

void partida_iniciar(Partida *p, int n_jogadores);

/* Pontos e tamanho só mexem no jogador da vez. */
void partida_somar_pontos(Partida *p, int pontos);
void partida_registrar_tamanho(Partida *p, int tamanho);

/* O jogador da vez perde uma vida, ou encerra a participação. Passa a vez
   para o próximo jogador que ainda joga, na ordem 1, 2, 3, 4, pulando quem
   saiu. Se só ele ainda joga, continua com ele. Retorna o novo jogador da
   vez, ou -1 se ninguém mais joga. */
int partida_perder_vida(Partida *p);
int partida_encerrar_participacao(Partida *p);

int partida_ainda_joga(const Partida *p, int jogador);

/* Classificação: mais pontos primeiro; empate em pontos, maior cobra
   primeiro; empate nos dois, mesma posição. Retorna quantos foram listados. */
int partida_ranking(const Partida *p, Classificado saida[MAX_JOGADORES]);

#endif
