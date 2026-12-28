#include "jogo.h"
#include <string.h>

static const int8_t DX[4] = { 0, 0, -1, 1 };
static const int8_t DY[4] = { -1, 1, 0, 0 };

static int oposta(Direcao a, Direcao b)
{
    return (a == DIR_CIMA && b == DIR_BAIXO) || (a == DIR_BAIXO && b == DIR_CIMA) ||
           (a == DIR_ESQUERDA && b == DIR_DIREITA) || (a == DIR_DIREITA && b == DIR_ESQUERDA);
}

/* xorshift32: simples, rápido e igual em qualquer máquina. */
static uint32_t sortear(Cobra *c)
{
    uint32_t x = c->sorteio;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    c->sorteio = x;
    return x;
}

int jogo_velocidade(int comidas)
{
    int v = VEL_INICIAL + (comidas / VEL_COMIDAS) * VEL_PASSO;
    return v > VEL_MAXIMA ? VEL_MAXIMA : v;
}

int cobra_intervalo_ms(const Cobra *c)
{
    return 10000 / c->velocidade;     /* décimos de bloco/s -> ms por bloco */
}

void cobra_sortear_comida(Cobra *c)
{
    int livres = CAMPO_BLOCOS - c->tamanho;
    c->tem_comida = 0;
    if (livres <= 0)
        return;

    int alvo = (int)(sortear(c) % (uint32_t)livres);
    for (int y = 0; y < CAMPO_A; y++)
        for (int x = 0; x < CAMPO_L; x++)
            if (!c->ocupado[y][x] && alvo-- == 0) {
                c->comida.x = (int8_t)x;
                c->comida.y = (int8_t)y;
                c->tem_comida = 1;
                return;
            }
}

void cobra_definir_corpo(Cobra *c, const Ponto *corpo, int tamanho, Direcao direcao)
{
    memset(c->ocupado, 0, sizeof c->ocupado);
    for (int i = 0; i < tamanho; i++) {
        c->corpo[i] = corpo[i];
        c->ocupado[corpo[i].y][corpo[i].x] = 1;
    }
    c->tamanho = tamanho;
    c->direcao = direcao;
    c->n_fila = 0;
    cobra_sortear_comida(c);
}

void cobra_iniciar(Cobra *c, uint32_t semente)
{
    Ponto corpo[COBRA_INICIAL];
    int cx = CAMPO_L / 2, cy = CAMPO_A / 2;

    memset(c, 0, sizeof *c);
    c->sorteio = semente ? semente : 1;
    for (int i = 0; i < COBRA_INICIAL; i++) {     /* cabeça à direita */
        corpo[i].x = (int8_t)(cx - i);
        corpo[i].y = (int8_t)cy;
    }
    c->comidas = 0;
    c->velocidade = jogo_velocidade(0);
    cobra_definir_corpo(c, corpo, COBRA_INICIAL, DIR_DIREITA);
}

int cobra_comando(Cobra *c, Direcao d)
{
    if (c->n_fila >= FILA_DIRECOES)
        return 0;
    Direcao ultima = c->n_fila ? c->fila[c->n_fila - 1] : c->direcao;
    if (d == ultima || oposta(d, ultima))
        return 0;
    c->fila[c->n_fila++] = d;
    return 1;
}

ResultadoPasso cobra_passo(Cobra *c)
{
    if (c->n_fila) {
        c->direcao = c->fila[0];
        for (int i = 1; i < c->n_fila; i++)
            c->fila[i - 1] = c->fila[i];
        c->n_fila--;
    }

    Ponto nova = { (int8_t)(c->corpo[0].x + DX[c->direcao]),
                   (int8_t)(c->corpo[0].y + DY[c->direcao]) };

    if (nova.x < 0 || nova.x >= CAMPO_L || nova.y < 0 || nova.y >= CAMPO_A)
        return PASSO_BATEU;

    int cresce = c->tem_comida && nova.x == c->comida.x && nova.y == c->comida.y;
    Ponto cauda = c->corpo[c->tamanho - 1];
    int na_cauda = nova.x == cauda.x && nova.y == cauda.y;

    /* O bloco da cauda fica livre neste passo, a não ser que a cobra cresça. */
    if (c->ocupado[nova.y][nova.x] && !(na_cauda && !cresce))
        return PASSO_BATEU;

    if (!cresce)
        c->ocupado[cauda.y][cauda.x] = 0;
    else
        c->tamanho++;

    memmove(&c->corpo[1], &c->corpo[0], (size_t)(c->tamanho - 1) * sizeof(Ponto));
    c->corpo[0] = nova;
    c->ocupado[nova.y][nova.x] = 1;

    if (!cresce)
        return PASSO_ANDOU;

    c->comidas++;
    c->velocidade = jogo_velocidade(c->comidas);
    if (c->tamanho >= CAMPO_BLOCOS) {
        c->tem_comida = 0;
        return PASSO_CAMPO_CHEIO;
    }
    cobra_sortear_comida(c);
    return PASSO_COMEU;
}

int jogo_aplicar_passo(Partida *p, const Cobra *c, ResultadoPasso r)
{
    partida_registrar_tamanho(p, c->tamanho);
    switch (r) {
    case PASSO_ANDOU:
        return 0;
    case PASSO_COMEU:
        partida_somar_pontos(p, PONTOS_COMIDA);
        return 0;
    case PASSO_CAMPO_CHEIO:
        partida_somar_pontos(p, PONTOS_COMIDA + PONTOS_CAMPO_CHEIO);
        partida_encerrar_participacao(p);
        return 1;
    case PASSO_BATEU:
    default:
        partida_perder_vida(p);
        return 1;
    }
}
