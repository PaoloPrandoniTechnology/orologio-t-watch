"""Prepara dati/cerchi.bin: angolo (0..65535 dall'alto, in senso orario) e raggio (in 64esimi di punto) di ogni punto dello schermo. Uso: python strumenti/cerchi.py"""
import numpy as np
y, x = np.mgrid[0:240, 0:240]; dx = x - 119.5; dy = y - 119.5; a = np.arctan2(dx, -dy); a = np.where(a < 0, a + 2 * np.pi, a)
np.concatenate([(a * 65535 / (2 * np.pi)).astype('<u2').ravel(), (np.hypot(dx, dy) * 64).astype('<u2').ravel()]).tofile('dati/cerchi.bin')
