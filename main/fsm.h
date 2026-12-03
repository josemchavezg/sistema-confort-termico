/**
 * @file fsm.h
 * @brief Máquina de estados del control de acceso (StateMachineLib) y manejo del teclado.
 *
 * Diez estados (Tabla 8 del informe). El sistema siempre está en uno solo, y
 * cambia cuando se cumple una condición concreta: una tarjeta, una clave,
 * la puerta o un temporizador.
 */
#ifndef FSM_H
#define FSM_H

#include <Arduino.h>

/** @brief Estados del control de acceso. Entre corchetes, el código que muestra la pantalla. */
enum Estado {
  S0_INICIO,          ///< [IDLE] Espera una tarjeta
  S1_LECTURA_RFID,    ///< [IDLE] Valida la tarjeta y el horario
  S2_VALIDAR_CLAVE,   ///< [IDLE] Pide la clave
  S3_CARGAR_PERFIL,   ///< [IDLE] Carga met/clo y revisa los usos de la clave
  S4_AUTORIZADO,      ///< [OPEN] Puede abrir la puerta
  S5_PUERTA_ABIERTA,  ///< [OPEN] Puerta abierta, cuenta para cerrar
  S6_ALARMA,          ///< [ALR]  Intrusión, ruido o puerta abierta mucho tiempo
  S7_INCORRECTO,      ///< [ERR]  Tarjeta, horario o clave inválidos
  S8_BLOQUEADO,       ///< [ALR]  Bloqueo por 3 intentos fallidos
  S9_CAMBIO_CLAVE,    ///< [IDLE] Cambio obligatorio de clave
  NUM_ESTADOS
};

/** @brief Crea los estados y transiciones y arranca en INICIO. */
void iniciarFSM();

/** @brief Revisa si toca cambiar de estado. Se llama en cada vuelta de loop(). */
void actualizarFSM();

/**
 * @brief Lee el teclado y procesa la tecla según el estado.
 *
 * Se llama directamente en loop(): la librería Keypad no frena el programa
 * y así no se pierde ninguna tecla.
 */
void procesarTeclado();

/** @brief Escribe en la pantalla lo que corresponde al estado actual (lo llama taskLCD). */
void actualizarPantalla();

/** @brief Nombre del estado actual, para el monitor serie. */
const char *nombreEstado();

#endif
