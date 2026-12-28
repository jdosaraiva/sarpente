#!/usr/bin/env bash
# Roda os testes das regras na VPS, com o gcc comum da imagem (sem nada do Wii).
#
# Uso:  bash sarpente/testar.sh
# Com um gcc no PC, também dá:  make -C sarpente/tests
set -euo pipefail

HOST=devsaraiva
REMOTO=/docker/jogo-wii/sarpente
IMAGEM=devkitpro/devkitppc:latest   # os testes usam o gcc do PC, que só esta imagem tem

AQUI="$(cd "$(dirname "$0")" && pwd)"

if [ -x /c/Windows/System32/OpenSSH/ssh.exe ]; then
    SSH=/c/Windows/System32/OpenSSH/ssh.exe
else
    SSH=ssh
fi
SSH_OPC=(-o BatchMode=yes -o ConnectTimeout=15)

echo "==> Enviando o código para $HOST:$REMOTO"
tar -C "$AQUI" -cf - Makefile source tests \
  | "$SSH" "${SSH_OPC[@]}" "$HOST" \
      "mkdir -p '$REMOTO' && cd '$REMOTO' && rm -rf source tests Makefile && tar -xf -"

echo "==> Testando as regras"
"$SSH" "${SSH_OPC[@]}" "$HOST" \
  "docker run --rm --cpus 1 --memory 1g --network none -e ASAN_OPTIONS=detect_leaks=0 \
     -v '$REMOTO':/projeto -w /projeto/tests $IMAGEM bash -c 'make -s clean && make -s'"
