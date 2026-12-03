/**
 * @file confort.cpp
 * @brief Implementación del PMV/PPD de Fanger y del control del ventilador.
 */
#include "confort.h"
#include "config.h"
#include <math.h>

static bool encendido = false;
static bool porCalor = false;             // true si está encendido por calor (para la histéresis)
static unsigned long ultimoCambio = 0;
static bool primerCambio = true;

float calcularPMV(float ta, float tr, float vel, float rh, float met, float clo) {
  // Presión parcial del vapor de agua (Pa)
  float pa = rh * 10.0f * expf(16.6536f - 4030.183f / (ta + 235.0f));

  float icl = 0.155f * clo;        // Aislamiento de la ropa (m²K/W)
  float m   = met * 58.15f;        // Tasa metabólica (W/m²)
  float mw  = m;                   // Trabajo mecánico externo = 0

  // Factor de superficie de la ropa
  float fcl = (icl <= 0.078f) ? 1.0f + 1.29f * icl : 1.05f + 0.645f * icl;

  float hcf = 12.1f * sqrtf(vel);  // Convección forzada
  float taa = ta + 273.0f;
  float tra = tr + 273.0f;

  // Cálculo iterativo de la temperatura superficial de la ropa
  float tcla = taa + (35.5f - ta) / (3.5f * icl + 0.1f);
  float p1 = icl * fcl;
  float p2 = p1 * 3.96f;
  float p3 = p1 * 100.0f;
  float p4 = p1 * taa;
  float p5 = 308.7f - 0.028f * mw + p2 * powf(tra / 100.0f, 4);
  float xn = tcla / 100.0f;
  float xf = tcla / 50.0f;
  float hc = hcf;
  uint8_t n = 0;

  while (fabsf(xn - xf) > 0.00015f) {
    xf = (xf + xn) / 2.0f;
    float hcn = 2.38f * powf(fabsf(100.0f * xf - taa), 0.25f);
    hc = (hcf > hcn) ? hcf : hcn;
    xn = (p5 + p4 * hc - p2 * powf(xf, 4)) / (100.0f + p3 * hc);
    if (++n > 150) return NAN;     // No converge
  }
  float tcl = 100.0f * xn - 273.0f;

  // Pérdidas de calor
  float hl1 = 3.05e-3f * (5733.0f - 6.99f * mw - pa);           // Difusión por la piel
  float hl2 = (mw > 58.15f) ? 0.42f * (mw - 58.15f) : 0.0f;      // Sudor
  float hl3 = 1.7e-5f * m * (5867.0f - pa);                      // Respiración latente
  float hl4 = 0.0014f * m * (34.0f - ta);                        // Respiración seca
  float hl5 = 3.96f * fcl * (powf(xn, 4) - powf(tra / 100.0f, 4)); // Radiación
  float hl6 = fcl * hc * (tcl - ta);                             // Convección

  float ts = 0.303f * expf(-0.036f * m) + 0.028f;
  return ts * (mw - hl1 - hl2 - hl3 - hl4 - hl5 - hl6);
}

float calcularPPD(float pmv) {
  return 100.0f - 95.0f * expf(-0.03353f * powf(pmv, 4) - 0.2179f * pmv * pmv);
}

// Nivel del pin que activa o desactiva el relé
#if RELE_ACTIVO_BAJO
  #define RELE_ON  LOW
  #define RELE_OFF HIGH
#else
  #define RELE_ON  HIGH
  #define RELE_OFF LOW
#endif

void iniciarVentilador() {
  // Primero el nivel de "apagado" y luego la salida: así el relé no da un chasquido al arrancar.
  digitalWrite(PIN_FAN, RELE_OFF);
  pinMode(PIN_FAN, OUTPUT);
  encendido = false;
}

void fijarVentilador(bool on) {
  if (on != encendido) {
    ultimoCambio = millis();
    primerCambio = false;
  }
  encendido = on;
  digitalWrite(PIN_FAN, on ? RELE_ON : RELE_OFF);
}

void controlarVentilador(float pmv, uint8_t ingresos) {
  if (isnan(pmv)) return;

  bool deseado;
  if (pmv > PMV_CALOR || (porCalor && pmv >= PMV_APAGAR)) {
    deseado = true;                                 // Calor
    porCalor = true;
  } else {
    porCalor = false;
    if (pmv >= PMV_FRIO) {
      deseado = (ingresos >= INGRESOS_VENTILAR);   // Cómodo: circular aire si hubo muchos ingresos
    } else {
      deseado = false;                              // Frío: no hay calefacción
    }
  }

  // Un relé tiene vida limitada: no se cambia antes de T_MIN_RELE desde el último cambio.
  if (deseado != encendido && !primerCambio && millis() - ultimoCambio < T_MIN_RELE) return;
  fijarVentilador(deseado);
}

bool ventiladorEncendido() {
  return encendido;
}
