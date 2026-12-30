"""Seriale dell'orologio: python ascolta.py [secondi] [comando ...]"""
import os, serial, sys, time
sys.stdout.reconfigure(encoding='utf8', errors='replace')
p = serial.Serial(); p.port = os.environ.get('PORTA', 'COM10'); p.baudrate = 921600; p.timeout = .1; p.dtr = False; p.rts = False; p.open()
s = float(sys.argv[1]) if len(sys.argv) > 1 else 5
for c in sys.argv[2:]:
    if c == 'riavvia': p.rts = True; time.sleep(.1); p.rts = False
    else: p.write((c + '\n').encode()); time.sleep(.15)
t = time.time()
while time.time() - t < s:
    d = p.read(4096)
    if d: print(d.decode('utf8', 'replace'), end='', flush=True)
