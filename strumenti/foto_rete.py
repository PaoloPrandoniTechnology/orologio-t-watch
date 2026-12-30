"""Come foto.py ma senza cavo, via MQTT: l'orologio dev'essere in casa e a schermo acceso.
Uso (dalla cartella 11-orologio): python strumenti/foto_rete.py cartella "comando" "comando=attesa" ...   Crea provini.png (5 per riga)."""
import re, sys, time, threading, numpy as np, paho.mqtt.client as m
from PIL import Image, ImageDraw
h = open('src/segreti.h', encoding='utf8').read(); g = lambda k: re.search(k + r'\s+"([^"]*)"', h)[1]
ev = threading.Event(); arrivata = []; foto = []
def msg(_, __, x):
    k = int(x.topic[-1])
    if k == 0: arrivata.clear()
    arrivata.append(x.payload)
    if k == 3 and len(arrivata) == 4: ev.set()
c = m.Client(m.CallbackAPIVersion.VERSION2); c.username_pw_set(g('MQTT_UTENTE'), g('MQTT_CHIAVE')); c.on_message = msg
c.on_connect = lambda *a: c.subscribe('orologio/foto/#'); c.connect(g('MQTT_IP')); c.loop_start(); time.sleep(.6)
for a in sys.argv[2:]:
    k, _, t = a.partition('='); c.publish('orologio/prova', k); time.sleep(float(t or .8)); ev.clear(); c.publish('orologio/prova', 'foto')
    if not ev.wait(6): print(k, 'niente foto'); continue
    p = np.frombuffer(b''.join(arrivata), '>u2').reshape(240, 240); foto.append((k, Image.fromarray(np.stack([(p >> 11) << 3, (p >> 5 & 63) << 2, (p & 31) << 3], -1).astype('uint8'))))
if foto:
    n = min(6, len(foto)); f = Image.new('RGB', (n * 250, -(-len(foto) // n) * 268), (60, 60, 60)); q = ImageDraw.Draw(f)
    for i, (k, im) in enumerate(foto): f.paste(im, (i % n * 250 + 5, i // n * 268 + 20)); q.text((i % n * 250 + 8, i // n * 268 + 4), k, fill=(255, 255, 255))
    f.save(sys.argv[1] + '/provini.png'); print(len(foto), 'foto')
