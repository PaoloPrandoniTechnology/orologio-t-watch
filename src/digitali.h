// Scritte comuni ai quadranti digitali
#pragma once
#include "quadro.h"
inline String hm(const tm& t) { return due(t.tm_hour) + ":" + due(t.tm_min); }
inline String data(const tm& t) { return String(GSET[t.tm_wday]) + " " + t.tm_mday + " " + MESE[t.tm_mon]; }
inline void ore4(const tm& t, int* c) { c[0] = t.tm_hour / 10; c[1] = t.tm_hour % 10; c[2] = t.tm_min / 10; c[3] = t.tm_min % 10; }
