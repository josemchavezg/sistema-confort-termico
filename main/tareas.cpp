/**
 * @file tareas.cpp
 * @brief Implementación de las tareas y temporizadores con AsyncTaskLib.
 *
 * Nota sobre AsyncTaskLib: el constructor AsyncTask(ms, autoReset) ignora el
 * parámetro autoReset, y IsExpired() no se reinicia al volver a arrancar.
 * Por eso siempre se usa el constructor de 3 parámetros, cada temporizador
 * marca su propia bandera "vencido" en su función de fin, y solo se usan
 * Start(), Stop() y Update(), que existen en todas las versiones de la librería.
 */
#include "tareas.h"
#include "config.h"
#include "sensores.h"
#include "confort.h"
#include "interfaz.h"
#include "perfiles.h"
#include "fsm.h"
#include <AsyncTaskLib.h>

// ======================= Temporizadores (una vez) =======================

static bool vencido[NUM_TMR];
static bool activo[NUM_TMR];
static unsigned long inicioTmr[NUM_TMR];
static const unsigned long DURACION[NUM_TMR] = {
  T_ABIERTO, T_ALARMA, T_ERROR, T_CLAVE, T_PUERTA, T_CAMBIO, T_BLOQUEO
};

static AsyncTask temporizadores[NUM_TMR] = {
  AsyncTask(T_ABIERTO, false, []() { vencido[TMR_ABIERTO] = true; activo[TMR_ABIERTO] = false; }),
  AsyncTask(T_ALARMA,  false, []() { vencido[TMR_ALARMA] = true; activo[TMR_ALARMA] = false; }),
  AsyncTask(T_ERROR,   false, []() { vencido[TMR_ERROR] = true; activo[TMR_ERROR] = false; }),
  AsyncTask(T_CLAVE,   false, []() { vencido[TMR_CLAVE] = true; activo[TMR_CLAVE] = false; }),
  AsyncTask(T_PUERTA,  false, []() { vencido[TMR_PUERTA] = true; activo[TMR_PUERTA] = false; }),
  AsyncTask(T_CAMBIO,  false, []() { vencido[TMR_CAMBIO] = true; activo[TMR_CAMBIO] = false; }),
  AsyncTask(T_BLOQUEO, false, []() { vencido[TMR_BLOQUEO] = true; activo[TMR_BLOQUEO] = false; }),
};

void iniciarTemporizador(Temporizador t) {
  vencido[t] = false;
  activo[t] = true;
  inicioTmr[t] = millis();
  temporizadores[t].Start();
}

void detenerTemporizador(Temporizador t) {
  temporizadores[t].Stop();
  vencido[t] = false;
  activo[t] = false;
}

bool temporizadorVencido(Temporizador t) {
  return vencido[t];
}

uint8_t segundosRestantes(Temporizador t) {
  if (!activo[t]) return 0;
  unsigned long pasado = millis() - inicioTmr[t];
  if (pasado >= DURACION[t]) return 0;
  return (uint8_t)((DURACION[t] - pasado + 999UL) / 1000UL);
}

// ======================= Estado compartido =======================

static bool rfidActiva = false;
static bool golpeActivo = false;
static ModoParpadeo modoParpadeo = PARPADEO_NADA;

static bool hayTarjeta = false;
static byte uidLeido[4];
static bool hayGolpe = false;

static float metActual = MET_DEFECTO;
static float cloActual = CLO_DEFECTO;
static float pmv = NAN;
static float ppd = NAN;
static uint8_t ingresos = 0;
static uint16_t diaIngresos = 0;

static const char *alerta = nullptr;
static unsigned long fueraDeRangoDesde = 0;
static unsigned long ultimoPitidoAlerta = 0;

// ======================= Funciones de las tareas =======================

/** Escucha el micrófono; en INICIO revisa si hubo un golpe. */
static void tareaMic() {
  int amplitud = leerMicrofono();
  bool golpe = esGolpe(amplitud);   // Siempre alimenta el promedio de ruido
  if (golpeActivo && golpe) {
    hayGolpe = true;
    Serial.print(F("GOLPE detectado, amplitud="));
    Serial.println(amplitud);
  }
}

/** Revisa si la puerta está abierta o cerrada. */
static void tareaHall() {
  leerPuerta();
}

/** Busca tarjetas (solo activa en INICIO). */
static void tareaRFID() {
  if (!rfidActiva || hayTarjeta) return;
  if (leerTarjeta(uidLeido)) hayTarjeta = true;
}

/** LED rojo intermitente y sirena en ALARMA; pitido intermitente en BLOQUEADO. */
static void tareaBlink() {
  static bool alterna = false;
  alterna = !alterna;
  if (modoParpadeo == PARPADEO_ALARMA) {
    parpadeoRojo();
    sirena();
  } else if (modoParpadeo == PARPADEO_BLOQUEO) {
    if (alterna) pitido();
  }
}

/** Lee la luz. */
static void tareaLuz() {
  leerLuz();
}

/** Refresca la pantalla según el estado actual. */
static void tareaLCD() {
  actualizarPantalla();
}

/** Lee temperatura y humedad. */
static void tareaDHT() {
  leerDHT();
}

/** Calcula el PMV, ajusta el ventilador y revisa las alertas A6 y A7. */
static void tareaConfort() {
  // El contador de ingresos vuelve a cero al empezar un día nuevo
  if (diaActual() != diaIngresos) {
    diaIngresos = diaActual();
    ingresos = 0;
  }

  if (fallaDHT()) {                       // Alarma A7
    alerta = "ERR DHT";
    fijarVentilador(true);   // Sin datos, mejor ventilar
    return;
  }
  if (!hayDatosDHT()) return;

  float t = temperaturaMedia();
  float h = humedadMedia();
  pmv = calcularPMV(t, t, VEL_AIRE, h, metActual, cloActual);
  ppd = calcularPPD(pmv);
  controlarVentilador(pmv, ingresos);

  // Alarma A6:
  //  - "CALOR!" en cuanto la temperatura promedio llega a TEMP_CALOR.
  //  - "FRIO!" si el PMV queda por debajo de -PMV_ALERTA durante T_ALERTA.
  unsigned long ahora = millis();
  if (t >= TEMP_CALOR) {
    alerta = "CALOR!";
    fueraDeRangoDesde = 0;
  } else if (!isnan(pmv) && pmv < -PMV_ALERTA) {
    if (fueraDeRangoDesde == 0) fueraDeRangoDesde = ahora;
    alerta = (ahora - fueraDeRangoDesde >= T_ALERTA) ? "FRIO!" : nullptr;
  } else {
    fueraDeRangoDesde = 0;
    alerta = nullptr;
  }
  // Mientras haya alerta, un pitido cada P_PITIDO_ALERTA (si no está sonando la alarma)
  if (alerta != nullptr && modoParpadeo == PARPADEO_NADA && ahora - ultimoPitidoAlerta >= P_PITIDO_ALERTA) {
    pitido();
    ultimoPitidoAlerta = ahora;
  }

  // Registro por Serial (útil para las pruebas 13, 14 y 15)
  Serial.print(F("T=")); Serial.print(t, 1);
  Serial.print(F(" HR=")); Serial.print(h, 1);
  Serial.print(F(" met=")); Serial.print(metActual, 1);
  Serial.print(F(" clo=")); Serial.print(cloActual, 1);
  Serial.print(F(" PMV=")); Serial.print(pmv, 2);
  Serial.print(F(" PPD=")); Serial.print(ppd, 1);
  Serial.print(F("% vent=")); Serial.print(ventiladorEncendido() ? F("ON") : F("OFF"));
  Serial.print(F(" luz=")); Serial.print(nivelLuz());
  Serial.print(F(" ingresos=")); Serial.print(ingresos);
  Serial.print(F(" estado=")); Serial.println(nombreEstado());
}

// ======================= Tareas periódicas =======================

static AsyncTask taskMic    (P_MIC,     true, tareaMic);
static AsyncTask taskHall   (P_HALL,    true, tareaHall);
static AsyncTask taskRFID   (P_RFID,    true, tareaRFID);
static AsyncTask taskBlink  (P_BLINK,   true, tareaBlink);
static AsyncTask taskLuz    (P_LUZ,     true, tareaLuz);
static AsyncTask taskLCD    (P_LCD,     true, tareaLCD);
static AsyncTask taskDHT    (P_DHT,     true, tareaDHT);
static AsyncTask taskConfort(P_CONFORT, true, tareaConfort);

void iniciarTareas() {
  taskMic.Start();
  taskHall.Start();
  taskRFID.Start();
  taskBlink.Start();
  taskLuz.Start();
  taskLCD.Start();
  taskDHT.Start();
  taskConfort.Start();
  leerDHT();   // Primera lectura de una vez, para no esperar 2 s con la pantalla vacía
}

void actualizarTareas() {
  muestrearMicrofono();   // Escucha continua: una lectura en cada vuelta
  taskMic.Update();
  taskHall.Update();
  taskRFID.Update();
  taskBlink.Update();
  taskLuz.Update();
  taskLCD.Update();
  taskDHT.Update();
  taskConfort.Update();
  for (uint8_t i = 0; i < NUM_TMR; i++) {
    temporizadores[i].Update();
  }
}

// ======================= Control y eventos =======================

void activarLecturaRFID(bool activa) {
  rfidActiva = activa;
  if (!activa) hayTarjeta = false;
}

void activarDeteccionGolpe(bool activa) {
  golpeActivo = activa;
  hayGolpe = false;   // Descarta golpes viejos
}

void activarParpadeo(ModoParpadeo modo) {
  modoParpadeo = modo;
}

bool tomarTarjeta(byte uid[4]) {
  if (!hayTarjeta) return false;
  memcpy(uid, uidLeido, 4);
  hayTarjeta = false;
  return true;
}

bool tomarGolpe() {
  if (!hayGolpe) return false;
  hayGolpe = false;
  return true;
}

// ======================= Confort =======================

void fijarPerfilConfort(float met, float clo) {
  metActual = met;
  cloActual = clo;
}

void sumarIngreso() {
  if (ingresos < 255) ingresos++;
}

uint8_t ingresosHoy()       { return ingresos; }
float pmvActual()           { return pmv; }
float ppdActual()           { return ppd; }
const char *alertaAmbiente() { return alerta; }
