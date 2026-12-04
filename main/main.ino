/**
 * @file main.ino
 * @brief Programa principal del Sistema de Confort Térmico con Control de Acceso.
 *
 * Control de acceso con RFID y clave, más monitoreo de confort térmico (PMV),
 * en un Arduino Mega 2560. Proyecto final de Arquitectura Computacional,
 * Universidad del Cauca.
 *
 * El programa nunca usa delay(): en cada vuelta de loop() se lee el teclado,
 * se actualizan las tareas (AsyncTaskLib) y se revisa la máquina de estados
 * (StateMachineLib). Así el monitoreo del ambiente sigue funcionando aunque
 * el acceso esté bloqueado o esperando una clave.
 *
 * Comandos por el monitor serie (9600 baudios, "Nueva línea"):
 * - S        Estadísticas de los sensores (Average) y lista de usuarios
 * - H hh:mm  Ajusta la hora del sistema (por ejemplo H 15:00)
 * - R        Restaura los usuarios y claves por defecto en la EEPROM
 * - ?        Ayuda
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
#include "sensores.h"
#include "confort.h"
#include "perfiles.h"
#include "tareas.h"
#include "fsm.h"

/**
 * @brief Imprime la lista de comandos del monitor serie.
 */
void imprimirAyuda() {
  Serial.println(F("Comandos: S = estadisticas | H hh:mm = ajustar hora | R = restaurar usuarios | ? = ayuda"));
}

/**
 * @brief Lee y ejecuta los comandos que llegan por el monitor serie.
 *
 * Lee carácter por carácter sin bloquear, y ejecuta el comando al recibir
 * el salto de línea.
 */
void atenderSerial() {
  static char linea[16];
  static uint8_t n = 0;

  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (n < sizeof(linea) - 1) linea[n++] = c;
      continue;
    }
    linea[n] = '\0';
    n = 0;

    char cmd = toupper(linea[0]);
    if (cmd == 'S') {
      imprimirEstadisticas();
      imprimirUsuarios();
    } else if (cmd == 'H') {
      int h = -1, m = 0;
      if (sscanf(linea + 1, " %d:%d", &h, &m) >= 1 && h >= 0 && h < 24 && m >= 0 && m < 60) {
        ajustarHora(h, m);
        imprimirUsuarios();
      } else {
        Serial.println(F("Formato: H 15:00"));
      }
    } else if (cmd == 'R') {
      restaurarUsuarios();
      Serial.println(F("Usuarios restaurados"));
      imprimirUsuarios();
    } else if (cmd == '?') {
      imprimirAyuda();
    }
  }
}

/**
 * @brief Inicializa los módulos del sistema.
 */
void setup() {
  Serial.begin(9600);
  iniciarInterfaz();
  mostrarEstado("IDLE", "Iniciando");
  mostrarMensaje("Confort termico");

  iniciarPerfiles();     // Usuarios desde la EEPROM
  iniciarSensores();     // DHT11, RFID, analógicos
  iniciarVentilador();  // Relé del ventilador apagado
  iniciarTareas();       // Tareas periódicas (AsyncTaskLib)
  iniciarFSM();          // Máquina de estados (StateMachineLib), arranca en INICIO

  Serial.println(F("Sistema de Confort Termico con Control de Acceso"));
  imprimirAyuda();
  imprimirUsuarios();
}

/**
 * @brief Ciclo principal: teclado, tareas y máquina de estados.
 *
 * No se usa delay(); todos los tiempos se manejan con AsyncTaskLib.
 */
void loop() {
  procesarTeclado();     // El teclado se lee en cada vuelta para no perder teclas
  actualizarTareas();
  actualizarFSM();
  atenderSerial();
}
