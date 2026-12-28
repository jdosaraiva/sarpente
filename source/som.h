/* Toca os efeitos sonoros e as notas da música no Wii (aesnd da libogc).
 * Reaproveitável no S@rnentos. */
#ifndef SOM_H
#define SOM_H

#include "efeitos.h"
#include "musica.h"

void som_iniciar(void);     /* gera todos os sons uma vez e liga o áudio */
void som_tocar(Som s);      /* não espera: toca por cima do que já está tocando */

/* Música: cada instrumento tem a sua voz; uma nota nova corta a anterior. */
void som_nota(const EventoMusica *e);
void som_calar_musica(void);

void som_encerrar(void);

#endif
