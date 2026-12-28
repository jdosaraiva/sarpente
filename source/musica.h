/* Sequenciador da música: diz QUANDO tocar cada nota, no andamento pedido.
 * C puro, sem nada do Wii: compila e é testado no PC. */
#ifndef MUSICA_H
#define MUSICA_H

typedef enum { INSTR_MELODIA, INSTR_BAIXO } Instrumento;

typedef struct {
    Instrumento instrumento;
    float       freq;          /* Hz */
    int         atraso_ms;     /* a partir de agora */
} EventoMusica;

typedef struct {
    int    passo;              /* próximo passo da partitura (colcheias) */
    double ms_ate_passo;       /* quanto falta para ele */
} Musica;

#define MUSICA_PASSOS 32       /* comprimento do loop, em colcheias */

void musica_iniciar(Musica *m);   /* volta ao começo */

/* Avança `janela_ms` no andamento `bpm` e devolve as notas que caem nessa
   janela, com o atraso de cada uma desde o início dela. Retorna quantas. */
int musica_avancar(Musica *m, int janela_ms, int bpm, EventoMusica *saida, int max);

/* Andamento para a velocidade da cobra (décimos de bloco por segundo). */
int musica_bpm(int velocidade);

#endif
