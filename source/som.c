#include "som.h"
#include "config.h"
#include "diario.h"

#include <gccore.h>
/* O próprio aesndlib.h converte tipos de callback; com -Wextra isso vira aviso. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#include <aesndlib.h>
#pragma GCC diagnostic pop
#include <malloc.h>

static int16_t *amostras[N_SONS];
static u32      bytes[N_SONS];
static AESNDPB *vozes[SOM_VOZES];
static AESNDPB *voz_melodia, *voz_baixo;
static int      proxima;
static int      ligado;

void som_iniciar(void)
{
    diario("som: AESND_Init");
    AESND_Init();
    diario("som: gerando efeitos");

    for (int s = 0; s < N_SONS; s++) {
        int n = efeitos_amostras((Som)s);
        /* O DSP lê direto da memória: buffer alinhado em 32 bytes e
           tirado do cache antes de tocar. */
        amostras[s] = memalign(32, (size_t)n * sizeof(int16_t));
        if (!amostras[s])
            continue;
        efeitos_gerar((Som)s, amostras[s]);
        bytes[s] = (u32)n * sizeof(int16_t);
        DCFlushRange(amostras[s], bytes[s]);
    }

    diario("som: alocando vozes");
    for (int i = 0; i < SOM_VOZES; i++)
        vozes[i] = AESND_AllocateVoice(NULL);
    voz_melodia = AESND_AllocateVoice(NULL);
    voz_baixo = AESND_AllocateVoice(NULL);

    diario("som: AESND_Pause(false)");
    AESND_Pause(false);
    ligado = 1;
    diario("som: pronto");
}

void som_tocar(Som s)
{
    if (!ligado || (int)s < 0 || (int)s >= N_SONS || !amostras[s])
        return;
    AESNDPB *v = vozes[proxima];
    proxima = (proxima + 1) % SOM_VOZES;
    if (!v)
        return;
    AESND_SetVoiceStop(v, true);
    AESND_SetVoiceVolume(v, SOM_VOLUME, SOM_VOLUME);
    AESND_PlayVoice(v, VOICE_MONO16, amostras[s], bytes[s], SOM_TAXA, 0, false);
}

void som_nota(const EventoMusica *e)
{
    int melodia = (e->instrumento == INSTR_MELODIA);
    AESNDPB *v = melodia ? voz_melodia : voz_baixo;
    Som s = melodia ? SOM_INSTR_MELODIA : SOM_INSTR_BAIXO;
    float base = melodia ? EFEITOS_BASE_MELODIA : EFEITOS_BASE_BAIXO;
    if (!ligado || !v || !amostras[s])
        return;

    /* Outra nota = a mesma gravação tocada mais rápido ou mais devagar.
       O atraso da aesnd é em milissegundos: a nota cai na hora certa
       mesmo entre dois quadros. */
    AESND_SetVoiceStop(v, true);
    AESND_SetVoiceVolume(v, MUSICA_VOLUME, MUSICA_VOLUME);
    AESND_PlayVoice(v, VOICE_MONO16, amostras[s], bytes[s],
                    SOM_TAXA * e->freq / base, (u32)e->atraso_ms, false);
}

void som_calar_musica(void)
{
    if (!ligado)
        return;
    if (voz_melodia) AESND_SetVoiceStop(voz_melodia, true);
    if (voz_baixo)   AESND_SetVoiceStop(voz_baixo, true);
}

void som_encerrar(void)
{
    if (!ligado)
        return;
    AESND_Pause(true);
    for (int i = 0; i < SOM_VOZES; i++)
        if (vozes[i])
            AESND_FreeVoice(vozes[i]);
    if (voz_melodia) AESND_FreeVoice(voz_melodia);
    if (voz_baixo)   AESND_FreeVoice(voz_baixo);
    ligado = 0;
}
