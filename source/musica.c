#include "musica.h"
#include "config.h"

#include <math.h>

/* Partitura original, em colcheias. Números MIDI (60 = dó central); 0 = pausa.
   Acordes: C | F | C Am | F G C G. */
static const unsigned char melodia[MUSICA_PASSOS] = {
    76,  0, 79, 76,  74,  0, 72,  0,      /* mi . sol mi  ré . dó .  */
    74, 76, 79,  0,  81,  0, 79,  0,      /* ré mi sol .  lá . sol . */
    76,  0, 79, 76,  74,  0, 72, 74,      /* mi . sol mi  ré . dó ré */
    76,  0, 74,  0,  72,  0,  0,  0,      /* mi . ré .    dó . . .   */
};

static const unsigned char baixo[MUSICA_PASSOS] = {
    48,  0, 43,  0,  48,  0, 43,  0,      /* C3 G2 C3 G2 */
    41,  0, 48,  0,  41,  0, 43,  0,      /* F2 C3 F2 G2 */
    48,  0, 43,  0,  45,  0, 40,  0,      /* C3 G2 A2 E2 */
    41,  0, 43,  0,  48,  0, 43,  0,      /* F2 G2 C3 G2 */
};

static float freq_midi(int nota)
{
    return 440.0f * powf(2.0f, (float)(nota - 69) / 12.0f);
}

void musica_iniciar(Musica *m)
{
    m->passo = 0;
    m->ms_ate_passo = 0.0;
}

int musica_bpm(int velocidade)
{
    return MUSICA_BPM * velocidade / VEL_INICIAL;
}

int musica_avancar(Musica *m, int janela_ms, int bpm, EventoMusica *saida, int max)
{
    int n = 0;
    if (bpm <= 0 || janela_ms <= 0)
        return 0;

    double ms_passo = 60000.0 / bpm / 2.0;          /* colcheia */
    double t = m->ms_ate_passo;

    while (t < janela_ms) {
        int p = m->passo;
        if (melodia[p] && n < max) {
            saida[n].instrumento = INSTR_MELODIA;
            saida[n].freq = freq_midi(melodia[p]);
            saida[n].atraso_ms = (int)t;
            n++;
        }
        if (baixo[p] && n < max) {
            saida[n].instrumento = INSTR_BAIXO;
            saida[n].freq = freq_midi(baixo[p]);
            saida[n].atraso_ms = (int)t;
            n++;
        }
        m->passo = (p + 1) % MUSICA_PASSOS;
        t += ms_passo;
    }
    m->ms_ate_passo = t - janela_ms;
    return n;
}
