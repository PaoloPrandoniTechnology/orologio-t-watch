"""Comanda l'orologio dal cavo e ne fotografa lo schermo, senza riavviarlo.
Uso: python foto.py cartella "comando" "comando=attesa" ...   Ogni comando produce una foto; alla fine un foglio unico provini.png.
Con '!' davanti il comando non fotografa. 'stato' stampa solo la riga di stato."""
import os, sys, time, serial, numpy as np
sys.stdout.reconfigure(encoding='utf8', errors='replace')
from PIL import Image, ImageDraw
d = sys.argv[1]; s = serial.Serial(); s.port = os.environ.get('PORTA', 'COM10'); s.baudrate = 921600; s.timeout = .2; s.dtr = False; s.rts = False; s.open(); time.sleep(.2); s.reset_input_buffer()
foto = []
def leggi(t):
    f = time.time() + t; b = b''
    while time.time() < f: b += s.read(4096)
    if b.strip(): print('  <', b.decode('utf8', 'replace').strip()[:1500])
for a in sys.argv[2:]:
    c, _, t = a.partition('='); t = float(t or .7); muta = c.startswith('!'); c = c.lstrip('!')
    s.write((c + '\n').encode()); leggi(t)
    if muta or c == 'stato': continue
    s.write(b'foto\n'); f = time.time() + 4; b = b''
    while time.time() < f and (b'FOTO\n' not in b or len(b) - b.index(b'FOTO\n') - 5 < 115200): b += s.read(8192)
    if b'FOTO\n' not in b: print(c, 'niente foto', b[:100]); continue
    b = b[b.index(b'FOTO\n') + 5:][:115200]
    if len(b) < 115200: print(c, 'foto corta', len(b)); continue
    p = np.frombuffer(b, '>u2').reshape(240, 240); im = np.stack([(p >> 11) << 3, (p >> 5 & 63) << 2, (p & 31) << 3], -1).astype('uint8'); foto.append((c, Image.fromarray(im)))
if foto:
    n = min(5, len(foto)); r = -(-len(foto) // n); f = Image.new('RGB', (n * 250, r * 268), (60, 60, 60)); q = ImageDraw.Draw(f)
    for i, (c, im) in enumerate(foto): f.paste(im, (i % n * 250 + 5, i // n * 268 + 20)); q.text((i % n * 250 + 8, i // n * 268 + 4), c, fill=(255, 255, 255))
    f.save(d + '/provini.png')
