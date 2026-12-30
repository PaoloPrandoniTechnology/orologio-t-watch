"""Rifà le immagini di docs/ dallo schermo vero, con dati inventati. Serve l'orologio sul cavo, compilato con segreti.esempio.h (così non esce niente di personale).
Uso (dalla cartella del progetto): python strumenti/schermate.py [cartella delle foto]   Le foto già fatte non si rifanno: per rifarne una, cancellarla."""
import os, pathlib, re, sys, time, serial, numpy as np
from PIL import Image, ImageDraw, ImageFont
QUI = pathlib.Path(__file__).parent; DOCS = QUI / '../docs'; F = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '.foto'); F.mkdir(exist_ok=True)
riga = lambda n: (QUI / n).read_text(encoding='utf8').strip()
nomi = re.findall(r'\{(AUTO " viva"|AUTO|BOT|"[^"]+"), \w+, \d+, (AUTO|"[^"]+")\}', (QUI / '../src/quadranti.cpp').read_text(encoding='utf8').split('const Quadrante quadranti[]')[1])
quad = [(n.replace('AUTO " viva"', 'Auto viva').replace('BOT', 'Ambrogio').strip('"'), g.replace('AUTO', 'Auto').strip('"')) for n, g in nomi]
s = None
def apri():
    global s
    s = serial.Serial(); s.port = os.environ.get('PORTA', 'COM10'); s.baudrate = 921600; s.timeout = .2; s.dtr = False; s.rts = False; s.open(); time.sleep(.3)
    for c in ('radio 0', 'luce 300', 'json ' + riga('dati_finti.json'), 'json ' + riga('storia_finta.json')): manda(c, .3)
def manda(c, t=.05): s.write((c + '\n').encode()); time.sleep(t)
def foto(file, *comandi):
    """L'orologio scarta gli avvisi uguali per 6 ore: per questo quello di prova contiene l'ora. Manda i comandi (con '=attesa' in fondo, se serve) e salva lo schermo."""
    p = F / (file + '.png')
    if p.exists(): return p
    if s is None: apri()
    manda('json ' + riga('dati_finti.json'), .1)
    for c in comandi: c, _, t = c.partition('=') ; manda(c, float(t or .6))
    for _ in range(3):
        s.reset_input_buffer(); s.write(b'foto\n'); fine = time.time() + 4; b = b''
        while time.time() < fine and (b'FOTO\n' not in b or len(b) - b.index(b'FOTO\n') - 5 < 115200): b += s.read(16384)
        b = b.partition(b'FOTO\n')[2][:115200]
        if len(b) == 115200: break
    else: sys.exit(f'{file}: niente foto')
    q = np.frombuffer(b, '>u2').reshape(240, 240); Image.fromarray(np.stack([(q >> 11) << 3, (q >> 5 & 63) << 2, (q & 31) << 3], -1).astype('uint8')).save(p); print(file, flush=True); return p
TTF = ImageFont.truetype(str(QUI / 'inter.ttf'), 19)
def tondo(im, r=10): m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, im.width - 1, im.height - 1), r, 255); return m
def foglio(nome, voci, colonne=6):
    """voci: (etichetta, foto). Un cartellone con i nomi sotto."""
    r = -(-len(voci) // colonne); f = Image.new('RGB', (colonne * 264 + 24, r * 300 + 24), (24, 26, 32)); d = ImageDraw.Draw(f)
    for i, (t, p) in enumerate(voci): x = 24 + i % colonne * 264; y = 24 + i // colonne * 300; im = Image.open(p); f.paste(im, (x, y), tondo(im)); d.text((x + 120, y + 260), t, font=TTF, fill=(225, 228, 235), anchor='mm')
    f.save(DOCS / (nome + '.png'), optimize=True)
ATT = {'Cinema': 1.5, 'Si riempie': 1.2}
q = [(n, g, foto(f'q{i:03}', f'quad {i}={ATT.get(n, 1)}')) for i, (n, g) in enumerate(quad)]
for g, file in (('Classici', 'quadranti-classici'), ('Casa', 'quadranti-casa'), ('Auto', 'quadranti-auto'), ('Da toccare', 'quadranti-da-toccare'), ('Lancette', 'quadranti-lancette'), ('Digitali', 'quadranti-digitali')):
    v = [(n, p) for n, k, p in q if k == g]; foglio(file, v, 3 if len(v) < 7 else 5 if len(v) < 16 else 6)
A = lambda *n: [(x, foto('a-' + re.sub(r'\W', '', x), f'app {x}=1.2')) for x in n]
foglio('app-casa', A('Luci', 'Comandi', 'Musica', 'Meteo', 'Consumi', 'In casa', 'Aerei', 'Auto', 'Ambrogio', 'Bacchetta', 'Pittore LED', 'Telefono'))
foglio('app-tempo-strumenti', A('Timer', 'Cronometro', 'Sveglie', 'Pomodoro', 'Calendario', 'Mondo', 'Passi', 'Livella', 'Vibrazioni', 'Telecomando', 'Calcolatrice', 'Dadi', 'Respiro', 'Metronomo', 'Theremin', 'Tamburi', 'Spada laser', 'Finta chiamata'))
foglio('app-giochi', A('Flappy', 'Serpente', 'Muro', 'Biglia', '2048', 'Blocchi', 'Simon', 'Bomba', 'Dedalo 3D', 'Cubo', 'Fuoco', 'Sabbia', 'Frattale', 'Vita', 'Oracolo', 'Cucciolo'))
foglio('gesti', [('Barra di stato', foto('g1', 'app Meteo=.8', 'trascina 120 5 120 60=.6')), ('Pannello rapido', foto('g2', 'casa', 'rapido=.8')), ('Tasti in basso', foto('g3', 'app Meteo=.8', 'trascina 120 235 120 170=.6')), ('Menu delle app', foto('g4', 'menu=.8')),
    ('Galleria', foto('g5', 'casa', 'quad 43', 'galleria=3')), ('Avviso', foto('g6', 'casa', 'quad 82', 'nota {"a":"Messaggi","t":"Anna","x":"Ciao! Sono le ' + time.strftime('%H:%M') + ', ci vediamo davanti al cinema?"}=1.5')), ('Chiamata', foto('g7', 'casa=8', 'nota {"k":"chiamata","t":"Anna"}=2.5')), ('Tasto tenuto', foto('g8', 'nota {"k":"fine","t":"Anna"}=9', 'tenuto=1.2'))], 4)
foglio('pittore', [('Si dipinge col dito', foto('p1', 'casa', 'app Pittore LED=1', 'trascina 20 150 60 80', 'trascina 80 100 200 130=.6')), ('Dodici attrezzi', foto('p2', 'tap 24 177=.8')), ('Colori e tavolozze', foto('p3', 'tap 24 90=.5', 'tap 72 220=.8')),
    ('Movimenti', foto('p4', 'tap 120 220=.8')), ('Scene pronte', foto('p5', 'tap 168 220=.8')), ('Salvare e registrare', foto('p6', 'tap 216 220=.8'))], 3)
V = {n: p for n, _, p in q}
scelti = ['Subacqueo', 'Supercar', 'Bolle', 'Memphis', 'Anni Ottanta', 'Girasole', 'Casa viva', 'Neon', 'Fumetto', 'Bolle vive', 'Aurora', 'Pianeti', 'Rame', 'Tunnel', 'Gatto', 'Meteo a tasti']
foglio('copertina', [(n, V[n]) for n in scelti[:12]])
g = []
for n in scelti:                                             # l'orologio che cambia faccia
    im = Image.new('RGB', (300, 300), (255, 255, 255)); d = ImageDraw.Draw(im); d.rounded_rectangle((8, 8, 292, 292), 60, (20, 22, 28)); d.rounded_rectangle((292, 125, 298, 175), 3, (120, 124, 134)); p = Image.open(V[n]); im.paste(p, (30, 30), tondo(p, 16)); g.append(im)
g[0].save(DOCS / 'copertina.gif', save_all=True, append_images=g[1:], duration=1100, loop=0, optimize=True)
