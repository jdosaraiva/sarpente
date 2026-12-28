# Testes das regras com o gcc comum do sistema (nada do Wii).
#   make -C tests
CC      ?= gcc
CFLAGS  := -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I../source
LDLIBS  := -lm

FONTES  := testes.c ../source/jogo.c ../source/partida.c ../source/efeitos.c ../source/musica.c

.PHONY: testar clean
testar: testes
	./testes

testes: $(FONTES) ../source/jogo.h ../source/partida.h ../source/efeitos.h ../source/musica.h ../source/config.h
	$(CC) $(CFLAGS) -o $@ $(FONTES) $(LDLIBS)

clean:
	rm -f testes
