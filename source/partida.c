#include "partida.h"
#include <string.h>

void partida_iniciar(Partida *p, int n_jogadores)
{
    if (n_jogadores < 1) n_jogadores = 1;
    if (n_jogadores > MAX_JOGADORES) n_jogadores = MAX_JOGADORES;

    memset(p, 0, sizeof *p);
    p->n = n_jogadores;
    for (int i = 0; i < p->n; i++)
        p->jogador[i].vidas = VIDAS_INICIAIS;
    p->vez = 0;
}

int partida_ainda_joga(const Partida *p, int j)
{
    return j >= 0 && j < p->n && p->jogador[j].vidas > 0 && !p->jogador[j].encerrou;
}

void partida_somar_pontos(Partida *p, int pontos)
{
    if (p->vez >= 0)
        p->jogador[p->vez].pontos += pontos;
}

void partida_registrar_tamanho(Partida *p, int tamanho)
{
    if (p->vez >= 0 && tamanho > p->jogador[p->vez].maior_tamanho)
        p->jogador[p->vez].maior_tamanho = tamanho;
}

/* Próximo depois do jogador da vez, em ordem circular; ele mesmo por último. */
static int proximo(Partida *p)
{
    for (int k = 1; k <= p->n; k++) {
        int j = (p->vez + k) % p->n;
        if (partida_ainda_joga(p, j))
            return p->vez = j;
    }
    return p->vez = -1;
}

int partida_perder_vida(Partida *p)
{
    if (p->vez < 0)
        return -1;
    if (p->jogador[p->vez].vidas > 0)
        p->jogador[p->vez].vidas--;
    return proximo(p);
}

int partida_encerrar_participacao(Partida *p)
{
    if (p->vez < 0)
        return -1;
    p->jogador[p->vez].encerrou = 1;
    return proximo(p);
}

static int vem_antes(const Jogador *a, const Jogador *b)
{
    if (a->pontos != b->pontos)
        return a->pontos > b->pontos;
    return a->maior_tamanho > b->maior_tamanho;
}

int partida_ranking(const Partida *p, Classificado saida[MAX_JOGADORES])
{
    /* Ordenação por inserção, estável: empatados ficam na ordem dos jogadores. */
    for (int i = 0; i < p->n; i++) {
        int k = i;
        while (k > 0 && vem_antes(&p->jogador[i], &p->jogador[saida[k - 1].jogador])) {
            saida[k] = saida[k - 1];
            k--;
        }
        saida[k].jogador = i;
    }

    for (int i = 0; i < p->n; i++) {
        const Jogador *a = &p->jogador[saida[i].jogador];
        if (i > 0) {
            const Jogador *b = &p->jogador[saida[i - 1].jogador];
            if (a->pontos == b->pontos && a->maior_tamanho == b->maior_tamanho) {
                saida[i].posicao = saida[i - 1].posicao;
                continue;
            }
        }
        saida[i].posicao = i + 1;
    }
    return p->n;
}
