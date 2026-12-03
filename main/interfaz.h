/**
 * @file interfaz.h
 * @brief Interfaz con el usuario: pantalla LCD I2C, LED RGB y buzzer.
 *
 * El resto del programa solo llama estas funciones; no necesita saber
 * qué pantalla o qué buzzer hay detrás. La librería de la LCD se usa
 * únicamente dentro de interfaz.cpp.
 */
#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <Arduino.h>

// ======================= Inicio =======================

/**
 * @brief Prepara la LCD, los pines del LED RGB y el buzzer.
 *
 * Se llama una sola vez desde setup().
 */
void iniciarInterfaz();

// ======================= Pantalla =======================

/**
 * @brief Escribe la línea 1: código de estado y un dato corto.
 * @param cod     Código del estado: "IDLE", "ERR", "OPEN" o "ALR".
 * @param detalle Texto que va después del código (por ejemplo "Operario").
 */
void mostrarEstado(const char *cod, const char *detalle);

/**
 * @brief Escribe la línea 1 con el estado y el ambiente: "IDLE 24.6C 58%".
 * @param cod Código del estado.
 * @param t   Temperatura en °C.
 * @param hr  Humedad relativa en %.
 */
void mostrarAmbiente(const char *cod, float t, float hr);

/**
 * @brief Escribe un mensaje en la línea 2.
 * @param msg Texto de hasta 16 caracteres.
 */
void mostrarMensaje(const char *msg);

/**
 * @brief Escribe en la línea 2 un mensaje con cuenta regresiva: "Espere 30s".
 *
 * Los segundos van sin cero a la izquierda para que "Cierre puerta 10s"
 * quepa en 16 caracteres.
 * @param msg Texto que va antes de los segundos.
 * @param seg Segundos restantes (0 a 99).
 */
void mostrarCuenta(const char *msg, uint8_t seg);

/**
 * @brief Muestra la clave tapada con asteriscos: "Clave: ****".
 *
 * No recibe la clave, solo cuántos dígitos lleva, para que la clave
 * nunca pase por la pantalla.
 * @param prefijo "Clave:" o "Nueva:".
 * @param n       Cantidad de dígitos escritos.
 */
void mostrarClave(const char *prefijo, uint8_t n);

/**
 * @brief Escribe en la línea 2 el PMV y el nivel de luz: "PMV+0.3 Luz OK".
 * @param pmv Índice PMV calculado.
 * @param luz Texto corto del nivel de luz ("OK", "Baja", "Alta").
 */
void mostrarConfort(float pmv, const char *luz);

/**
 * @brief Borra la pantalla. Usar solo al cambiar de estado, para que no parpadee.
 */
void limpiarPantalla();

// ======================= LED RGB =======================

/**
 * @brief Pone un color en el LED RGB.
 * @param r Rojo (0 a 255).
 * @param g Verde (0 a 255).
 * @param b Azul (0 = apagado; cualquier valor desde 128 = encendido, pin sin PWM).
 */
void ledRGB(byte r, byte g, byte b);

/** @brief Apaga el LED RGB. */
void ledApagar();

/**
 * @brief Alterna el LED rojo entre encendido y apagado.
 *
 * La llama taskBlink cada 250 ms durante la ALARMA.
 */
void parpadeoRojo();

// ======================= Buzzer =======================

/** @brief Tono agudo de confirmación (acceso concedido). */
void tonoOK();

/** @brief Tono grave de error. */
void tonoError();

/** @brief Clic corto al presionar una tecla. */
void clicTecla();

/**
 * @brief Avanza un paso de la sirena de dos tonos.
 *
 * Cada llamada cambia de tono; la llama taskBlink cada 250 ms en ALARMA.
 */
void sirena();

/**
 * @brief Pitido corto; llamado periódicamente da el pitido intermitente de BLOQUEADO.
 */
void pitido();

/** @brief Silencia el buzzer. */
void buzzerApagar();

#endif
