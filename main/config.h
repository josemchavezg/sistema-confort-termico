/**
 * @file config.h
 * @brief Pines, tiempos y límites del sistema, reunidos en un solo lugar.
 *
 * Si cambia una conexión o hay que calibrar un sensor, solo se edita este archivo.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ---------------- RFID MFRC522 (SPI: MISO 50, MOSI 51, SCK 52) ----------------
#define PIN_RFID_SS   53   ///< SDA / SS del lector RFID
#define PIN_RFID_RST  9    ///< Reset del lector RFID

// ---------------- Teclado 4x4 ----------------
#define KEYPAD_FILAS     4
#define KEYPAD_COLUMNAS  4
const byte PINES_FILAS[KEYPAD_FILAS]       = {22, 24, 26, 28}; ///< R1 a R4
const byte PINES_COLUMNAS[KEYPAD_COLUMNAS] = {30, 32, 34, 36}; ///< C1 a C4

// ---------------- LCD 16x2 con módulo I2C (SDA 20, SCL 21) ----------------
#define LCD_DIR       0x27  ///< Dirección I2C del módulo (obtenida con el escáner I2C)
#define LCD_COLUMNAS  16    ///< Caracteres por línea
#define LCD_FILAS     2     ///< Número de líneas

// ---------------- Sensores ----------------
#define PIN_DHT    7    ///< Dato del DHT11 (con pull-up de 10 kΩ)
#define PIN_LUZ    A0   ///< Sensor de luz KY-018
#define PIN_MIC    A1   ///< Micrófono KY-037
#define PIN_HALL   A2   ///< Sensor Hall KY-024 (salida analógica A0)

// ---------------- Actuadores ----------------
#define PIN_LED_R   44  ///< LED RGB rojo (PWM)
#define PIN_LED_G   46  ///< LED RGB verde (PWM)
#define PIN_LED_B   48  ///< LED RGB azul (sin PWM: solo encendido o apagado)
#define PIN_BUZZER  8   ///< Buzzer
#define PIN_FAN     6   ///< Entrada IN del módulo relé que enciende el ventilador de 12 V

// ---------------- Control de acceso ----------------
#define MAX_INTENTOS       3     ///< Intentos fallidos antes del bloqueo
#define MAX_USOS_CLAVE     4     ///< Usos permitidos antes de cambiar la clave
#define NUM_USUARIOS       3     ///< Tarjetas registradas
#define HORA_INICIAL       7     ///< Hora (0-23) a la que se enciende el equipo

// ---------------- Tiempos (ms) ----------------
#define T_ABIERTO     5000UL   ///< Tiempo para abrir la puerta (AUTORIZADO)
#define T_ALARMA      5000UL   ///< Duración mínima de la alarma
#define T_ERROR       3000UL   ///< Duración del estado INCORRECTO
#define T_CLAVE      10000UL   ///< Inactividad en VALIDAR_CLAVE
#define T_PUERTA     10000UL   ///< Tiempo máximo con la puerta abierta
#define T_CAMBIO     15000UL   ///< Inactividad en CAMBIO_CLAVE
#define T_BLOQUEO    30000UL   ///< Duración del bloqueo

// ---------------- Periodos de las tareas (ms) ----------------
#define P_MIC        50UL
#define P_HALL      100UL
#define P_RFID      200UL
#define P_BLINK     250UL
#define P_LUZ       500UL
#define P_LCD       500UL
#define P_DHT      2000UL
#define P_CONFORT  5000UL

// ---------------- Calibración de sensores ----------------
#define USAR_HALL       0     ///< 1 = vigilar la puerta. 0 = puerta siempre "cerrada" (para probar sin imán)
#define HALL_REPOSO     512   ///< Lectura del Hall sin imán (medida: 512)
#define HALL_MARGEN     100   ///< Desvío desde el reposo que indica imán cerca (calibrar con el imán)
#define UMBRAL_GOLPE    300   ///< Amplitud del micrófono que cuenta como golpe (silencio 1, aplauso 984; falta medir voz)
#define K_GOLPE         4.0f  ///< Además del umbral, el golpe debe superar media + K_GOLPE * desviación del ruido
#define LUZ_BAJA        300   ///< Promedio de luz por debajo del cual se considera "Baja" (calibrar)
#define LUZ_ALTA        800   ///< Promedio de luz por encima del cual se considera "Alta" (calibrar)

// ---------------- Claves ----------------
#define CLAVE_MIN       4     ///< Dígitos mínimos de una clave
#define CLAVE_MAX       6     ///< Dígitos máximos de una clave

// ---------------- Confort ----------------
#define PMV_CALOR        0.5f   ///< Encima de este valor se prende el ventilador
#define PMV_APAGAR       0.4f   ///< Debajo de este valor se apaga (margen)
#define PMV_FRIO        -0.5f   ///< Debajo de este valor se avisa frío
#define VEL_AIRE         0.1f   ///< Velocidad del aire supuesta (m/s)
#define INGRESOS_VENTILAR  3    ///< Ingresos del día a partir de los cuales se ventila aunque esté cómodo
#define RELE_ACTIVO_BAJO 1      ///< 1 si el relé se activa con LOW (la mayoría de módulos); 0 si con HIGH
#define T_MIN_RELE   30000UL    ///< Tiempo mínimo entre cambios del relé (ms), para no desgastar los contactos
#define PMV_ALERTA       1.5f   ///< |PMV| por encima del cual se cuenta tiempo para la alerta A6
#define T_ALERTA     60000UL    ///< Tiempo fuera de rango antes de la alerta A6 (ms)
#define P_PITIDO_ALERTA 30000UL ///< Cada cuánto pita la alerta A6 (ms)
#define MET_DEFECTO      1.2f   ///< met usado antes de que entre alguien
#define CLO_DEFECTO      0.7f   ///< clo usado antes de que entre alguien
#define FALLAS_DHT       3      ///< Lecturas fallidas seguidas para la alarma A7

#endif
