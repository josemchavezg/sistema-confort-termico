/**
 * @file main.ino
 * @brief Programa principal del Sistema de Confort Térmico con Control de Acceso.
 *
 * Control de acceso con RFID y clave, más monitoreo de confort térmico (PMV),
 * en un Arduino Mega 2560. Proyecto final de Arquitectura Computacional,
 * Universidad del Cauca.
 *
 * @author José Manuel Chávez Guancha
 * @author Diego Alexander Vega
 * @author José Miguel Tapia Realpe
 * @date 2026
 *
 * @image html maquina_estados.png "Máquina de estados del control de acceso"
 */

#include "config.h"
#include "interfaz.h"

// ---------------------------------------------------------------------------
// PRUEBA TEMPORAL DEL MÓDULO INTERFAZ.
// Recorre las pantallas de la Tabla 6 del informe, una cada 2 segundos,
// usando millis() (sin delay). Se reemplaza cuando se integre la máquina de estados.
// ---------------------------------------------------------------------------
static uint8_t paso = 0;
static unsigned long ultimoCambio = 0;
static unsigned long ultimoBlink = 0;

/**
 * @brief Muestra una de las pantallas de prueba.
 * @param n Número de la pantalla.
 */
void pantallaDePrueba(uint8_t n) {
  limpiarPantalla();
  buzzerApagar();
  ledApagar();
  switch (n) {
    case 0: mostrarAmbiente("IDLE", 24.6, 58.2); mostrarMensaje("Acerque tarjeta");          break;
    case 1: mostrarAmbiente("IDLE", 24.6, 58.2); mostrarConfort(0.3, "OK");                  break;
    case 2: mostrarEstado("IDLE", "Operario");   mostrarClave("Clave:", 4); clicTecla();     break;
    case 3: mostrarEstado("OPEN", "Bienvenido"); mostrarCuenta("Abra puerta", 5); ledRGB(0, 255, 0); tonoOK(); break;
    case 4: mostrarEstado("ERR", "Intento 2/3"); mostrarMensaje("Clave incorrecta"); ledRGB(0, 0, 255); tonoError(); break;
    case 5: mostrarEstado("ALR", "BLOQUEADO");   mostrarCuenta("Espere", 30); ledRGB(255, 0, 0); break;
    case 6: mostrarEstado("ALR", "INTRUSION");   mostrarCuenta("Cierre puerta", 5);           break;
  }
}

/**
 * @brief Inicializa los módulos del sistema.
 */
void setup() {
  Serial.begin(9600);
  iniciarInterfaz();
  pantallaDePrueba(paso);
  ultimoCambio = millis();
}

/**
 * @brief Ciclo principal (por ahora, solo la prueba de la interfaz).
 */
void loop() {
  unsigned long ahora = millis();

  if (ahora - ultimoCambio >= 2000) {   // Cambiar de pantalla cada 2 s
    ultimoCambio = ahora;
    paso = (paso + 1) % 7;
    pantallaDePrueba(paso);
  }

  // En BLOQUEADO: pitido intermitente. En ALARMA: LED rojo parpadeando y sirena.
  if (ahora - ultimoBlink >= P_BLINK) {
    ultimoBlink = ahora;
    if (paso == 5) pitido();
    if (paso == 6) { parpadeoRojo(); sirena(); }
  }
}
