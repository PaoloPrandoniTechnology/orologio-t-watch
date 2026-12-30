#pragma once
#include <stdint.h>
struct Impostazioni {
  int versione = 1, quadrante = 0, luce = 70 /* dalla versione 2: posizione 0..1000, vedi luceDi */, spegni = 12, volume = 6, giro = 15;   // spegni in secondi; giro = minuti fra un collegamento e l'altro
  uint16_t accento = 0x06DF; bool muto = false, notte = true, polso = true, tocco = false, aereo = false, resta = false, bacchetta = false;
  int metaPassi = 8000, pesoLed = 60;
};
extern Impostazioni imp;
void salvaImp();
