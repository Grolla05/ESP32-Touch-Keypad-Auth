#!/usr/bin/env python3
"""
oled_preview.py — gera PNGs ilustrativos da tela OLED (128x64) do teclado touch,
reproduzindo o layout de desenhar() no .ino (mesmas posições em pixels).
Fonte aproximada (Consolas/DejaVu Mono), não é a fonte 5x7 da Adafruit GFX.

Uso: python tools/oled_preview.py [pasta_saida]   (padrão: docs/prints)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ESCALA = 4
K = 2  # desenha em 2x para os glifos ficarem legíveis
FONTES = ["C:/Windows/Fonts/consola.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"]


def fonte(px):
    for f in FONTES:
        if os.path.isfile(f):
            return ImageFont.truetype(f, px)
    return ImageFont.load_default()


P, G = fonte(9 * K), fonte(17 * K)  # textSize 1 (6x8) e 2 (12x16)


def txt(d, x, y, s, grande=False):
    d.text((x * K, (y - (2 if grande else 1)) * K), s, font=G if grande else P, fill=1)


def cabecalho(d, wifi=True, fila=0):
    txt(d, 0, 0, "TECLADO TOUCH")
    txt(d, 92, 0, "WiFi" if wifi else "----")
    if fila:
        txt(d, 122, 0, str(fila))
    d.line((0, 10 * K, 127 * K, 10 * K), fill=1, width=K)


def barras(d, leituras, bases, tocado=-1):
    # Igual a desenhaBarras(): altura = leitura/base, linha = limiar (75%).
    y0, alt, larg = 63, 14, 18
    for i, (l, b) in enumerate(zip(leituras, bases)):
        x = 2 + i * 21
        h = min(alt, l * alt // b)
        caixa = (x * K, (y0 - h) * K, (x + larg) * K - 1, y0 * K)
        if i == tocado:
            d.rectangle(caixa, fill=1)
        else:
            d.rectangle(caixa, outline=1, width=K)
        yl = y0 - int(b * 0.75) * alt // b
        d.line(((x - 1) * K, yl * K, (x + larg + 1) * K, yl * K), fill=1, width=K)


def finaliza(img):
    grande = img.convert("RGB").resize((128 * ESCALA, 64 * ESCALA), Image.NEAREST)
    px = grande.load()
    for y in range(grande.height):
        for x in range(grande.width):
            px[x, y] = (120, 200, 255) if px[x, y][0] else (8, 10, 18)
    moldura = Image.new("RGB", (grande.width + 32, grande.height + 32), (30, 30, 30))
    moldura.paste(grande, (16, 16))
    return moldura


def nova():
    img = Image.new("1", (128 * K, 64 * K), 0)
    d = ImageDraw.Draw(img)
    d.fontmode = "1"
    return img, d


BASES = [78, 82, 75, 80, 70, 72]


def digitando():
    img, d = nova()
    cabecalho(d)
    txt(d, 0, 16, "Senha: ")
    txt(d, 42, 16, "***", grande=True)
    txt(d, 0, 36, "1-4 digitos <apaga #OK")
    barras(d, [77, 40, 74, 80, 70, 71], BASES, tocado=1)
    return finaliza(img)


def liberado():
    img, d = nova()
    cabecalho(d, fila=1)
    txt(d, 0, 16, "ACESSO", grande=True)
    txt(d, 0, 32, "LIBERADO", grande=True)
    return finaliza(img)


def bloqueado():
    img, d = nova()
    cabecalho(d, wifi=False, fila=3)
    txt(d, 0, 16, "BLOQUEADO", grande=True)
    txt(d, 0, 32, "aguarde 27s")
    return finaliza(img)


def multitoque():
    img, d = nova()
    cabecalho(d)
    txt(d, 0, 16, "Dois pads juntos!")
    txt(d, 0, 24, "Toque um por vez.")
    barras(d, [41, 79, 38, 80, 70, 72], BASES)
    return finaliza(img)


TELAS = {
    "oled_digitando.png": digitando,
    "oled_liberado.png": liberado,
    "oled_bloqueado.png": bloqueado,
    "oled_multitoque.png": multitoque,
}

if __name__ == "__main__":
    saida = sys.argv[1] if len(sys.argv) > 1 else "docs/prints"
    os.makedirs(saida, exist_ok=True)
    for nome, fn in TELAS.items():
        fn().save(os.path.join(saida, nome))
        print(os.path.join(saida, nome))
