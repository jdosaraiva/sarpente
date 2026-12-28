/* S@rpente: fluxo das telas. Liga as regras (jogo.c, partida.c) ao vídeo
 * (tela.c) e aos Wiimotes (controle.c). */
#include <stdio.h>
#include <fat.h>
#include <dvm.h>
#include <gccore.h>

#include "config.h"
#include "tela.h"
#include "controle.h"
#include "partida.h"
#include "jogo.h"
#include "som.h"
#include "diario.h"

typedef enum { T_TITULO, T_TROCA, T_JOGO, T_PAUSA, T_RESULTADO, T_RANKING } TelaId;

static const uint32_t COR_JOGADOR[MAX_JOGADORES] = {
    COR_JOGADOR_1, COR_JOGADOR_2, COR_JOGADOR_3, COR_JOGADOR_4
};

static TelaId   tela_atual = T_TITULO;
static int      n_escolhido = 1;       /* jogadores escolhidos no título */
static int      opcao;                 /* item marcado nos menus */

static Partida  partida;
static Cobra    cobra;
static int      jogador_cobra;         /* dono da cobra no campo */
static int      esperando;             /* cobra parada até apertar 2 */
static int      batida_ms;             /* tempo restante mostrando a batida */
static int      campo_cheio;           /* a batida foi, na verdade, campo cheio */
static int      acumulado_ms;          /* tempo acumulado para o próximo passo */
static Musica   musica;

/* ---------- desenho ---------- */

static void bloco(Ponto p, int margem, uint32_t cor)
{
    tela_retangulo(CAMPO_X + p.x * BLOCO_PX + margem, CAMPO_Y + p.y * BLOCO_PX + margem,
                   BLOCO_PX - 2 * margem, BLOCO_PX - 2 * margem, cor);
}

static uint32_t clarear(uint32_t cor)
{
    uint32_t r = (cor >> 16) & 0xFF, g = (cor >> 8) & 0xFF, b = cor & 0xFF;
    r += (255 - r) / 2; g += (255 - g) / 2; b += (255 - b) / 2;
    return (r << 16) | (g << 8) | b;
}

static void desenhar_campo(void)
{
    const int largura = CAMPO_L * BLOCO_PX, altura = CAMPO_A * BLOCO_PX;
    tela_retangulo(0, 0, PAINEL_X, TELA_ALTURA, COR_PAINEL);      /* margem */
    tela_retangulo(CAMPO_X, CAMPO_Y, largura, altura, COR_CAMPO);
    for (int i = 1; i < CAMPO_L; i++)
        tela_retangulo(CAMPO_X + i * BLOCO_PX, CAMPO_Y, 1, altura, COR_GRADE);
    for (int i = 1; i < CAMPO_A; i++)
        tela_retangulo(CAMPO_X, CAMPO_Y + i * BLOCO_PX, largura, 1, COR_GRADE);
    tela_moldura(CAMPO_X - 2, CAMPO_Y - 2, largura + 4, altura + 4, 2, COR_PAREDE);

    if (cobra.tem_comida)
        bloco(cobra.comida, 5, COR_COMIDA);

    int piscando = batida_ms > 0 && !campo_cheio && (batida_ms / 150) % 2 == 0;
    uint32_t cor = piscando ? COR_BATIDA : COR_JOGADOR[jogador_cobra];
    for (int i = cobra.tamanho - 1; i >= 0; i--)
        bloco(cobra.corpo[i], 1, i == 0 ? clarear(cor) : cor);
}

static void desenhar_painel(void)
{
    char linha[48];
    int x = PAINEL_X + 10, y = CAMPO_Y;
    const Jogador *j = &partida.jogador[jogador_cobra];

    tela_retangulo(PAINEL_X, 0, PAINEL_L, TELA_ALTURA, COR_PAINEL);
    tela_texto(x, y, TEXTO_ESCALA, COR_DESTAQUE, "S@rpente");
    y += 40;

    snprintf(linha, sizeof linha, "Jogador %d", jogador_cobra + 1);
    tela_retangulo(x, y + 2, 14, 14, COR_JOGADOR[jogador_cobra]);
    tela_texto(x + 20, y, TEXTO_ESCALA, COR_TEXTO, linha);
    y += 36;

    tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO_FRACO, "Vidas");
    for (int i = 0; i < j->vidas; i++)
        tela_retangulo(x + 72 + i * 20, y + 3, 14, 14, COR_JOGADOR[jogador_cobra]);
    y += 30;

    tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO_FRACO, "Pontos");
    y += 22;
    snprintf(linha, sizeof linha, "%d", j->pontos);
    tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO, linha);
    y += 30;

    tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO_FRACO, "Tamanho");
    y += 22;
    snprintf(linha, sizeof linha, "%d", cobra.tamanho);
    tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO, linha);
    y += 40;

    if (partida.n > 1) {
        tela_texto(x, y, TEXTO_ESCALA, COR_TEXTO_FRACO, "Outros");
        y += 24;
        for (int i = 0; i < partida.n; i++) {
            if (i == jogador_cobra)
                continue;
            tela_retangulo(x, y + 2, 14, 14, COR_JOGADOR[i]);
            snprintf(linha, sizeof linha, "%d", partida.jogador[i].pontos);
            tela_texto(x + 20, y, TEXTO_ESCALA,
                       partida_ainda_joga(&partida, i) ? COR_TEXTO : COR_TEXTO_FRACO, linha);
            y += 24;
        }
    }

    tela_texto(x, TELA_ALTURA - CAMPO_Y - 20, TEXTO_ESCALA, COR_TEXTO_FRACO, "+ pausa");
}

/* Caixa no meio do campo com até 3 linhas. */
static void aviso(const char *l1, const char *l2, const char *l3, uint32_t cor1)
{
    int cx = PAINEL_X / 2, cy = TELA_ALTURA / 2;
    tela_caixa(cx, cy, 400, 120, COR_CAIXA, COR_PAREDE);
    const char *l[3] = { l1, l2, l3 };
    for (int i = 0; i < 3; i++) {
        if (!l[i]) continue;
        int w = tela_largura_texto(TEXTO_ESCALA, l[i]);
        tela_texto(cx - w / 2, cy - 44 + i * 30, TEXTO_ESCALA, i == 0 ? cor1 : COR_TEXTO, l[i]);
    }
}

static void menu(int cx, int y, const char *const itens[], int n)
{
    for (int i = 0; i < n; i++) {
        char linha[64];
        snprintf(linha, sizeof linha, i == opcao ? "> %s <" : "  %s  ", itens[i]);
        int w = tela_largura_texto(TEXTO_ESCALA, linha);
        tela_texto(cx - w / 2, y + i * 32, TEXTO_ESCALA, i == opcao ? COR_DESTAQUE : COR_TEXTO, linha);
    }
}

/* Move a marcação de um menu com o direcional (cima/baixo). */
static void navegar(unsigned b, int n)
{
    if (b & BOTAO_CIMA)  { opcao = (opcao + n - 1) % n; som_tocar(SOM_MENU); }
    if (b & BOTAO_BAIXO) { opcao = (opcao + 1) % n;     som_tocar(SOM_MENU); }
}

/* ---------- fluxo ---------- */

static void nova_cobra(void)
{
    cobra_iniciar(&cobra, tela_tempo_ms() * 2654435761u + 1);
    jogador_cobra = partida.vez;
    partida_registrar_tamanho(&partida, cobra.tamanho);
    esperando = 1;
    batida_ms = 0;
    campo_cheio = 0;
    acumulado_ms = 0;
    musica_iniciar(&musica);         /* cada vida começa a música do início */
}

/* Toca as notas da música que caem no próximo quadro, no andamento da cobra. */
static void tocar_musica(int dt)
{
    EventoMusica ev[8];
    int n = musica_avancar(&musica, dt, musica_bpm(cobra.velocidade), ev, 8);
    for (int i = 0; i < n; i++)
        som_nota(&ev[i]);
}

static void nova_partida(void)
{
    partida_iniciar(&partida, n_escolhido);
    nova_cobra();
    tela_atual = partida.n > 1 ? T_TROCA : T_JOGO;
}

/* A vez da cobra acabou e a batida já foi mostrada: decide a próxima tela. */
static void depois_da_batida(void)
{
    opcao = 0;
    if (partida.vez < 0) {
        tela_atual = partida.n > 1 ? T_RANKING : T_RESULTADO;
        som_tocar(SOM_FIM);
    } else if (partida.vez != jogador_cobra) {
        nova_cobra();
        tela_atual = T_TROCA;
        som_tocar(SOM_TROCA);
    } else
        nova_cobra();               /* mesmo jogador: nova vida no campo */
}

static void tela_titulo(unsigned b)
{
    char linha[32];
    if (b & BOTAO_ESQUERDA && n_escolhido > 1)             { n_escolhido--; som_tocar(SOM_MENU); }
    if (b & BOTAO_DIREITA  && n_escolhido < MAX_JOGADORES) { n_escolhido++; som_tocar(SOM_MENU); }
    if (b & BOTAO_2) {
        som_tocar(SOM_CONFIRMAR);
        nova_partida();
        return;
    }

    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(110, TITULO_ESCALA, COR_DESTAQUE, "S@rpente");
    snprintf(linha, sizeof linha, "Jogadores:  < %d >", n_escolhido);
    tela_texto_centralizado(250, TEXTO_ESCALA, COR_TEXTO, linha);
    tela_texto_centralizado(330, TEXTO_ESCALA, COR_TEXTO_FRACO, "2 começa   HOME sai");
}

static void tela_jogo(unsigned b, int dt)
{
    if (batida_ms > 0) {
        batida_ms -= dt;
        if (batida_ms <= 0) {
            depois_da_batida();
            if (tela_atual != T_JOGO)
                return;
        }
    } else if (b & BOTAO_MAIS) {
        opcao = 0;
        tela_atual = T_PAUSA;
        som_calar_musica();
        som_tocar(SOM_PAUSA);
        return;
    } else if (esperando) {
        if (b & BOTAO_2) {
            som_tocar(SOM_CONFIRMAR);
            esperando = 0;
            acumulado_ms = 0;
        }
    } else {
        if (b & BOTAO_CIMA)     cobra_comando(&cobra, DIR_CIMA);
        if (b & BOTAO_BAIXO)    cobra_comando(&cobra, DIR_BAIXO);
        if (b & BOTAO_ESQUERDA) cobra_comando(&cobra, DIR_ESQUERDA);
        if (b & BOTAO_DIREITA)  cobra_comando(&cobra, DIR_DIREITA);

        tocar_musica(dt);

        acumulado_ms += dt;
        while (acumulado_ms >= cobra_intervalo_ms(&cobra)) {
            acumulado_ms -= cobra_intervalo_ms(&cobra);
            ResultadoPasso r = cobra_passo(&cobra);
            if (r == PASSO_COMEU)       som_tocar(SOM_COMER);
            if (r == PASSO_BATEU)       som_tocar(SOM_BATER);
            if (r == PASSO_CAMPO_CHEIO) som_tocar(SOM_CAMPO_CHEIO);
            if (jogo_aplicar_passo(&partida, &cobra, r)) {
                som_calar_musica();
                campo_cheio = (r == PASSO_CAMPO_CHEIO);
                batida_ms = BATIDA_MS;
                break;
            }
        }
    }

    tela_limpar(COR_FUNDO);
    desenhar_campo();
    desenhar_painel();

    if (batida_ms > 0 && campo_cheio)
        aviso("Campo cheio!", "+1.000 pontos", NULL, COR_DESTAQUE);
    else if (esperando && batida_ms <= 0) {
        char l1[32];
        const Jogador *j = &partida.jogador[jogador_cobra];
        if (j->vidas == VIDAS_INICIAIS && j->pontos == 0)
            snprintf(l1, sizeof l1, "Jogador %d", jogador_cobra + 1);
        else if (j->vidas == 1)
            snprintf(l1, sizeof l1, "Última vida!");
        else
            snprintf(l1, sizeof l1, "Restam %d vidas", j->vidas);
        aviso(l1, "Aperte 2 para começar", NULL, COR_JOGADOR[jogador_cobra]);
    }
}

static void vidas_em_quadrados(int cx, int y, int vidas, uint32_t cor)
{
    int largura = vidas * 24 - 8;
    for (int i = 0; i < vidas; i++)
        tela_retangulo(cx - largura / 2 + i * 24, y, 16, 16, cor);
}

static void tela_troca(unsigned b)
{
    char linha[48];
    if (b & BOTAO_2) {
        som_tocar(SOM_CONFIRMAR);
        esperando = 0;              /* já confirmou aqui: a cobra sai andando */
        tela_atual = T_JOGO;
        return;
    }

    const Jogador *j = &partida.jogador[jogador_cobra];
    uint32_t cor = COR_JOGADOR[jogador_cobra];
    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(80, TEXTO_ESCALA, COR_TEXTO_FRACO, "Agora joga");
    snprintf(linha, sizeof linha, "Jogador %d", jogador_cobra + 1);
    tela_texto_centralizado(120, 5, cor, linha);
    tela_retangulo(TELA_LARGURA / 2 - 60, 190, 120, 12, cor);

    snprintf(linha, sizeof linha, "Pontos: %d", j->pontos);
    tela_texto_centralizado(240, TEXTO_ESCALA, COR_TEXTO, linha);
    tela_texto_centralizado(280, TEXTO_ESCALA, COR_TEXTO, "Vidas");
    vidas_em_quadrados(TELA_LARGURA / 2, 308, j->vidas, cor);

    tela_texto_centralizado(380, TEXTO_ESCALA, COR_TEXTO_FRACO, "Passe o Wiimote e aperte 2");
}

static void tela_ranking(unsigned b)
{
    static const char *const itens[] = { "Nova partida", "Título" };
    char linha[48];
    navegar(b, 2);
    if (b & BOTAO_1) {
        som_tocar(SOM_MENU);
        tela_atual = T_TITULO;
        return;
    }
    if (b & BOTAO_2) {
        som_tocar(SOM_CONFIRMAR);
        if (opcao == 0) nova_partida();
        else            tela_atual = T_TITULO;
        return;
    }

    Classificado c[MAX_JOGADORES];
    int n = partida_ranking(&partida, c);

    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(36, 4, COR_DESTAQUE, "Classificação");

    int x0 = 70, y = 120;
    tela_texto(x0,       y - 34, TEXTO_ESCALA, COR_TEXTO_FRACO, "Lugar");
    tela_texto(x0 + 90,  y - 34, TEXTO_ESCALA, COR_TEXTO_FRACO, "Jogador");
    tela_texto(x0 + 260, y - 34, TEXTO_ESCALA, COR_TEXTO_FRACO, "Pontos");
    tela_texto(x0 + 380, y - 34, TEXTO_ESCALA, COR_TEXTO_FRACO, "Cobra");
    for (int i = 0; i < n; i++, y += 40) {
        const Jogador *j = &partida.jogador[c[i].jogador];
        uint32_t cor = COR_JOGADOR[c[i].jogador];
        snprintf(linha, sizeof linha, "%dº", c[i].posicao);
        tela_texto(x0 + 12, y, TEXTO_ESCALA, c[i].posicao == 1 ? COR_DESTAQUE : COR_TEXTO, linha);
        tela_retangulo(x0 + 90, y + 2, 16, 16, cor);
        snprintf(linha, sizeof linha, "Jogador %d", c[i].jogador + 1);
        tela_texto(x0 + 114, y, TEXTO_ESCALA, cor, linha);
        snprintf(linha, sizeof linha, "%d", j->pontos);
        tela_texto(x0 + 260, y, TEXTO_ESCALA, COR_TEXTO, linha);
        snprintf(linha, sizeof linha, "%d", j->maior_tamanho);
        tela_texto(x0 + 380, y, TEXTO_ESCALA, COR_TEXTO, linha);
        if (j->encerrou)
            tela_texto(x0 + 440, y, TEXTO_ESCALA, COR_DESTAQUE, "cheio!");
    }
    menu(TELA_LARGURA / 2, 330, itens, 2);
}

static void tela_pausa(unsigned b)
{
    static const char *const itens[] = { "Continuar", "Sair para o título" };
    navegar(b, 2);
    if ((b & BOTAO_1) || (b & BOTAO_MAIS) || ((b & BOTAO_2) && opcao == 0)) {
        som_tocar(SOM_PAUSA);
        tela_atual = T_JOGO;
        return;
    }
    if ((b & BOTAO_2) && opcao == 1) {
        som_tocar(SOM_CONFIRMAR);
        tela_atual = T_TITULO;
        return;
    }

    tela_limpar(COR_FUNDO);
    desenhar_campo();
    desenhar_painel();
    tela_caixa(PAINEL_X / 2, TELA_ALTURA / 2, 400, 170, COR_CAIXA, COR_PAREDE);
    tela_texto(PAINEL_X / 2 - tela_largura_texto(TEXTO_ESCALA, "Pausa") / 2,
               TELA_ALTURA / 2 - 62, TEXTO_ESCALA, COR_DESTAQUE, "Pausa");
    menu(PAINEL_X / 2, TELA_ALTURA / 2 - 18, itens, 2);
}

static void tela_resultado(unsigned b)
{
    static const char *const itens[] = { "Nova partida", "Título" };
    char linha[48];
    navegar(b, 2);
    if (b & BOTAO_1) {
        som_tocar(SOM_MENU);
        tela_atual = T_TITULO;
        return;
    }
    if (b & BOTAO_2) {
        som_tocar(SOM_CONFIRMAR);
        if (opcao == 0) nova_partida();
        else            tela_atual = T_TITULO;
        return;
    }

    const Jogador *j = &partida.jogador[0];
    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(60, 4, COR_DESTAQUE, "Fim de jogo");
    tela_retangulo(TELA_LARGURA / 2 - 7, 140, 14, 14, COR_JOGADOR[0]);
    tela_texto_centralizado(170, TEXTO_ESCALA, COR_TEXTO, "Jogador 1");
    snprintf(linha, sizeof linha, "Pontos: %d", j->pontos);
    tela_texto_centralizado(210, TEXTO_ESCALA, COR_TEXTO, linha);
    snprintf(linha, sizeof linha, "Maior cobra: %d", j->maior_tamanho);
    tela_texto_centralizado(240, TEXTO_ESCALA, COR_TEXTO, linha);
    if (j->encerrou)
        tela_texto_centralizado(270, TEXTO_ESCALA, COR_DESTAQUE, "Encheu o campo!");
    menu(TELA_LARGURA / 2, 330, itens, 2);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    /* No Wii de verdade a GRRLIB_Init travava (tela preta) quando era a
       primeira a mexer no vídeo. Com esta preparação antes (vídeo, cartão,
       Wiimotes, som, discos, GX e FreeType, na mesma ordem do diagnóstico
       que funcionou), o jogo abre. O diário grava os passos em log.txt. */
    diario_tela();
    diario("1 cartao SD (fatInitDefault)");
    int sd = fatInitDefault();
    diario("  cartao SD: %s", sd ? "ok" : "falhou");
    diario("2 Wiimotes (WPAD_Init)");
    controle_iniciar();
    diario("3 som (AESND)");
    som_iniciar();
    /* Os passos da GRRLIB_Init que só existem no console de verdade. */
    diario("4 formato da tela (CONF_GetAspectRatio)");
    int aspecto = CONF_GetAspectRatio();
    diario("  formato: %s", aspecto == CONF_ASPECT_16_9 ? "16:9" : "4:3");
    diario("5 registrador do Wii U (0xCD8005A0)");
    unsigned reg = *(volatile u32 *)0xCD8005A0;
    diario("  valor: %08X (%s)", reg, (reg >> 16) == 0xCAFE ? "Wii U" : "Wii");
    diario("6 discos SD/USB (dvmInitDefault)");
    int discos = dvmInitDefault();
    diario("  discos: %s", discos ? "ok" : "falhou");
    diario_testar_video();
    diario("11 graficos (GRRLIB_Init) em 5 segundos...");
    diario_esperar(5);
    diario_fim_tela();
    if (tela_iniciar() != 0) {
        diario("main: tela falhou, saindo");
        return 1;
    }
    diario("main: laço principal");

    uint32_t antes = tela_tempo_ms();
    unsigned quadros = 0;
    int ultima_tela = -1, ultimo_jogador = -1;
    for (;;) {
        quadros++;
        if (quadros <= 3)
            diario("main: quadro %u", quadros);
        if ((int)tela_atual != ultima_tela || jogador_cobra != ultimo_jogador) {
            static const char *nomes[] = { "titulo", "troca", "jogo", "pausa", "resultado", "ranking" };
            diario("quadro %u: tela %s, jogador %d, jogadores %d", quadros, nomes[tela_atual],
                   jogador_cobra + 1, partida.n);
            ultima_tela = (int)tela_atual;
            ultimo_jogador = jogador_cobra;
        }
        uint32_t agora = tela_tempo_ms();
        int dt = (int)(agora - antes);
        antes = agora;
        if (dt > PASSO_MAX_MS) dt = PASSO_MAX_MS;

        controle_atualizar();
        if (controle_apertou_qualquer() & BOTAO_HOME)
            break;

        /* Nos menus vale qualquer Wiimote; no jogo, o do jogador da vez. */
        unsigned b = (tela_atual == T_JOGO || tela_atual == T_PAUSA || tela_atual == T_TROCA)
                   ? controle_apertou(jogador_cobra)
                   : controle_apertou_qualquer();

        /* Quem troca de tela retorna sem desenhar; a tela nova desenha o
           quadro no mesmo ciclo, sem botões. */
        for (int vez = 0; vez < 3; vez++) {
            TelaId antes_tela = tela_atual;
            switch (tela_atual) {
            case T_TITULO:    tela_titulo(b);     break;
            case T_TROCA:     tela_troca(b);      break;
            case T_RANKING:   tela_ranking(b);    break;
            case T_JOGO:      tela_jogo(b, dt);   break;
            case T_PAUSA:     tela_pausa(b);      break;
            case T_RESULTADO: tela_resultado(b);  break;
            }
            if (tela_atual == antes_tela)
                break;
            b = 0;
            dt = 0;
        }
        tela_mostrar();
    }

    som_encerrar();
    tela_encerrar();
    return 0;
}
