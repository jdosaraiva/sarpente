"""Gera hbc/icon.png (128 x 48, o tamanho do Homebrew Channel) com a fonte do jogo.

Lê os glifos direto de source/fonte.c, para o ícone usar as mesmas letras da tela.
Só usa a biblioteca padrão do Python.

Uso:  python hbc/gerar_icone.py
"""
import re
import struct
import zlib
from pathlib import Path

AQUI = Path(__file__).resolve().parent
FONTE_C = AQUI.parent / "source" / "fonte.c"
SAIDA = AQUI / "icon.png"

L, A = 128, 48
FUNDO = (0x10, 0x18, 0x20)
CAMPO = (0x18, 0x24, 0x30)
PAREDE = (0x60, 0x70, 0x80)
VERDE = (0x50, 0xD0, 0x60)
COBRA = (0x40, 0xC0, 0x40)
CABECA = (0xA0, 0xE0, 0xA0)
COMIDA = (0xFF, 0x8C, 0x1A)


def ler_glifos():
    """Mapeia cada caractere ASCII da tabela de fonte.c para suas 8 linhas."""
    texto = FONTE_C.read_text(encoding="utf-8")
    glifos = {}
    for m in re.finditer(r'/\* (.) \*/ G\(((?:"[.#]{5}",?){8})\)', texto):
        linhas = re.findall(r'"([.#]{5})"', m.group(2))
        glifos[m.group(1)] = linhas
    return glifos


def main():
    img = [[FUNDO for _ in range(L)] for _ in range(A)]

    def ret(x, y, w, h, cor):
        for yy in range(max(0, y), min(A, y + h)):
            for xx in range(max(0, x), min(L, x + w)):
                img[yy][xx] = cor

    # Moldura
    ret(0, 0, L, 2, PAREDE); ret(0, A - 2, L, 2, PAREDE)
    ret(0, 0, 2, A, PAREDE); ret(L - 2, 0, 2, A, PAREDE)
    ret(2, 2, L - 4, A - 4, CAMPO)

    # Título com a fonte do jogo, escala 2 (células de 6 x 10 pontos)
    glifos = ler_glifos()
    titulo = "S@rpente"
    escala = 2
    largura = len(titulo) * 6 * escala
    x0 = (L - largura) // 2 + escala // 2
    y0 = 4
    for i, ch in enumerate(titulo):
        for ly, linha in enumerate(glifos[ch]):
            for lx, c in enumerate(linha):
                if c == "#":
                    ret(x0 + (i * 6 + lx) * escala, y0 + ly * escala, escala, escala, VERDE)

    # Cobrinha em blocos de 6 pontos, indo em direção à comida
    bloco = 6
    corpo = [(4, 6), (5, 6), (6, 6), (7, 6), (8, 6), (8, 5), (9, 5), (10, 5), (11, 5)]
    for n, (bx, by) in enumerate(corpo):
        cor = CABECA if n == len(corpo) - 1 else COBRA
        ret(bx * bloco + 1, by * bloco + 1, bloco - 1, bloco - 1, cor)
    ret(15 * bloco + 1, 5 * bloco + 1, bloco - 2, bloco - 2, COMIDA)

    # PNG RGB de 8 bits, sem bibliotecas externas
    cru = b"".join(b"\x00" + bytes(c for px in linha for c in px) for linha in img)

    def pedaco(tipo, dados):
        bloco = tipo + dados
        return struct.pack(">I", len(dados)) + bloco + struct.pack(">I", zlib.crc32(bloco) & 0xFFFFFFFF)

    png = (b"\x89PNG\r\n\x1a\n"
           + pedaco(b"IHDR", struct.pack(">IIBBBBB", L, A, 8, 2, 0, 0, 0))
           + pedaco(b"IDAT", zlib.compress(cru, 9))
           + pedaco(b"IEND", b""))
    SAIDA.write_bytes(png)
    print(f"{SAIDA} ({L}x{A}, {len(png)} bytes, {len(glifos)} glifos lidos)")


if __name__ == "__main__":
    main()
