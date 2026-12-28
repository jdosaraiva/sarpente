#include "controle.h"
#include "diario.h"

#include <gccore.h>
#include <wiiuse/wpad.h>

#define MAX_WIIMOTES 4

static unsigned apertados[MAX_WIIMOTES];
static int      conectado[MAX_WIIMOTES];
/* Converte os botões do Wiimote deitado (botões 1 e 2 à direita):
 * o direcional gira 90 graus. */
static unsigned traduzir(u32 b)
{
    unsigned r = 0;
    if (b & WPAD_BUTTON_RIGHT) r |= BOTAO_CIMA;
    if (b & WPAD_BUTTON_LEFT)  r |= BOTAO_BAIXO;
    if (b & WPAD_BUTTON_UP)    r |= BOTAO_ESQUERDA;
    if (b & WPAD_BUTTON_DOWN)  r |= BOTAO_DIREITA;
    if (b & WPAD_BUTTON_1)     r |= BOTAO_1;
    if (b & WPAD_BUTTON_2)     r |= BOTAO_2;
    if (b & WPAD_BUTTON_PLUS)  r |= BOTAO_MAIS;
    if (b & WPAD_BUTTON_HOME)  r |= BOTAO_HOME;
    return r;
}

void controle_iniciar(void)
{
    diario("controle: WPAD_Init");
    WPAD_Init();
    diario("controle: pronto");
}

void controle_atualizar(void)
{
    WPAD_ScanPads();
    for (int i = 0; i < MAX_WIIMOTES; i++) {
        u32 tipo;
        conectado[i] = (WPAD_Probe(i, &tipo) == WPAD_ERR_NONE);
        apertados[i] = conectado[i] ? traduzir(WPAD_ButtonsDown(i)) : 0;
    }
}

unsigned controle_apertou(int jogador)
{
    if (jogador >= 0 && jogador < MAX_WIIMOTES && conectado[jogador])
        return apertados[jogador];
    for (int i = 0; i < MAX_WIIMOTES; i++)
        if (conectado[i])
            return apertados[i];
    return 0;
}

unsigned controle_apertou_qualquer(void)
{
    unsigned r = 0;
    for (int i = 0; i < MAX_WIIMOTES; i++)
        r |= apertados[i];
    return r;
}
