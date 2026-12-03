/**
 * @file tareas.h
 * @brief Tareas periódicas y temporizadores con AsyncTaskLib (Tabla 7 del informe).
 *
 * Ninguna tarea usa delay(): cada una revisa con el reloj interno si ya le toca.
 * Las tareas leen sensores, calculan el confort y refrescan la pantalla; los
 * temporizadores miden cuánto lleva la máquina de estados en un estado.
 */
#ifndef TAREAS_H
#define TAREAS_H

#include <Arduino.h>

/** @brief Temporizadores de una sola vez usados por la máquina de estados. */
enum Temporizador {
  TMR_ABIERTO,   ///< 5 s para abrir la puerta (AUTORIZADO)
  TMR_ALARMA,    ///< 5 s mínimos de alarma
  TMR_ERROR,     ///< 3 s mostrando el error (INCORRECTO)
  TMR_CLAVE,     ///< 10 s de inactividad en VALIDAR_CLAVE
  TMR_PUERTA,    ///< 10 s máximos con la puerta abierta
  TMR_CAMBIO,    ///< 15 s de inactividad en CAMBIO_CLAVE
  TMR_BLOQUEO,   ///< 30 s de bloqueo
  NUM_TMR
};

/** @brief Modo de la tarea de parpadeo y sonido. */
enum ModoParpadeo {
  PARPADEO_NADA,     ///< Apagada
  PARPADEO_ALARMA,   ///< LED rojo intermitente y sirena de dos tonos
  PARPADEO_BLOQUEO   ///< Pitido intermitente (el LED rojo queda fijo)
};

/** @brief Crea y arranca las tareas periódicas. Se llama desde setup(). */
void iniciarTareas();

/** @brief Actualiza todas las tareas y temporizadores. Se llama en cada vuelta de loop(). */
void actualizarTareas();

// ---------------- Temporizadores ----------------

/** @brief Arranca (o reinicia) un temporizador. */
void iniciarTemporizador(Temporizador t);

/** @brief Detiene un temporizador sin marcarlo como vencido. */
void detenerTemporizador(Temporizador t);

/** @brief true si el temporizador terminó su tiempo. */
bool temporizadorVencido(Temporizador t);

/** @brief Segundos que le faltan al temporizador (redondeado hacia arriba). */
uint8_t segundosRestantes(Temporizador t);

// ---------------- Control de tareas ----------------

/** @brief Activa o desactiva la búsqueda de tarjetas (solo en INICIO). */
void activarLecturaRFID(bool activa);

/** @brief Activa o desactiva la detección de golpes (solo en INICIO). */
void activarDeteccionGolpe(bool activa);

/** @brief Cambia el modo de la tarea de parpadeo. */
void activarParpadeo(ModoParpadeo modo);

// ---------------- Eventos para la máquina de estados ----------------

/**
 * @brief Entrega la tarjeta leída, si la hay, y borra el evento.
 * @param uid Arreglo de 4 bytes donde se copia el UID.
 */
bool tomarTarjeta(byte uid[4]);

/** @brief true si hubo un golpe; borra el evento. */
bool tomarGolpe();

// ---------------- Confort ----------------

/**
 * @brief Fija el perfil de confort de la última persona que entró.
 * @param met Actividad metabólica.
 * @param clo Aislamiento de la ropa.
 */
void fijarPerfilConfort(float met, float clo);

/** @brief Suma un ingreso autorizado al contador del día. */
void sumarIngreso();

/** @brief Ingresos autorizados en el día. */
uint8_t ingresosHoy();

/** @brief Último PMV calculado (NAN si aún no hay datos). */
float pmvActual();

/** @brief Último PPD calculado (%). */
float ppdActual();

/** @brief Texto de la alerta de ambiente activa ("CALOR!", "FRIO!", "ERR DHT") o nullptr. */
const char *alertaAmbiente();

#endif
