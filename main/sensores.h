/**
 * @file sensores.h
 * @brief Lectura de DHT11, luz, micrófono, sensor Hall y lector RFID.
 *
 * Las lecturas de temperatura, humedad, luz y ruido se guardan con la
 * librería Average para trabajar con promedios y no con lecturas sueltas.
 */
#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>

/** @brief Inicializa el DHT11, el lector RFID y los pines analógicos. */
void iniciarSensores();

// ---------------- DHT11 ----------------

/**
 * @brief Lee el DHT11 y guarda temperatura y humedad en sus promedios.
 * @return true si la lectura fue válida.
 */
bool leerDHT();

/** @brief true si hay al menos una lectura válida del DHT11. */
bool hayDatosDHT();

/** @brief true si el DHT11 lleva FALLAS_DHT lecturas fallidas seguidas (alarma A7). */
bool fallaDHT();

/** @brief Promedio de las últimas 10 temperaturas (°C). */
float temperaturaMedia();

/** @brief Promedio de las últimas 10 humedades (%). */
float humedadMedia();

// ---------------- Luz ----------------

/** @brief Lee el sensor de luz y lo agrega a su promedio. */
void leerLuz();

/**
 * @brief Nivel de luz según el promedio de las últimas 20 lecturas.
 * @return "Poca", "Tenue", "Normal" o "Alta" (umbrales LUZ_POCA, LUZ_TENUE y LUZ_ALTA).
 */
const char *nivelLuz();

// ---------------- Micrófono ----------------

/**
 * @brief Toma una lectura del micrófono y actualiza el mínimo y el máximo del periodo.
 *
 * Se llama en cada vuelta de loop() (tarda unos 0,1 ms). Así el micrófono se
 * escucha de forma continua y un golpe corto no cae "en un hueco" entre lecturas.
 */
void muestrearMicrofono();

/**
 * @brief Entrega la amplitud del sonido desde la última llamada y reinicia la medición.
 *
 * La amplitud es la diferencia entre el máximo y el mínimo leídos en el periodo.
 * La llama taskMic cada P_MIC ms.
 * @return Amplitud medida (0 a 1023).
 */
int leerMicrofono();

/**
 * @brief Decide si una amplitud es un golpe.
 *
 * Debe superar el umbral fijo UMBRAL_GOLPE y además ser mucho mayor que el
 * ruido normal del lugar (media + K_GOLPE * desviación de las últimas lecturas).
 * @param amplitud Amplitud devuelta por leerMicrofono().
 */
bool esGolpe(int amplitud);

// ---------------- Puerta (Hall) ----------------

/** @brief Lee el sensor Hall y actualiza el estado de la puerta. */
void leerPuerta();

/**
 * @brief Estado de la puerta según la última lectura.
 *
 * Con la puerta cerrada el imán queda cerca y la lectura se aleja de HALL_REPOSO
 * (hacia arriba o hacia abajo, según el polo). Si no se aleja, la puerta está abierta.
 */
bool puertaAbierta();

// ---------------- RFID ----------------

/**
 * @brief Revisa si hay una tarjeta nueva y lee su UID.
 * @param uid Arreglo de 4 bytes donde se copia el UID.
 * @return true si se leyó una tarjeta.
 */
bool leerTarjeta(byte uid[4]);

// ---------------- Estadísticas ----------------

/**
 * @brief Imprime por Serial las estadísticas de Average y el histograma de temperatura.
 *
 * Muestra promedio, moda, mínimo, máximo y desviación, y cuántas lecturas
 * caen en cada grado. Sirve para las pruebas 12 y 13 y para calibrar umbrales.
 */
void imprimirEstadisticas();

#endif
