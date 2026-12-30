// Filo Bluetooth col telefono (serve una sua app): l'orologio si annuncia, il telefono si collega, legge la richiesta e porta la risposta
#pragma once
#include <Arduino.h>
void bleAccendi();                 // accende la radio e si annuncia
void bleSpegni();
void bleChiama();                  // si annuncia di nuovo, se il telefono ha chiuso
bool blePronto();                  // collegato e presentato
bool bleScambia(const String& domanda, String& risposta, uint32_t attesa = 14000);
int bleSegnale();
bool bleSquillo();                 // il telefono ha qualcosa di nuovo: si fa subito una domanda (vale una volta)
bool bleFischio(int ms);           // ascolto brevissimo, a radio spenta: il telefono sta chiamando l'orologio?
