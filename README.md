# Sistema de Confort Térmico con Control de Acceso

Proyecto final de **Arquitectura Computacional** – Universidad del Cauca, Facultad de Ingeniería Electrónica y Telecomunicaciones (2026).

Sistema hecho en un **Arduino Mega 2560** que controla el ingreso a una sala y cuida que el ambiente sea cómodo para quien entra:

- **Control de acceso en dos pasos:** primero la tarjeta RFID del usuario y después su clave por teclado.
  - Máximo 3 intentos fallidos; al tercero se bloquea 30 s.
  - Cada usuario tiene un horario permitido.
  - La clave se cambia después de 4 usos y no puede repetirse.
- **Vigilancia de la puerta:** un sensor Hall detecta si la puerta está abierta y un micrófono detecta golpes. Ante una intrusión suena una alarma.
- **Confort térmico:** con la temperatura y la humedad del DHT11, más los datos del usuario que entró, se calcula el índice **PMV** (modelo de Fanger). Según ese valor se prende un ventilador.
- **Interfaz:** pantalla LCD 16x2, LED RGB y buzzer. La pantalla muestra el estado del sistema (IDLE, ERR, OPEN o ALR).

## Video de demostración

[Ver el video en YouTube](https://youtu.be/4NGSVDYf-3k)

## Integrantes

- José Manuel Chávez Guancha
- Diego Alexander Vega
- José Miguel Tapia Realpe

## Hardware

| Componente | Uso |
|---|---|
| Arduino Mega 2560 | Microcontrolador |
| Lector RFID MFRC522 + 3 tarjetas | Identificación de usuarios |
| Teclado matricial 4x4 | Ingreso de la clave |
| DHT11 | Temperatura y humedad |
| Sensor de luz KY-018 | Iluminación |
| Micrófono KY-037 | Detección de golpes |
| Sensor Hall KY-024 + imán | Estado de la puerta |
| LCD 16x2 con módulo I2C | Pantalla |
| LED RGB + buzzer pasivo | Indicaciones de acceso y alarmas |
| Ventilador de 12 V + módulo de relé de 5 V + fuente de 12 V | Ventilación automática |

La conexión de cada pin está en [`diagramas/diagrama_conexiones.png`](diagramas/diagrama_conexiones.png) y en [`main/config.h`](main/config.h).

## Librerías

Se instalan desde el Gestor de Librerías del Arduino IDE:

- **StateMachineLib** y **AsyncTaskLib** (Luis Llamas)
- **Average** (Majenko)
- **MFRC522**
- **Keypad**
- **DHT sensor library** (Adafruit)
- **LiquidCrystal I2C** (Frank de Brabander)
- **EEPROM** (viene con el Arduino IDE)

## Estructura del repositorio

```
├── main/         Código del Arduino (abrir main.ino con el Arduino IDE)
├── docs/         Documentación generada con Doxygen
├── diagramas/    Diagrama general, de flujo, máquina de estados y conexiones
└── informe/      Informe final del proyecto
```

## Cómo usarlo

1. Instalar las librerías de la lista anterior.
2. Abrir `main/main.ino` en el Arduino IDE.
3. Seleccionar la placa **Arduino Mega or Mega 2560** y el puerto correspondiente.
4. Compilar y cargar.

## Documentación

La documentación del código se genera con [Doxygen](https://www.doxygen.nl/). Desde la carpeta `main/` se ejecuta:

```
doxygen Doxyfile
```

El resultado queda en `docs/html/index.html`. Para que aparezcan los gráficos de llamadas entre funciones, hay que tener instalado Graphviz.
