#!/usr/bin/env bash
# Compila o S@rpente na VPS e traz o .dol e o .elf para sarpente/build/.
#
# Uso (Git Bash ou PowerShell):  bash sarpente/compilar.sh
#
# Usa o ssh/scp do OpenSSH do Windows, que lê a chave do ssh-agent do Windows.
# O container roda só durante a compilação: sem rede, sem portas, 1 CPU e 1 GB.
set -euo pipefail

HOST=devsaraiva
REMOTO=/docker/jogo-wii/sarpente
# Imagem fixa de maio/2025 (gcc 15.1, libogc 2.11.0). A de nov/2026 (gcc 16,
# libogc 3.2.1) gerava um jogo que funcionava no Dolphin mas quebrava no Wii.
IMAGEM=devkitpro/devkitppc:20250527
GRRLIB=/docker/jogo-wii/grrlib/instalado-2025  # GRRLIB v4.6.1 compilada com essa imagem (ver README)

AQUI="$(cd "$(dirname "$0")" && pwd)"

if [ -x /c/Windows/System32/OpenSSH/ssh.exe ]; then
    SSH=/c/Windows/System32/OpenSSH/ssh.exe
    SCP=/c/Windows/System32/OpenSSH/scp.exe
else
    SSH=ssh
    SCP=scp
fi
SSH_OPC=(-o BatchMode=yes -o ConnectTimeout=15)

echo "==> Enviando o código para $HOST:$REMOTO"
tar -C "$AQUI" -cf - Makefile source \
  | "$SSH" "${SSH_OPC[@]}" "$HOST" \
      "mkdir -p '$REMOTO' && cd '$REMOTO' && rm -rf source Makefile && tar -xf -"

echo "==> Compilando (docker run --rm --cpus 1 --memory 1g --network none)"
"$SSH" "${SSH_OPC[@]}" "$HOST" \
  "test -f '$GRRLIB/lib/libgrrlib.a' || { echo 'GRRLIB não encontrada em $GRRLIB (ver README)'; exit 1; }; \
   cd '$REMOTO' && docker run --rm --cpus 1 --memory 1g --network none \
     -v '$REMOTO':/projeto -v '$GRRLIB':/grrlib:ro -w /projeto $IMAGEM make"

echo "==> Trazendo os binários para $AQUI/build/"
mkdir -p "$AQUI/build"
"$SCP" "${SSH_OPC[@]}" -q "$HOST:$REMOTO/sarpente.dol" "$HOST:$REMOTO/sarpente.elf" "$(cygpath -w "$AQUI/build" 2>/dev/null || echo "$AQUI/build")"

echo "==> Montando a pasta do Homebrew Channel em build/apps/sarpente/"
APP="$AQUI/build/apps/sarpente"
mkdir -p "$APP"
cp "$AQUI/build/sarpente.dol" "$APP/boot.dol"
cp "$AQUI/hbc/meta.xml" "$AQUI/hbc/icon.png" "$APP/"

ls -l "$AQUI/build" "$APP"
echo "==> Pronto: build/sarpente.dol e build/apps/sarpente/ (copie a pasta sarpente para apps/ no cartão)"
