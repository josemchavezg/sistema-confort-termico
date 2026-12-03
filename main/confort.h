/**
 * @file confort.h
 * @brief Cálculo del confort térmico (PMV y PPD, modelo de Fanger) y control del ventilador.
 */
#ifndef CONFORT_H
#define CONFORT_H

#include <Arduino.h>

/**
 * @brief Calcula el PMV según el modelo de Fanger (ISO 7730).
 *
 * La temperatura superficial de la ropa se obtiene de forma iterativa.
 * @param ta  Temperatura del aire (°C).
 * @param tr  Temperatura radiante media (°C). Se supone igual a ta.
 * @param vel Velocidad del aire (m/s).
 * @param rh  Humedad relativa (%).
 * @param met Actividad metabólica (met).
 * @param clo Aislamiento de la ropa (clo).
 * @return PMV, o NAN si el cálculo no converge.
 */
float calcularPMV(float ta, float tr, float vel, float rh, float met, float clo);

/**
 * @brief Porcentaje estimado de personas inconformes.
 * @param pmv Índice PMV.
 * @return PPD en %, mínimo 5 %.
 */
float calcularPPD(float pmv);

/**
 * @brief Deja el pin del relé como salida, con el ventilador apagado. Se llama desde setup().
 */
void iniciarVentilador();

/**
 * @brief Decide si el ventilador debe estar encendido según el PMV.
 *
 * El ventilador va por un relé, así que solo se enciende o se apaga (no hay velocidades).
 * - Calor: se enciende con PMV > PMV_CALOR y se apaga solo cuando baja de PMV_APAGAR (histéresis).
 * - Cómodo: apagado, o encendido para circular aire si ya hubo INGRESOS_VENTILAR ingresos en el día.
 * - Frío: apagado (no hay calefacción).
 *
 * Entre un cambio y otro deben pasar al menos T_MIN_RELE ms.
 * @param pmv      PMV calculado.
 * @param ingresos Ingresos autorizados del día.
 */
void controlarVentilador(float pmv, uint8_t ingresos);

/**
 * @brief Enciende o apaga el ventilador de inmediato (se usa si falla el DHT11).
 * @param encendido true para encender.
 */
void fijarVentilador(bool encendido);

/** @brief true si el ventilador está encendido. */
bool ventiladorEncendido();

#endif
