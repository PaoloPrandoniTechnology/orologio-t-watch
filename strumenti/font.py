"""Crea src/font_dati.h: Inter (licenza OFL) nel formato VLW di LovyanGFX."""
import struct, pathlib
from PIL import Image, ImageDraw, ImageFont
QUI = pathlib.Path(__file__).parent
TTF = QUI / 'inter.ttf'
TESTO = ''.join(map(chr, range(33, 127))) + '−àèéìòùÀÈÉÌÒÙ°·€→←↑↓–’“”«»…²³×√Σπψ±≈Ω'
CIFRE = '0123456789:.,-%°'
FONT = [('F14', 14, 500, TESTO), ('F18', 18, 500, TESTO), ('F24', 24, 600, TESTO), ('F34', 34, 700, TESTO),
        ('N54', 54, 300, CIFRE), ('N78', 78, 700, CIFRE), ('N110', 110, 800, CIFRE), ('F12', 12, 600, TESTO),
        ('E28', 28, 300, TESTO), ('E40', 40, 250, TESTO), ('E72', 72, 200, CIFRE),
        ('M54', 54, 380, CIFRE), ('M80', 80, 380, CIFRE), ('E130', 130, 200, '0123456789')]     # sottili: per chi corre

def vlw(px, peso, lettere):
    f = ImageFont.truetype(str(TTF), px)
    f.set_variation_by_axes([min(32, max(14, px)), peso])
    asc, desc = f.getmetrics()
    lettere = sorted(set(lettere), key=ord)
    testa, corpo = b'', b''
    for c in lettere:
        x0, y0, x1, y1 = f.getbbox(c, anchor='ls')
        w, h = max(1, x1 - x0), max(1, y1 - y0)
        im = Image.new('L', (w, h))
        ImageDraw.Draw(im).text((-x0, -y0), c, 255, font=f, anchor='ls')
        # punto di codice, altezza, larghezza, avanzamento, dalla riga di base in su, spazio a sinistra, 0
        testa += struct.pack('>7i', ord(c), h, w, round(f.getlength(c)), -y0, x0, 0)
        corpo += im.tobytes()
    maiuscola = -f.getbbox('H' if 'H' in lettere else '0', anchor='ls')[1]
    return struct.pack('>6i', len(lettere), 11, px, 0, maiuscola, desc) + testa + corpo

righe = ['// Creato da strumenti/font.py: non modificare a mano', '#pragma once', '#include <pgmspace.h>']
for nome, px, peso, lettere in FONT:
    d = vlw(px, peso, lettere)
    print(nome, len(d))
    righe.append(f'const uint8_t {nome}_dati[] PROGMEM = {{' + ','.join(map(str, d)) + '};')
(QUI / '../src/font_dati.h').write_text('\n'.join(righe) + '\n', encoding='utf8')
