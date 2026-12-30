// Elenco delle app: l'ordine è quello del menu, dal centro verso fuori
#include "ui.h"
void appTimer(bool);
void appLuci(bool);
void appBacchetta(bool);
void appComandi(bool);
void appMusica(bool);
void appMeteo(bool);
void appChiedi(bool);
void appConsumi(bool);
void appStato(bool);
void appAerei(bool);
void appGolf(bool);
void appLed(bool);
void appTelefono(bool);
void appCrono(bool);
void appSveglie(bool);
void appPomodoro(bool);
void appCalendario(bool);
void appMondo(bool);
void appPassi(bool);
void appTorcia(bool);
void appLivella(bool);
void appRadar(bool);
void appVibro(bool);
void appTv(bool);
void appCalc(bool);
void appDadi(bool);
void appRespiro(bool);
void appMetro(bool);
void appTheremin(bool);
void appBatteria2(bool);
void appSpada(bool);
void appFinta(bool);
void appFlappy(bool);
void appSerpe(bool);
void appMuro(bool);
void appLabirinto(bool);
void app2048(bool);
void appBlocchi(bool);
void appPong(bool);
void appSimon(bool);
void appBomba(bool);
void app3D(bool);
void appCubo(bool);
void appFuoco(bool);
void appSabbia(bool);
void appFrattale(bool);
void appVita(bool);
void appOracolo(bool);
void appCucciolo(bool);
void appEnergia(bool);
void appFuori(bool);
void appImpostazioni(bool);
const App app[] = {
  {"Luci", I_LUCE, AMBRA, appLuci},
  {"Bacchetta", I_BACCHETTA, VIOLA, appBacchetta},
  {"Comandi", I_CASA, CIANO, appComandi},
  {"Musica", I_MUSICA, ROSA, appMusica},
  {"Meteo", I_METEO, BLU, appMeteo},
  {BOT, I_BOT, VERDE, appChiedi},
  {"Consumi", I_FULMINE, AMBRA, appConsumi},
  {"In casa", I_TERMO, ROSSO, appStato},
  {"Aerei", I_AEREO, VERDE, appAerei},
  {AUTO, I_AUTO, ROSSO, appGolf},
  {"Pittore LED", I_PENNELLO, ROSA, appLed},
  {"Telefono", I_TEL, VERDE, appTelefono},
  {"Timer", I_TIMER, AMBRA, appTimer},
  {"Cronometro", I_CRONO, CIANO, appCrono},
  {"Sveglie", I_SVEGLIA, AMBRA, appSveglie},
  {"Pomodoro", I_POMODORO, ROSSO, appPomodoro},
  {"Calendario", I_CAL, ROSSO, appCalendario},
  {"Mondo", I_GLOBO, BLU, appMondo},
  {"Passi", I_PASSI, ROSA, appPassi},
  {"Torcia", I_TORCIA, GRIGIO, appTorcia},
  {"Livella", I_LIVELLA, VERDE, appLivella},
  {"Radar Wi-Fi", I_WIFI, CIANO, appRadar},
  {"Vibrazioni", I_PULSE, VERDE, appVibro},
  {"Telecomando", I_TV, ROSSO, appTv},
  {"Calcolatrice", I_CALC, AMBRA, appCalc},
  {"Dadi", I_DADO, VERDE, appDadi},
  {"Respiro", I_FIORE, CIANO, appRespiro},
  {"Metronomo", I_METRONOMO, VIOLA, appMetro},
  {"Theremin", I_ONDA, ROSA, appTheremin},
  {"Tamburi", I_TAMBURO, AMBRA, appBatteria2},
  {"Spada laser", I_SPADA, BLU, appSpada},
  {"Finta chiamata", I_CHAT, ROSSO, appFinta},
  {"Flappy", I_UCCELLO, AMBRA, appFlappy},
  {"Serpente", I_SERPE, VERDE, appSerpe},
  {"Muro", I_MURO, VIOLA, appMuro},
  {"Biglia", I_LABIRINTO, AMBRA, appLabirinto},
  {"2048", I_2048, AMBRA, app2048},
  {"Blocchi", I_BLOCCHI, CIANO, appBlocchi},
  {"Pong sui LED", I_PONG, VERDE, appPong},
  {"Simon", I_QUATTRO, ROSSO, appSimon},
  {"Bomba", I_BOMBA, ROSSO, appBomba},
  {"Dedalo 3D", I_PORTA, ROSSO, app3D},
  {"Cubo", I_CUBO, VIOLA, appCubo},
  {"Fuoco", I_FUOCO, AMBRA, appFuoco},
  {"Sabbia", I_CLESSIDRA, AMBRA, appSabbia},
  {"Frattale", I_STELLA, BLU, appFrattale},
  {"Vita", I_CELLE, VERDE, appVita},
  {"Oracolo", I_LUNA, VIOLA, appOracolo},
  {"Cucciolo", I_ZAMPA, ROSA, appCucciolo},
  {"Energia", I_BATTERIA, VERDE, appEnergia},
  {"Fuori casa", I_ANTENNA, CIANO, appFuori},
  {"Impostazioni", I_INGRANAGGIO, GRIGIO, appImpostazioni},
};
const int nApp = sizeof app / sizeof *app;
