"""Crea dati/fiore.bin e dati/icone.bin per chi corre: disegnati qui con i bordi perfetti, sull'orologio basta copiarli.
fiore: per ogni punto 5 bit petalo (0-11 davanti, 12-23 dietro), 6 bit sfumatura, 5 bit opacità. icone: maschere 0-255, prima 56x56 e poi 26x26, nell'ordine di ICONE."""
import math, pathlib
import numpy as np
from PIL import Image, ImageDraw
DATI = pathlib.Path(__file__).parent / '../dati'
S = 4; N = 240 * S; y, x = np.mgrid[0:N, 0:N]; x = (x + .5) / S - 120; y = (y + .5) / S - 120
r = np.hypot(x, y); a = np.degrees(np.arctan2(x, -y)) % 360; R0 = 80
def strato(giro, r1, largo):
    u = (a + giro) / 30; i = np.floor(u).astype(int) % 12; t = np.clip(np.abs(u - np.floor(u) - .5) * 2 / largo, 0, 1)
    e = R0 - 14 + (r1 - R0 + 14) * np.clip(1 - t ** 2.1, 0, 1) ** .62; v = np.clip((r - R0 + 8) / (r1 - R0 + 8), 0, 1)
    s = .06 + .86 * v ** 1.15 - .34 * t ** 2.2 * v + np.exp(-(t / .055) ** 2) * v * (1 - v) * .5; return i, s, (r < e) & (r > R0 - 16), np.clip((r - (R0 - 16)) / 26, 0, 1) ** 1.2, e
f, d = strato(15, 112, 1.0), strato(0, 119, 1.0); ombra = np.exp(-np.clip(r - f[4], 0, 99) / 5) * .42      # chi sta davanti fa ombra a chi sta dietro
f = (f[0], np.clip(f[1], 0, 1), *f[2:]); d = (d[0], np.clip(d[1] - .1 - ombra, 0, 1), *d[2:])
idx = np.where(f[2], f[0], 12 + d[0]); som = np.where(f[2], f[1], d[1]); op = np.where(f[2], f[3], np.where(d[2], d[3], 0))
b = lambda m: m.reshape(240, S, 240, S).swapaxes(1, 2).reshape(240, 240, S * S)
B, OS, SS = b(idx), b(op), b(som); I = np.array([np.bincount(q[w > 0] if (w > 0).any() else q, minlength=24).argmax() for q, w in zip(B.reshape(-1, S * S), OS.reshape(-1, S * S))]).reshape(240, 240)
O = OS.mean(-1); Z = (SS * OS).sum(-1) / np.maximum(OS.sum(-1), 1e-6)
(I.astype('<u2') << 11 | np.round(Z * 63).astype('<u2') << 5 | np.round(O * 31).astype('<u2')).astype('<u2').tofile(DATI / 'fiore.bin')

def curva(p, chiusa=True, n=14):                         # Catmull-Rom: passa dai punti, senza spigoli
    q = []; m = len(p)
    for i in range(m if chiusa else m - 1):
        A, B_, C, D = (p[(i + k) % m] if chiusa else p[min(max(i + k, 0), m - 1)] for k in (-1, 0, 1, 2))
        for j in range(n):
            t = j / n; q.append(tuple(.5 * (2 * B_[k] + (C[k] - A[k]) * t + (2 * A[k] - 5 * B_[k] + 4 * C[k] - D[k]) * t * t + (3 * B_[k] - A[k] - 3 * C[k] + D[k]) * t ** 3) for k in (0, 1)))
    return q + ([] if chiusa else [p[-1]])
class Tela:
    K = 16
    def __init__(s): s.im = Image.new('L', (100 * s.K,) * 2, 0); s.d = ImageDraw.Draw(s.im)
    def linea(s, p, w=7, c=255):
        q = [(u * s.K, v * s.K) for u, v in p]; s.d.line(q, c, int(w * s.K), joint='curve')
        for u, v in q: h = w * s.K / 2; s.d.ellipse((u - h, v - h, u + h, v + h), c)
    def pieno(s, p, tondo=0, c=255): s.d.polygon([(u * s.K, v * s.K) for u, v in p], c); tondo and s.linea(p + p[:1], tondo, c)
    def disco(s, u, v, h, c=255): s.d.ellipse(((u - h) * s.K, (v - h) * s.K, (u + h) * s.K, (v + h) * s.K), c)
    def cerchio(s, u, v, h, w=7): s.disco(u, v, h + w / 2); s.disco(u, v, h - w / 2, 0)
    def riquadro(s, x0, y0, x1, y1, q, w=None): s.d.rounded_rectangle([k * s.K for k in (x0, y0, x1, y1)], q * s.K, None if w else 255, 255, int((w or 0) * s.K))
def scarpa(t):
    t.pieno(curva([(12, 30), (19, 24), (27, 33), (38, 33), (47, 22), (54, 24), (62, 37), (76, 45), (89, 51), (92, 62), (84, 66), (50, 66), (18, 66), (11, 60), (13, 46)])); t.linea([(15, 78), (88, 78)], 6.5)
    for k in range(3): t.linea([(52 + k * 7, 43 + k * 3.6), (58 + k * 7, 33.5 + k * 4.4)], 3.2, 0)
def cuore(t): t.pieno(curva([(50, 86), (26, 66), (12, 45), (16, 25), (32, 17), (50, 32), (68, 17), (84, 25), (88, 45), (74, 66)], n=20))
def stella(t): t.pieno([(50 + (36 if k % 2 == 0 else 16.5) * math.sin(k * math.pi / 5), 52 - (36 if k % 2 == 0 else 16.5) * math.cos(k * math.pi / 5)) for k in range(10)], 9)
def fulmine(t): t.pieno([(57, 12), (24, 55), (46, 55), (42, 88), (76, 43), (53, 43)], 7)
def bersaglio(t): t.cerchio(50, 50, 36, 6.5); t.cerchio(50, 50, 20, 6.5); t.disco(50, 50, 7.5)
def metronomo(t): t.linea([(38, 16), (62, 16), (78, 84), (22, 84), (38, 16)], 6.5); t.linea([(50, 66), (72, 28)], 6); t.disco(65, 40, 7); t.linea([(28, 66), (72, 66)], 5)
def fiore(t):
    for k in range(6):
        g = k * math.pi / 3; p = [(50 + math.sin(g) * u + math.cos(g) * v, 50 - math.cos(g) * u + math.sin(g) * v) for u, v in ((13, 0), (24, 11.5), (37, 9), (41, 0), (37, -9), (24, -11.5))]; t.pieno(curva(p))
    t.disco(50, 50, 7)
def onda(t): t.linea([(9, 54), (28, 54), (39, 24), (55, 80), (66, 44), (71, 54), (91, 54)], 7)
def telefono(t): t.riquadro(28, 10, 72, 90, 11, 6.5); t.linea([(44, 78), (56, 78)], 5)
def luce(t):
    t.disco(50, 50, 17)
    for k in range(8): g = k * math.pi / 4; t.linea([(50 + math.sin(g) * q, 50 - math.cos(g) * q) for q in (29, 39)], 6.5)
def cursori(t):
    for v, u in ((26, 64), (50, 34), (74, 58)): t.linea([(14, v), (86, v)], 6); t.disco(u, v, 14, 0); t.cerchio(u, v, 8, 6)
def matita(t): t.pieno([(22, 62), (62, 22), (78, 38), (38, 78)], 5); t.pieno([(18, 70), (30, 82), (14, 86)], 4); t.linea([(54, 30), (70, 46)], 4, 0)
def calendario(t):
    t.riquadro(15, 20, 85, 86, 12, 6.5); t.linea([(18, 42), (82, 42)], 6); t.linea([(34, 12), (34, 26)], 6.5); t.linea([(66, 12), (66, 26)], 6.5)
    for u in (34, 50, 66): t.disco(u, 57, 4.5); t.disco(u, 71, 4.5)
def cronometro(t): t.cerchio(50, 56, 31, 6.5); t.linea([(50, 56), (50, 38)], 6); t.linea([(50, 56), (62, 62)], 6); t.linea([(41, 12), (59, 12)], 6.5); t.linea([(50, 13), (50, 24)], 6)
ICONE = [scarpa, cuore, stella, fulmine, bersaglio, metronomo, fiore, onda, telefono, luce, cursori, matita, calendario, cronometro]
with open(DATI / 'icone.bin', 'wb') as g:
    for i in ICONE:
        t = Tela(); i(t)
        for l in (56, 26): g.write(t.im.resize((l, l), Image.LANCZOS).tobytes())
