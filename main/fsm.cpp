/**
 * @file fsm.cpp
 * @brief Implementación de la máquina de estados y del teclado.
 */
#include "fsm.h"
#include "config.h"
#include "tareas.h"
#include "sensores.h"
#include "perfiles.h"
#include "interfaz.h"
#include <StateMachineLib.h>
#include <Keypad.h>

// ======================= Teclado =======================

static char teclas[KEYPAD_FILAS][KEYPAD_COLUMNAS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
// Keypad necesita arreglos modificables; se copian los pines de config.h
static byte filas[KEYPAD_FILAS]       = {PINES_FILAS[0], PINES_FILAS[1], PINES_FILAS[2], PINES_FILAS[3]};
static byte columnas[KEYPAD_COLUMNAS] = {PINES_COLUMNAS[0], PINES_COLUMNAS[1], PINES_COLUMNAS[2], PINES_COLUMNAS[3]};
static Keypad teclado(makeKeymap(teclas), filas, columnas, KEYPAD_FILAS, KEYPAD_COLUMNAS);

// ======================= Máquina de estados =======================

#define NUM_TRANSICIONES 23
static StateMachine fsm(NUM_ESTADOS, NUM_TRANSICIONES);

static const char *const NOMBRES[NUM_ESTADOS] = {
  "INICIO", "LECTURA_RFID", "VALIDAR_CLAVE", "CARGAR_PERFIL", "AUTORIZADO",
  "PUERTA_ABIERTA", "ALARMA", "INCORRECTO", "BLOQUEADO", "CAMBIO_CLAVE"
};

// ======================= Datos de la sesión =======================

enum MotivoError  { ERR_TARJETA, ERR_HORARIO, ERR_CLAVE };
enum MotivoAlarma { ALR_INTRUSION, ALR_RUIDO, ALR_PUERTA };

static byte    uidActual[4];
static int8_t  usuarioActual = -1;
static uint8_t intentos = 0;
static MotivoError  motivoError  = ERR_CLAVE;
static MotivoAlarma motivoAlarma = ALR_INTRUSION;

static char    buffer[CLAVE_MAX + 1];     // Clave que se está escribiendo
static uint8_t largo = 0;
static char    primeraNueva[CLAVE_MAX + 1]; // Primera escritura de la clave nueva
static uint8_t faseCambio = 1;            // 1 = "Nueva:", 2 = "Repita:"

static bool rfidValida = false;
static bool claveOK = false;
static bool claveMal = false;
static bool cancelar = false;
static bool requiereCambio = false;
static bool cambioListo = false;

static const char *aviso = nullptr;       // Mensaje temporal en la línea 2
static unsigned long avisoHasta = 0;

static void borrarBuffer() {
  memset(buffer, 0, sizeof(buffer));     // No dejar la clave en memoria
  largo = 0;
}

static void mostrarAviso(const char *texto) {
  aviso = texto;
  avisoHasta = millis() + 1500;
}

// ======================= Condiciones de las transiciones =======================

static bool cPuertaAbierta()  { return puertaAbierta(); }
// Las condiciones de alarma anotan el motivo (no se usan "acciones de transición"
// para que el código funcione con cualquier versión de StateMachineLib).
static bool cIntrusion() {
  if (!puertaAbierta()) return false;
  motivoAlarma = ALR_INTRUSION;
  return true;
}
static bool cPuertaCerrada()  { return !puertaAbierta(); }
static bool cGolpe() {
  if (!tomarGolpe()) return false;
  motivoAlarma = ALR_RUIDO;
  return true;
}
static bool cTarjeta()        { return tomarTarjeta(uidActual); }
static bool cRfidValida()     { return rfidValida; }
static bool cRfidInvalida()   { return !rfidValida; }
static bool cClaveOK()        { return claveOK; }
static bool cClaveMal()       { return claveMal; }
static bool cFinClave()       { return temporizadorVencido(TMR_CLAVE) || cancelar; }
static bool cRequiereCambio() { return requiereCambio; }
static bool cSinCambio()      { return !requiereCambio; }
static bool cCambioListo()    { return cambioListo; }
static bool cFinCambio()      { return temporizadorVencido(TMR_CAMBIO) || cancelar; }
static bool cFinAbierto()     { return temporizadorVencido(TMR_ABIERTO); }
static bool cFinPuerta() {
  if (!temporizadorVencido(TMR_PUERTA)) return false;
  motivoAlarma = ALR_PUERTA;
  return true;
}
static bool cBloquear()       { return temporizadorVencido(TMR_ERROR) && intentos >= MAX_INTENTOS; }
static bool cReintentar()     { return temporizadorVencido(TMR_ERROR) && intentos < MAX_INTENTOS; }
static bool cFinBloqueo()     { return temporizadorVencido(TMR_BLOQUEO); }
static bool cFinAlarma()      { return temporizadorVencido(TMR_ALARMA) && !puertaAbierta(); }

// ======================= Al entrar y salir de cada estado =======================

static void alEntrarComun() {
  limpiarPantalla();
  aviso = nullptr;
  Serial.print(F(">> Estado: "));
  Serial.println(NOMBRES[fsm.GetState()]);
}

static void entrarInicio() {
  ledApagar();
  buzzerApagar();
  activarParpadeo(PARPADEO_NADA);
  borrarBuffer();
  claveOK = claveMal = cancelar = cambioListo = false;
  activarLecturaRFID(true);
  activarDeteccionGolpe(true);
  alEntrarComun();
}

static void salirInicio() {
  activarLecturaRFID(false);
  activarDeteccionGolpe(false);
}

static void entrarLectura() {
  alEntrarComun();
  Serial.print(F("UID leido: "));
  for (uint8_t i = 0; i < 4; i++) {
    if (uidActual[i] < 0x10) Serial.print('0');
    Serial.print(uidActual[i], HEX); Serial.print(' ');
  }
  Serial.println();

  usuarioActual = buscarUsuario(uidActual);
  if (usuarioActual < 0) {
    rfidValida = false;
    motivoError = ERR_TARJETA;
  } else if (!enHorario(usuarioActual)) {
    rfidValida = false;
    motivoError = ERR_HORARIO;
  } else {
    rfidValida = true;
  }
}

static void entrarValidarClave() {
  borrarBuffer();
  claveOK = claveMal = cancelar = false;
  iniciarTemporizador(TMR_CLAVE);
  alEntrarComun();
}

static void salirValidarClave() {
  detenerTemporizador(TMR_CLAVE);
  borrarBuffer();
}

static void entrarCargarPerfil() {
  alEntrarComun();
  const Usuario &u = usuario(usuarioActual);
  fijarPerfilConfort(u.met, u.clo);
  intentos = 0;
  requiereCambio = debeCambiarClave(usuarioActual);
  if (!requiereCambio) registrarUso(usuarioActual);
}

static void entrarCambioClave() {
  borrarBuffer();
  memset(primeraNueva, 0, sizeof(primeraNueva));
  faseCambio = 1;
  cambioListo = cancelar = false;
  ledRGB(0, 0, 255);
  iniciarTemporizador(TMR_CAMBIO);
  alEntrarComun();
}

static void salirCambioClave() {
  detenerTemporizador(TMR_CAMBIO);
  borrarBuffer();
  memset(primeraNueva, 0, sizeof(primeraNueva));
  ledApagar();
}

static void entrarAutorizado() {
  ledRGB(0, 255, 0);
  tonoOK();
  sumarIngreso();
  iniciarTemporizador(TMR_ABIERTO);
  alEntrarComun();
}

static void salirAutorizado() {
  detenerTemporizador(TMR_ABIERTO);
}

static void entrarPuertaAbierta() {
  ledRGB(0, 255, 0);
  iniciarTemporizador(TMR_PUERTA);
  alEntrarComun();
}

static void salirPuertaAbierta() {
  detenerTemporizador(TMR_PUERTA);
  ledApagar();
}

static void entrarAlarma() {
  activarParpadeo(PARPADEO_ALARMA);
  iniciarTemporizador(TMR_ALARMA);
  alEntrarComun();
}

static void salirAlarma() {
  detenerTemporizador(TMR_ALARMA);
  activarParpadeo(PARPADEO_NADA);
  buzzerApagar();
  ledApagar();
}

static void entrarIncorrecto() {
  intentos++;
  ledRGB(0, 0, 255);
  tonoError();
  iniciarTemporizador(TMR_ERROR);
  alEntrarComun();
}

static void salirIncorrecto() {
  detenerTemporizador(TMR_ERROR);
  ledApagar();
}

static void entrarBloqueado() {
  ledRGB(255, 0, 0);
  activarParpadeo(PARPADEO_BLOQUEO);
  iniciarTemporizador(TMR_BLOQUEO);
  alEntrarComun();
}

static void salirBloqueado() {
  intentos = 0;                          // Los intentos vuelven a cero al terminar el bloqueo
  detenerTemporizador(TMR_BLOQUEO);
  activarParpadeo(PARPADEO_NADA);
  buzzerApagar();
  ledApagar();
}

// ======================= Construcción de la máquina =======================

void iniciarFSM() {
  // El orden importa: en cada estado se revisan las transiciones en el orden
  // en que se agregaron, y se toma la primera que se cumpla. Por eso las de
  // intrusión van primero.

  // S0 INICIO
  fsm.AddTransition(S0_INICIO, S6_ALARMA, cIntrusion);
  fsm.AddTransition(S0_INICIO, S6_ALARMA, cGolpe);
  fsm.AddTransition(S0_INICIO, S1_LECTURA_RFID, cTarjeta);

  // S1 LECTURA_RFID
  fsm.AddTransition(S1_LECTURA_RFID, S2_VALIDAR_CLAVE, cRfidValida);
  fsm.AddTransition(S1_LECTURA_RFID, S7_INCORRECTO, cRfidInvalida);

  // S2 VALIDAR_CLAVE
  fsm.AddTransition(S2_VALIDAR_CLAVE, S6_ALARMA, cIntrusion);
  fsm.AddTransition(S2_VALIDAR_CLAVE, S3_CARGAR_PERFIL, cClaveOK);
  fsm.AddTransition(S2_VALIDAR_CLAVE, S7_INCORRECTO, cClaveMal);
  fsm.AddTransition(S2_VALIDAR_CLAVE, S0_INICIO, cFinClave);

  // S3 CARGAR_PERFIL
  fsm.AddTransition(S3_CARGAR_PERFIL, S9_CAMBIO_CLAVE, cRequiereCambio);
  fsm.AddTransition(S3_CARGAR_PERFIL, S4_AUTORIZADO, cSinCambio);

  // S9 CAMBIO_CLAVE
  fsm.AddTransition(S9_CAMBIO_CLAVE, S6_ALARMA, cIntrusion);
  fsm.AddTransition(S9_CAMBIO_CLAVE, S4_AUTORIZADO, cCambioListo);
  fsm.AddTransition(S9_CAMBIO_CLAVE, S0_INICIO, cFinCambio);

  // S4 AUTORIZADO
  fsm.AddTransition(S4_AUTORIZADO, S5_PUERTA_ABIERTA, cPuertaAbierta);
  fsm.AddTransition(S4_AUTORIZADO, S0_INICIO, cFinAbierto);

  // S5 PUERTA_ABIERTA
  fsm.AddTransition(S5_PUERTA_ABIERTA, S0_INICIO, cPuertaCerrada);
  fsm.AddTransition(S5_PUERTA_ABIERTA, S6_ALARMA, cFinPuerta);

  // S7 INCORRECTO
  fsm.AddTransition(S7_INCORRECTO, S6_ALARMA, cIntrusion);
  fsm.AddTransition(S7_INCORRECTO, S8_BLOQUEADO, cBloquear);
  fsm.AddTransition(S7_INCORRECTO, S0_INICIO, cReintentar);

  // S8 BLOQUEADO (los intentos vuelven a cero solo al terminar el bloqueo)
  fsm.AddTransition(S8_BLOQUEADO, S0_INICIO, cFinBloqueo);

  // S6 ALARMA
  fsm.AddTransition(S6_ALARMA, S0_INICIO, cFinAlarma);

  fsm.SetOnEntering(S0_INICIO, entrarInicio);
  fsm.SetOnLeaving (S0_INICIO, salirInicio);
  fsm.SetOnEntering(S1_LECTURA_RFID, entrarLectura);
  fsm.SetOnEntering(S2_VALIDAR_CLAVE, entrarValidarClave);
  fsm.SetOnLeaving (S2_VALIDAR_CLAVE, salirValidarClave);
  fsm.SetOnEntering(S3_CARGAR_PERFIL, entrarCargarPerfil);
  fsm.SetOnEntering(S4_AUTORIZADO, entrarAutorizado);
  fsm.SetOnLeaving (S4_AUTORIZADO, salirAutorizado);
  fsm.SetOnEntering(S5_PUERTA_ABIERTA, entrarPuertaAbierta);
  fsm.SetOnLeaving (S5_PUERTA_ABIERTA, salirPuertaAbierta);
  fsm.SetOnEntering(S6_ALARMA, entrarAlarma);
  fsm.SetOnLeaving (S6_ALARMA, salirAlarma);
  fsm.SetOnEntering(S7_INCORRECTO, entrarIncorrecto);
  fsm.SetOnLeaving (S7_INCORRECTO, salirIncorrecto);
  fsm.SetOnEntering(S8_BLOQUEADO, entrarBloqueado);
  fsm.SetOnLeaving (S8_BLOQUEADO, salirBloqueado);
  fsm.SetOnEntering(S9_CAMBIO_CLAVE, entrarCambioClave);
  fsm.SetOnLeaving (S9_CAMBIO_CLAVE, salirCambioClave);

  fsm.SetState(S0_INICIO, false, true);
}

void actualizarFSM() {
  // Se compara el estado antes y después (en algunas versiones Update() no devuelve nada).
  uint8_t antes = fsm.GetState();
  fsm.Update();
  if (fsm.GetState() != antes) actualizarPantalla();
}

const char *nombreEstado() {
  return NOMBRES[fsm.GetState()];
}

// ======================= Teclado =======================

static void teclaClave(char k) {
  if (k >= '0' && k <= '9') {
    if (largo < CLAVE_MAX) {
      buffer[largo++] = k;
      buffer[largo] = '\0';
    }
    clicTecla();
    iniciarTemporizador(TMR_CLAVE);       // Cada tecla reinicia los 10 s
  } else if (k == '*') {
    if (largo > 0) buffer[--largo] = '\0';
    clicTecla();
    iniciarTemporizador(TMR_CLAVE);
  } else if (k == '#') {
    if (largo < CLAVE_MIN) {
      tonoError();
      mostrarAviso("Min 4 digitos");
      return;
    }
    if (claveCorrecta(usuarioActual, buffer)) {
      claveOK = true;
    } else {
      motivoError = ERR_CLAVE;
      claveMal = true;
    }
    borrarBuffer();
  } else if (k == 'D') {
    cancelar = true;
  }
}

static void teclaCambio(char k) {
  if (k >= '0' && k <= '9') {
    if (largo < CLAVE_MAX) {
      buffer[largo++] = k;
      buffer[largo] = '\0';
    }
    clicTecla();
    iniciarTemporizador(TMR_CAMBIO);
  } else if (k == '*') {
    if (largo > 0) buffer[--largo] = '\0';
    clicTecla();
    iniciarTemporizador(TMR_CAMBIO);
  } else if (k == '#') {
    iniciarTemporizador(TMR_CAMBIO);
    if (faseCambio == 1) {
      if (claveNuevaValida(usuarioActual, buffer)) {
        strcpy(primeraNueva, buffer);
        faseCambio = 2;
      } else {
        tonoError();
        mostrarAviso("No valida");      // Corta, larga o repetida
      }
    } else {
      if (strcmp(buffer, primeraNueva) == 0) {
        cambiarClave(usuarioActual, buffer);
        cambioListo = true;
        Serial.println(F("Clave cambiada y guardada en EEPROM"));
      } else {
        tonoError();
        mostrarAviso("No coincide");
        faseCambio = 1;
        memset(primeraNueva, 0, sizeof(primeraNueva));
      }
    }
    borrarBuffer();
  } else if (k == 'D') {
    cancelar = true;
  }
}

void procesarTeclado() {
  char k = teclado.getKey();
  if (k == NO_KEY) return;

  uint8_t estado = fsm.GetState();
  if (estado == S2_VALIDAR_CLAVE) {
    teclaClave(k);
  } else if (estado == S9_CAMBIO_CLAVE) {
    teclaCambio(k);
  } else {
    return;   // En los demás estados el teclado se ignora (incluido BLOQUEADO)
  }
  actualizarPantalla();
}

// ======================= Pantalla =======================

static void lineaAmbiente(const char *cod) {
  if (hayDatosDHT()) {
    mostrarAmbiente(cod, temperaturaMedia(), humedadMedia());
  } else {
    mostrarEstado(cod, "--.-C --%");
  }
}

void actualizarPantalla() {
  char texto[17];
  bool hayAviso = aviso != nullptr && (long)(avisoHasta - millis()) > 0;

  switch (fsm.GetState()) {
    case S0_INICIO: {
      lineaAmbiente("IDLE");
      // La línea 2 rota cada 3 s: mensaje, confort, luz (y la alerta, si la hay)
      const char *alerta = alertaAmbiente();
      uint8_t opciones = alerta ? 4 : 3;
      uint8_t turno = (millis() / 3000) % opciones;
      if (turno == 0) {
        mostrarMensaje("Acerque tarjeta");
      } else if (turno == 1) {
        float p = pmvActual();
        if (isnan(p)) mostrarMensaje("PMV --");
        else mostrarConfort(p, ppdActual());
      } else if (turno == 2) {
        snprintf(texto, sizeof(texto), "Luz: %s", nivelLuz());
        mostrarMensaje(texto);
      } else {
        mostrarMensaje(alerta);
      }
      break;
    }
    case S1_LECTURA_RFID:
      mostrarEstado("IDLE", "Leyendo");
      mostrarMensaje("Validando UID");
      break;
    case S2_VALIDAR_CLAVE:
      mostrarEstado("IDLE", usuario(usuarioActual).nombre);
      if (hayAviso) mostrarMensaje(aviso);
      else mostrarClave("Clave:", largo);
      break;
    case S3_CARGAR_PERFIL:
      mostrarEstado("IDLE", usuario(usuarioActual).nombre);
      mostrarMensaje("Cargando perfil");
      break;
    case S9_CAMBIO_CLAVE:
      mostrarEstado("IDLE", "Cambio clv");
      if (hayAviso) mostrarMensaje(aviso);
      else mostrarClave(faseCambio == 1 ? "Nueva:" : "Repita:", largo);
      break;
    case S4_AUTORIZADO:
      mostrarEstado("OPEN", "Bienvenido");
      mostrarCuenta("Abra puerta", segundosRestantes(TMR_ABIERTO));
      break;
    case S5_PUERTA_ABIERTA:
      lineaAmbiente("OPEN");
      mostrarCuenta("Cierre en", segundosRestantes(TMR_PUERTA));
      break;
    case S7_INCORRECTO:
      snprintf(texto, sizeof(texto), "Intento %u/%u", intentos, MAX_INTENTOS);
      mostrarEstado("ERR", texto);
      if (motivoError == ERR_TARJETA)      mostrarMensaje("Tarjeta invalida");
      else if (motivoError == ERR_HORARIO) mostrarMensaje("Fuera de horario");
      else                                 mostrarMensaje("Clave incorrecta");
      break;
    case S8_BLOQUEADO:
      mostrarEstado("ALR", "BLOQUEADO");
      mostrarCuenta("Espere", segundosRestantes(TMR_BLOQUEO));
      break;
    case S6_ALARMA:
      if (motivoAlarma == ALR_RUIDO)       mostrarEstado("ALR", "RUIDO");
      else if (motivoAlarma == ALR_PUERTA) mostrarEstado("ALR", "PUERTA");
      else                                 mostrarEstado("ALR", "INTRUSION");
      if (segundosRestantes(TMR_ALARMA) > 0) {
        mostrarCuenta(puertaAbierta() ? "Cierre puerta" : "Alarma", segundosRestantes(TMR_ALARMA));
      } else {
        mostrarMensaje(puertaAbierta() ? "Cierre puerta" : "");
      }
      break;
    default:
      break;
  }
}
