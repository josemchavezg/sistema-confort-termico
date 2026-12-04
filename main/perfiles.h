/**
 * @file perfiles.h
 * @brief Usuarios guardados en EEPROM: tarjeta, clave, horario y datos de confort.
 *
 * También lleva la hora del día, calculada con millis() a partir de HORA_INICIAL
 * (el profesor pidió no usar un módulo de reloj).
 */
#ifndef PERFILES_H
#define PERFILES_H

#include <Arduino.h>
#include "config.h"

/** @brief Datos de un usuario (Tabla 2 del informe). Se reservan 64 bytes por usuario. */
struct Usuario {
  byte     uid[4];                    ///< UID de la tarjeta RFID
  char     nombre[10];                ///< Nombre que aparece en la pantalla
  char     clave[CLAVE_MAX + 1];      ///< Clave actual (4 a 6 dígitos)
  char     claveAnterior[CLAVE_MAX + 1]; ///< Clave previa, para no repetirla
  uint8_t  usos;                      ///< Veces que se ha usado la clave actual
  uint16_t horaInicio;                ///< Inicio del horario, en minutos del día
  uint16_t horaFin;                   ///< Fin del horario, en minutos del día
  float    met;                       ///< Actividad metabólica
  float    clo;                       ///< Aislamiento de la ropa
};

/**
 * @brief Carga los usuarios de la EEPROM.
 *
 * Si no encuentra la marca de inicialización (primer encendido),
 * escribe los usuarios por defecto.
 */
void iniciarPerfiles();

/** @brief Vuelve a escribir los usuarios por defecto en la EEPROM. */
void restaurarUsuarios();

/**
 * @brief Busca una tarjeta entre los usuarios registrados.
 * @param uid UID de 4 bytes.
 * @return Índice del usuario (0 a NUM_USUARIOS-1) o -1 si no está registrada.
 */
int8_t buscarUsuario(const byte uid[4]);

/**
 * @brief Revisa si la hora actual está dentro del horario del usuario.
 * @param idx Índice del usuario.
 */
bool enHorario(int8_t idx);

/**
 * @brief Compara la clave escrita con la del usuario.
 * @param idx   Índice del usuario.
 * @param clave Clave escrita (texto terminado en '\0').
 */
bool claveCorrecta(int8_t idx, const char *clave);

/**
 * @brief Revisa si una clave nueva se puede aceptar.
 *
 * Debe tener de CLAVE_MIN a CLAVE_MAX dígitos y ser distinta de la actual y de la anterior.
 * @param idx   Índice del usuario.
 * @param nueva Clave propuesta.
 */
bool claveNuevaValida(int8_t idx, const char *nueva);

/**
 * @brief Cambia la clave: la actual pasa a ser la anterior y el ingreso cuenta como primer uso.
 * @param idx   Índice del usuario.
 * @param nueva Clave nueva (ya validada).
 */
void cambiarClave(int8_t idx, const char *nueva);

/** @brief true si el usuario ya usó su clave MAX_USOS_CLAVE veces y debe cambiarla. */
bool debeCambiarClave(int8_t idx);

/** @brief Suma un uso a la clave del usuario y lo guarda en EEPROM. */
void registrarUso(int8_t idx);

/** @brief Acceso de solo lectura a los datos de un usuario. */
const Usuario &usuario(int8_t idx);

// ---------------- Hora ----------------

/** @brief Minutos transcurridos del día actual (0 a 1439). */
uint16_t minutosDelDia();

/** @brief Número de días desde el encendido (para reiniciar el contador de ingresos). */
uint16_t diaActual();

/**
 * @brief Ajusta la hora del sistema.
 * @param hora   0 a 23.
 * @param minuto 0 a 59.
 */
void ajustarHora(uint8_t hora, uint8_t minuto);

/** @brief Imprime por Serial la hora y los usuarios (sin mostrar las claves). */
void imprimirUsuarios();

#endif
