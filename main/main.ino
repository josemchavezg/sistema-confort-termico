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

/**
 * @brief Inicializa los módulos del sistema.
 */
void setup() {
  Serial.begin(9600);
  // TODO: inicializar LCD, teclado, RFID, sensores, EEPROM, máquina de estados y tareas.
}

/**
 * @brief Ciclo principal: actualiza la máquina de estados y las tareas.
 *
 * No se usa delay(); todos los tiempos se manejan con AsyncTaskLib.
 */
void loop() {
  // TODO: fsm.Update() y Update() de cada tarea.
}
