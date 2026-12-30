"""Rifà docs/corsa*.png dallo schermo vero, con corse inventate. Serve l'orologio sul cavo, compilato con i nomi di segreti.esempio.h e NOME2 "Giulia", in modalità corsa.
ATTENZIONE: alla fine cancella dall'orologio tutte le corse e le sessioni. Uso, dalla cartella del progetto: python strumenti/schermate_corsa.py"""
import os, pathlib, time, serial, numpy as np
from PIL import Image, ImageDraw, ImageFont
QUI = pathlib.Path(__file__).parent; DOCS = QUI / '../docs'; TTF = ImageFont.truetype(str(QUI / 'inter.ttf'), 19)
s = serial.Serial(); s.port = os.environ.get('PORTA', 'COM10'); s.baudrate = 921600; s.timeout = .2; s.dtr = False; s.rts = False; s.open(); time.sleep(.3)
def manda(*c):
    for x in c: x, _, t = x.partition('='); s.write((x + '\n').encode()); time.sleep(float(t or .05))
def foto(*c, chiede=b'foto\n'):
    manda(*c)
    for _ in range(3):
        s.reset_input_buffer(); s.write(chiede); fine = time.time() + 4; b = b''
        while time.time() < fine and (b'FOTO\n' not in b or len(b) - b.index(b'FOTO\n') - 5 < 115200): b += s.read(16384)
        b = b.partition(b'FOTO\n')[2][:115200]
        if len(b) == 115200: q = np.frombuffer(b, '>u2').reshape(240, 240); return Image.fromarray(np.stack([(q >> 11) << 3, (q >> 5 & 63) << 2, (q & 31) << 3], -1).astype('uint8'))
    raise SystemExit('niente foto: ' + str(c))
def corri(sec): [manda('avanti 5', 'passi 13=.12') for _ in range(sec // 5)]
def foglio(nome, voci, colonne=4):
    r = -(-len(voci) // colonne); f = Image.new('RGB', (colonne * 264 + 24, r * 300 + 24), (24, 16, 25)); d = ImageDraw.Draw(f); m = Image.new('L', (240, 240), 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, 239, 239), 26, 255)
    for i, (t, im) in enumerate(voci): x = 24 + i % colonne * 264; y = 24 + i // colonne * 300; f.paste(im, (x, y), m); d.text((x + 120, y + 260), t, font=TTF, fill=(235, 222, 230), anchor='mm')
    f.save(DOCS / (nome + '.png'), optimize=True)
manda('azzera=4.5', 'scelta=3'); chi = foto(chiede=b'f'); manda('1=3')
A = [('Chi lo indossa?', chi)]
manda('finte 9'); A += [('Corallo', foto('va 1 0=.5', 'va 0 0=4')), ('Lilla', foto('tema 1', 'va 1 0=.5', 'va 0 0=4')), ('Menta', foto('tema 2', 'va 1 0=.5', 'va 0 0=4'))]; manda('tema 0')
A += [(t, foto(f'va 1 {i}=.7')) for i, t in ((0, 'Una scheda per volta'), (2, 'Si comincia da zero'), (5, 'A ritmo'), (6, 'Stretching guidato'))]
foglio('corsa', A)
B = [('Le sessioni', foto('menu 1=.6', 'tap 120 80=.8')), ('Una fase', foto('tap 200 210=.7', 'tap 120 130=.8')), ('Pronte da correre', foto('menu 3=.7')), ('Obiettivo', foto('menu 4=.7'))]
manda('menu 1=.6', 'tap 120 80=.7', 'tap 80 210=3'); corri(120); B += [('Riscaldamento', foto('x=2'))]; corri(175); manda('avanti 5=.45'); B += [('Si cambia!', foto())]; time.sleep(2); corri(70); B += [('Si corre', foto('x=2')), ('Tutti i numeri', foto('tap 120 120=.6'))]
corri(120); B += [('Si cammina', foto('tap 120 120=.5', 'x=1.5'))]; corri(70); B += [('Più veloce', foto('x=2')), ('In pausa', foto('tasto=.8'))]; manda('tasto=.6', 'avanti 2000=.3'); time.sleep(1.2); B += [('Un petalo in più', foto())]
foglio('corsa-allenamento', B); manda('x=3', 'azzera=1')
