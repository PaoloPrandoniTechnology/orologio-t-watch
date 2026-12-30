"""Aspetta un orologio spento e lo carica appena prende corrente.
Tiene basso IO0 (DTR attivo, RTS no): all'accensione l'ESP32 entra subito in caricamento e il programma vecchio non parte.
Uso: python risveglia.py cartella_con_i_bin"""
import os, subprocess, sys, time, serial
PORTA, D = os.environ.get('PORTA', 'COM10'), sys.argv[1]
fine = time.time() + 4 * 3600
while time.time() < fine:
    try:
        s = serial.Serial(); s.port = PORTA; s.baudrate = 115200; s.timeout = .2; s.dtr = True; s.rts = False; s.open()
        visto, giro = b'', time.time() + 8          # si prova comunque: il messaggio d'accensione può sfuggire
        while time.time() < giro:
            b = s.read(256)
            if b: visto += b; print(round(time.time()), b[:200], flush=True)
            if b'download' in visto or b'boot:' in visto: break
        s.close()
    except serial.SerialException as e:
        time.sleep(1); continue
    r = subprocess.run([sys.executable, '-m', 'esptool', '--chip', 'esp32', '--port', PORTA, '--baud', '921600', '--connect-attempts', '1', 'write_flash', '-z', '--flash_mode', 'dio', '--flash_freq', '80m', '--flash_size', '16MB',
        '0x1000', 'bootloader.bin', '0x8000', 'partitions.bin', '0xe000', 'boot_app0.bin', '0x10000', 'firmware.bin'], cwd=D, capture_output=True, text=True)
    if r.returncode == 0: print(r.stdout[-300:], 'CARICATO'); sys.exit(0)
    if 'No serial data' not in r.stdout + r.stderr: print(r.stdout[-300:], r.stderr[-300:], flush=True)
print('mai acceso'); sys.exit(1)
