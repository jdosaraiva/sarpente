/* Testes das regras do S@rpente. Compilam com qualquer gcc comum:
 *   make -C tests
 * Não usam nada do Wii. */
#include <stdio.h>
#include <string.h>

#include "jogo.h"
#include "partida.h"
#include "efeitos.h"
#include "musica.h"

static int falhas, verificacoes;
static const char *teste_atual;

#define CONFERE(cond) do {                                                    \
        verificacoes++;                                                       \
        if (!(cond)) {                                                        \
            falhas++;                                                         \
            printf("  FALHOU [%s] %s:%d: %s\n", teste_atual, __FILE__, __LINE__, #cond); \
        }                                                                     \
    } while (0)

#define IGUAL(a, b) do {                                                      \
        long va_ = (long)(a), vb_ = (long)(b);                                \
        verificacoes++;                                                       \
        if (va_ != vb_) {                                                     \
            falhas++;                                                         \
            printf("  FALHOU [%s] %s:%d: %s == %s (%ld != %ld)\n",            \
                   teste_atual, __FILE__, __LINE__, #a, #b, va_, vb_);        \
        }                                                                     \
    } while (0)

/* ---------- apoio ---------- */

static Ponto P(int x, int y) { Ponto p = { (int8_t)x, (int8_t)y }; return p; }

/* Caminho em zigue-zague que passa por todos os blocos do campo. */
static Ponto zigue(int i)
{
    int y = i / CAMPO_L, k = i % CAMPO_L;
    return P(y % 2 == 0 ? k : CAMPO_L - 1 - k, y);
}

static Direcao direcao_entre(Ponto de, Ponto para)
{
    if (para.x > de.x) return DIR_DIREITA;
    if (para.x < de.x) return DIR_ESQUERDA;
    if (para.y > de.y) return DIR_BAIXO;
    return DIR_CIMA;
}

/* Cobra que ocupa os primeiros n blocos do zigue-zague; cabeça no bloco n-1. */
static void cobra_zigue(Cobra *c, int n, uint32_t semente)
{
    static Ponto corpo[CAMPO_BLOCOS];
    cobra_iniciar(c, semente);
    for (int k = 0; k < n; k++)
        corpo[k] = zigue(n - 1 - k);
    cobra_definir_corpo(c, corpo, n, direcao_entre(zigue(n - 2), zigue(n - 1)));
}

static int comida_na_cobra(const Cobra *c)
{
    for (int i = 0; i < c->tamanho; i++)
        if (c->corpo[i].x == c->comida.x && c->corpo[i].y == c->comida.y)
            return 1;
    return 0;
}

/* ---------- testes ---------- */

static void teste_sentido_oposto(void)
{
    teste_atual = "sentido oposto";
    Cobra c;
    cobra_iniciar(&c, 7);
    IGUAL(c.direcao, DIR_DIREITA);

    /* Andando para a direita, esquerda é ignorada; a mesma direção também. */
    IGUAL(cobra_comando(&c, DIR_ESQUERDA), 0);
    IGUAL(cobra_comando(&c, DIR_DIREITA), 0);
    IGUAL(c.n_fila, 0);

    /* Com uma direção na fila, o oposto é medido contra ela. */
    IGUAL(cobra_comando(&c, DIR_CIMA), 1);
    IGUAL(cobra_comando(&c, DIR_BAIXO), 0);      /* oposto de CIMA */
    IGUAL(cobra_comando(&c, DIR_ESQUERDA), 1);   /* depois de CIMA, esquerda vale */
    IGUAL(c.n_fila, 2);
    IGUAL(cobra_comando(&c, DIR_BAIXO), 0);      /* fila cheia */

    /* Curva rápida: sobe um bloco e volta pela esquerda sem bater. */
    Ponto cab = c.corpo[0];
    IGUAL(cobra_passo(&c), PASSO_ANDOU);
    IGUAL(c.corpo[0].x, cab.x); IGUAL(c.corpo[0].y, cab.y - 1);
    IGUAL(cobra_passo(&c), PASSO_ANDOU);
    IGUAL(c.corpo[0].x, cab.x - 1); IGUAL(c.corpo[0].y, cab.y - 1);
    IGUAL(c.direcao, DIR_ESQUERDA);

    /* Andando para a esquerda: DIREITA direto é ignorada; com BAIXO na fila,
       o oposto passa a ser CIMA. */
    IGUAL(cobra_comando(&c, DIR_DIREITA), 0);
    IGUAL(cobra_comando(&c, DIR_BAIXO), 1);
    IGUAL(cobra_comando(&c, DIR_CIMA), 0);       /* oposto do último da fila */
}

static void teste_comida_fora_da_cobra(void)
{
    teste_atual = "comida fora da cobra";
    Cobra c;

    /* Início de partida com várias sementes. */
    for (uint32_t s = 1; s <= 2000; s++) {
        cobra_iniciar(&c, s);
        CONFERE(c.tem_comida);
        CONFERE(!comida_na_cobra(&c));
    }

    /* Partidas automáticas: sempre come quando dá; confere toda comida nova. */
    for (uint32_t s = 1; s <= 200; s++) {
        cobra_iniciar(&c, s * 7919u);
        for (int passo = 0; passo < 300; passo++) {
            Ponto h = c.corpo[0];
            Direcao d = c.comida.x > h.x ? DIR_DIREITA : c.comida.x < h.x ? DIR_ESQUERDA
                      : c.comida.y > h.y ? DIR_BAIXO : DIR_CIMA;
            cobra_comando(&c, d);
            ResultadoPasso r = cobra_passo(&c);
            if (r == PASSO_BATEU || r == PASSO_CAMPO_CHEIO)
                break;
            CONFERE(!comida_na_cobra(&c));
        }
    }

    /* Campo quase cheio: 2 blocos livres. A comida cai sempre em um deles. */
    Ponto livre1 = zigue(CAMPO_BLOCOS - 2), livre2 = zigue(CAMPO_BLOCOS - 1);
    int viu1 = 0, viu2 = 0;
    for (uint32_t s = 1; s <= 1000; s++) {
        cobra_zigue(&c, CAMPO_BLOCOS - 2, s);
        CONFERE(c.tem_comida);
        CONFERE(!comida_na_cobra(&c));
        int e1 = c.comida.x == livre1.x && c.comida.y == livre1.y;
        int e2 = c.comida.x == livre2.x && c.comida.y == livre2.y;
        CONFERE(e1 || e2);
        viu1 |= e1; viu2 |= e2;
    }
    CONFERE(viu1 && viu2);        /* os dois blocos livres são sorteados */

    /* Um bloco livre: a comida vai nele. */
    cobra_zigue(&c, CAMPO_BLOCOS - 1, 3);
    Ponto ultimo = zigue(CAMPO_BLOCOS - 1);
    CONFERE(c.tem_comida);
    IGUAL(c.comida.x, ultimo.x); IGUAL(c.comida.y, ultimo.y);
}

static void teste_velocidade(void)
{
    teste_atual = "velocidade";
    IGUAL(jogo_velocidade(0), 60);
    IGUAL(jogo_velocidade(4), 60);
    IGUAL(jogo_velocidade(5), 65);
    IGUAL(jogo_velocidade(9), 65);
    IGUAL(jogo_velocidade(10), 70);
    IGUAL(jogo_velocidade(59), 115);
    IGUAL(jogo_velocidade(60), 120);
    IGUAL(jogo_velocidade(61), 120);
    IGUAL(jogo_velocidade(500), 120);
    for (int k = 0; k <= 200; k++) {
        int esperado = 60 + 5 * (k / 5);
        IGUAL(jogo_velocidade(k), esperado > 120 ? 120 : esperado);
    }

    /* Na cobra: 5 comidas seguidas sobem de 6,0 para 6,5 blocos/s. */
    Cobra c;
    cobra_iniciar(&c, 11);
    IGUAL(c.velocidade, 60);
    IGUAL(cobra_intervalo_ms(&c), 166);
    for (int i = 0; i < 5; i++) {
        c.comida = P(c.corpo[0].x + 1, c.corpo[0].y);
        c.tem_comida = 1;
        IGUAL(cobra_passo(&c), PASSO_COMEU);
        IGUAL(c.velocidade, i < 4 ? 60 : 65);
    }
    IGUAL(c.tamanho, COBRA_INICIAL + 5);
    IGUAL(cobra_intervalo_ms(&c), 153);

    /* Nova vida: volta ao tamanho e à velocidade iniciais. */
    cobra_iniciar(&c, 12);
    IGUAL(c.velocidade, 60);
    IGUAL(c.tamanho, COBRA_INICIAL);
}

static void teste_cauda(void)
{
    teste_atual = "cabeça no bloco da cauda";
    Cobra c;
    /* Quadrado de 4 blocos: cabeça (5,5), cauda (5,6), logo abaixo dela.
       A cabeça chegou andando para a esquerda. */
    Ponto quadrado[4] = { P(5,5), P(6,5), P(6,6), P(5,6) };

    cobra_iniciar(&c, 5);
    cobra_definir_corpo(&c, quadrado, 4, DIR_ESQUERDA);
    c.comida = P(0, 0); c.tem_comida = 1;
    IGUAL(cobra_comando(&c, DIR_BAIXO), 1);
    IGUAL(cobra_passo(&c), PASSO_ANDOU);         /* a cauda saiu a tempo */
    IGUAL(c.corpo[0].x, 5); IGUAL(c.corpo[0].y, 6);
    IGUAL(c.tamanho, 4);

    /* Mesmo movimento, mas crescendo neste passo: a cauda fica, e bate.
       (No jogo a comida nunca nasce na cobra; aqui ela é posta à mão para
       exercitar a regra.) */
    cobra_definir_corpo(&c, quadrado, 4, DIR_ESQUERDA);
    c.comida = P(5, 6); c.tem_comida = 1;
    cobra_comando(&c, DIR_BAIXO);
    IGUAL(cobra_passo(&c), PASSO_BATEU);

    /* Bloco do corpo que não é a cauda: bate. */
    Ponto cinco[5] = { P(5,5), P(6,5), P(6,6), P(5,6), P(4,6) };
    cobra_definir_corpo(&c, cinco, 5, DIR_ESQUERDA);
    c.comida = P(0, 0); c.tem_comida = 1;
    cobra_comando(&c, DIR_BAIXO);
    IGUAL(cobra_passo(&c), PASSO_BATEU);

    /* Parede. */
    cobra_iniciar(&c, 9);
    c.tem_comida = 0;
    int passos = 0;
    ResultadoPasso r;
    while ((r = cobra_passo(&c)) == PASSO_ANDOU)
        passos++;
    IGUAL(r, PASSO_BATEU);
    IGUAL(passos, CAMPO_L - 1 - CAMPO_L / 2);
}

static void perde(Partida *p, int esperado_depois)
{
    IGUAL(partida_perder_vida(p), esperado_depois);
    IGUAL(p->vez, esperado_depois);
}

static void teste_vez(void)
{
    teste_atual = "troca de vez";
    Partida p;

    /* 2, 3 e 4 jogadores, ninguém sai: ordem circular. */
    for (int n = 2; n <= 4; n++) {
        partida_iniciar(&p, n);
        IGUAL(p.vez, 0);
        for (int i = 1; i <= 2 * n; i++)
            perde(&p, i % n);
    }

    /* 4 jogadores; o 2 (índice 1) tem só 1 vida e sai na primeira. */
    partida_iniciar(&p, 4);
    p.jogador[1].vidas = 1;
    perde(&p, 1);
    perde(&p, 2);            /* jogador 2 saiu */
    perde(&p, 3);
    perde(&p, 0);
    perde(&p, 2);            /* pula o jogador 2 */
    CONFERE(!partida_ainda_joga(&p, 1));
    /* O 3 (índice 2) encerra a participação: pula ele também. */
    IGUAL(partida_encerrar_participacao(&p), 3);
    perde(&p, 0);
    perde(&p, 3);            /* pula 2 e 3 (índices 1 e 2) */

    /* 3 jogadores; o do meio sai, os outros alternam. */
    partida_iniciar(&p, 3);
    p.jogador[1].vidas = 1;
    perde(&p, 1);
    perde(&p, 2);
    perde(&p, 0);
    perde(&p, 2);
    perde(&p, 0);
    perde(&p, 2);            /* jogador 1 (índice 0) perdeu a última vida */
    CONFERE(!partida_ainda_joga(&p, 0));
    /* Só o 3 (índice 2) resta: joga as vidas seguidas. */
    IGUAL(p.jogador[2].vidas, 1);
    perde(&p, -1);
    IGUAL(p.vez, -1);

    /* 2 jogadores; último restante joga seguido até acabar. */
    partida_iniciar(&p, 2);
    p.jogador[1].vidas = 1;
    perde(&p, 1);
    perde(&p, 0);            /* jogador 2 saiu */
    perde(&p, 0);
    perde(&p, -1);
}

static void teste_jogadores_separados(void)
{
    teste_atual = "pontos e vidas separados";
    Partida p;
    Cobra c;
    partida_iniciar(&p, 2);
    cobra_iniciar(&c, 21);

    /* Jogador 1 come duas vezes e bate. */
    for (int i = 0; i < 2; i++) {
        c.comida = P(c.corpo[0].x + 1, c.corpo[0].y);
        c.tem_comida = 1;
        IGUAL(jogo_aplicar_passo(&p, &c, cobra_passo(&c)), 0);
    }
    IGUAL(p.jogador[0].pontos, 20);
    IGUAL(p.jogador[0].maior_tamanho, COBRA_INICIAL + 2);
    IGUAL(p.jogador[1].pontos, 0);
    IGUAL(p.jogador[1].maior_tamanho, 0);
    IGUAL(jogo_aplicar_passo(&p, &c, PASSO_BATEU), 1);
    IGUAL(p.vez, 1);
    IGUAL(p.jogador[0].vidas, 2);
    IGUAL(p.jogador[1].vidas, 3);

    /* Vez do jogador 2: nada do que acontece muda o jogador 1. */
    cobra_iniciar(&c, 22);
    for (int i = 0; i < 5; i++) {
        c.comida = P(c.corpo[0].x + 1, c.corpo[0].y);
        c.tem_comida = 1;
        jogo_aplicar_passo(&p, &c, cobra_passo(&c));
    }
    jogo_aplicar_passo(&p, &c, PASSO_BATEU);
    IGUAL(p.jogador[1].pontos, 50);
    IGUAL(p.jogador[1].vidas, 2);
    IGUAL(p.jogador[1].maior_tamanho, COBRA_INICIAL + 5);
    IGUAL(p.jogador[0].pontos, 20);
    IGUAL(p.jogador[0].vidas, 2);
    IGUAL(p.jogador[0].maior_tamanho, COBRA_INICIAL + 2);

    /* De volta ao jogador 1: a nova cobra é menor, o maior tamanho fica. */
    IGUAL(p.vez, 0);
    cobra_iniciar(&c, 23);
    jogo_aplicar_passo(&p, &c, cobra_passo(&c));
    IGUAL(p.jogador[0].maior_tamanho, COBRA_INICIAL + 2);
}

static void teste_ranking(void)
{
    teste_atual = "ranking";
    Partida p;
    Classificado r[MAX_JOGADORES];

    /* Empate em pontos: vence a maior cobra. */
    partida_iniciar(&p, 4);
    int pts1[4] = { 50, 50, 80, 20 }, tam1[4] = { 10, 12, 5, 30 };
    for (int i = 0; i < 4; i++) { p.jogador[i].pontos = pts1[i]; p.jogador[i].maior_tamanho = tam1[i]; }
    IGUAL(partida_ranking(&p, r), 4);
    IGUAL(r[0].jogador, 2); IGUAL(r[0].posicao, 1);
    IGUAL(r[1].jogador, 1); IGUAL(r[1].posicao, 2);
    IGUAL(r[2].jogador, 0); IGUAL(r[2].posicao, 3);
    IGUAL(r[3].jogador, 3); IGUAL(r[3].posicao, 4);

    /* Empate total: dividem a posição, e a seguinte pula. */
    int pts2[4] = { 50, 50, 80, 50 }, tam2[4] = { 10, 10, 5, 9 };
    for (int i = 0; i < 4; i++) { p.jogador[i].pontos = pts2[i]; p.jogador[i].maior_tamanho = tam2[i]; }
    partida_ranking(&p, r);
    IGUAL(r[0].jogador, 2); IGUAL(r[0].posicao, 1);
    IGUAL(r[1].jogador, 0); IGUAL(r[1].posicao, 2);
    IGUAL(r[2].jogador, 1); IGUAL(r[2].posicao, 2);
    IGUAL(r[3].jogador, 3); IGUAL(r[3].posicao, 4);

    /* Todos empatados. */
    partida_iniciar(&p, 3);
    partida_ranking(&p, r);
    for (int i = 0; i < 3; i++) { IGUAL(r[i].jogador, i); IGUAL(r[i].posicao, 1); }

    /* 1 jogador: só ele. */
    partida_iniciar(&p, 1);
    p.jogador[0].pontos = 120;
    IGUAL(partida_ranking(&p, r), 1);
    IGUAL(r[0].jogador, 0); IGUAL(r[0].posicao, 1);
}

static void teste_campo_cheio(void)
{
    teste_atual = "campo cheio";
    Partida p;
    Cobra c;

    /* 2 jogadores; o 1 enche o campo. */
    partida_iniciar(&p, 2);
    p.jogador[0].pontos = 3000;
    cobra_zigue(&c, CAMPO_BLOCOS - 1, 4);        /* só falta um bloco, com a comida */
    ResultadoPasso r = cobra_passo(&c);
    IGUAL(r, PASSO_CAMPO_CHEIO);
    IGUAL(c.tamanho, CAMPO_BLOCOS);
    CONFERE(!c.tem_comida);

    IGUAL(jogo_aplicar_passo(&p, &c, r), 1);
    IGUAL(p.jogador[0].pontos, 3000 + PONTOS_COMIDA + 1000);
    IGUAL(p.jogador[0].vidas, 3);                /* não perde vida... */
    CONFERE(p.jogador[0].encerrou);              /* ...mas encerra a participação */
    CONFERE(!partida_ainda_joga(&p, 0));
    IGUAL(p.vez, 1);
    IGUAL(p.jogador[1].pontos, 0);

    /* O jogador 2 joga as vidas seguidas; depois acaba a partida. */
    perde(&p, 1);
    perde(&p, 1);
    perde(&p, -1);

    /* 1 jogador: encher o campo encerra a partida. */
    partida_iniciar(&p, 1);
    cobra_zigue(&c, CAMPO_BLOCOS - 1, 8);
    jogo_aplicar_passo(&p, &c, cobra_passo(&c));
    IGUAL(p.vez, -1);
    IGUAL(p.jogador[0].pontos, PONTOS_COMIDA + 1000);
}

static void teste_efeitos(void)
{
    teste_atual = "efeitos sonoros";
    static int16_t buf[SOM_TAXA * 2];          /* 2 s: maior que qualquer efeito */

    for (int s = 0; s < N_SONS; s++) {
        int n = efeitos_amostras((Som)s);
        CONFERE(n > 0);
        IGUAL(n % 16, 0);                       /* múltiplo de 32 bytes */
        CONFERE(n <= (int)(sizeof buf / sizeof buf[0]));
        CONFERE(n < SOM_TAXA);                  /* nenhum efeito passa de 1 s */
        if (n <= 0 || n > (int)(sizeof buf / sizeof buf[0]))
            continue;

        efeitos_gerar((Som)s, buf);
        int pico = 0, nao_zero = 0;
        for (int i = 0; i < n; i++) {
            int a = buf[i] < 0 ? -buf[i] : buf[i];
            if (a > pico) pico = a;
            if (a) nao_zero++;
        }
        CONFERE(pico <= SOM_AMPLITUDE);         /* sem estourar */
        CONFERE(pico > SOM_AMPLITUDE / 4);      /* audível */
        CONFERE(nao_zero > n / 4);
        IGUAL(buf[0], 0);                       /* começa e termina em silêncio: sem estalo */
        IGUAL(buf[n - 1], 0);

        /* Mesmo efeito, mesmas amostras. */
        static int16_t outro[SOM_TAXA * 2];
        efeitos_gerar((Som)s, outro);
        CONFERE(memcmp(buf, outro, (size_t)n * sizeof buf[0]) == 0);
    }
    IGUAL(efeitos_amostras(N_SONS), 0);
}

/* Conta as notas e soma os instantes absolutos delas ao longo de `total_ms`,
   avançando em janelas de `janela_ms`. */
static int notas_em(int total_ms, int janela_ms, int bpm, double *soma_tempos)
{
    Musica m;
    static EventoMusica ev[2048];
    int n = 0, agora = 0;
    *soma_tempos = 0;
    musica_iniciar(&m);
    while (agora < total_ms) {
        int j = janela_ms < total_ms - agora ? janela_ms : total_ms - agora;
        int k = musica_avancar(&m, j, bpm, ev, 2048);
        for (int i = 0; i < k; i++) {
            CONFERE(ev[i].atraso_ms >= 0 && ev[i].atraso_ms < j);
            CONFERE(ev[i].freq > 60.0f && ev[i].freq < 1000.0f);
            *soma_tempos += agora + ev[i].atraso_ms;
        }
        n += k;
        agora += j;
    }
    return n;
}

static void teste_musica(void)
{
    teste_atual = "música";

    /* Andamento acompanha a cobra: 120 bpm a 6 blocos/s, 240 a 12. */
    IGUAL(musica_bpm(VEL_INICIAL), 120);
    IGUAL(musica_bpm(90), 180);
    IGUAL(musica_bpm(VEL_MAXIMA), 240);

    /* A 120 bpm a colcheia dura 250 ms: o loop de 32 passos dura 8 s. */
    Musica m;
    EventoMusica ev[64];
    musica_iniciar(&m);
    int k = musica_avancar(&m, 8000, 120, ev, 64);
    IGUAL(m.passo, 0);                          /* deu a volta exata */
    CONFERE(k > 32);                            /* melodia + baixo */
    IGUAL(ev[0].atraso_ms, 0);                  /* começa na hora */

    /* O dobro do andamento toca o dobro de notas no mesmo tempo. */
    double s1, s2;
    int lento = notas_em(16000, 16000, 120, &s1);
    int rapido = notas_em(16000, 16000, 240, &s2);
    IGUAL(rapido, 2 * lento);

    /* Avançar quadro a quadro dá as mesmas notas, nos mesmos instantes,
       que avançar de uma vez (só arredondamento de ms). */
    double sa, sb;
    int a = notas_em(20050, 20050, 180, &sa);   /* 20050: longe de uma nota */
    int b = notas_em(20050, 17, 180, &sb);
    IGUAL(a, b);
    CONFERE(sa - sb < a && sb - sa < a);        /* < 1 ms por nota, em média */

    /* Recomeçar volta ao primeiro passo. */
    musica_iniciar(&m);
    IGUAL(m.passo, 0);
    IGUAL(musica_avancar(&m, 0, 120, ev, 64), 0);
}

int main(void)
{
    teste_sentido_oposto();
    teste_comida_fora_da_cobra();
    teste_velocidade();
    teste_cauda();
    teste_vez();
    teste_jogadores_separados();
    teste_ranking();
    teste_campo_cheio();
    teste_efeitos();
    teste_musica();

    printf("%d verificações, %d falhas\n", verificacoes, falhas);
    return falhas ? 1 : 0;
}
