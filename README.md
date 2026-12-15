# Servomotor embebido PID con ATtiny85

Este proyecto implementa un servomotor de posición usando un motor DC con
realimentación por potenciómetro. Un ATtiny85 lee la posición del eje, la
compara con una consigna y controla el motor mediante un driver de puente H.

No se trata de un servo RC: la posición se regula por software con un
controlador PID.

## Funcionamiento

1. El potenciómetro acoplado al eje entrega una señal analógica proporcional
   a la posición. El ATtiny85 la lee con su ADC de 10 bits.
2. La lectura se convierte a un rango aproximado de 0 a 180 grados.
3. La consigna se recibe como un byte por UART de software a 9600 baudios.
   Al iniciar, la consigna predeterminada es 90 grados.
4. El programa calcula el error y aplica un PID. La salida se limita al rango
   -255 a 255 y determina el sentido y el PWM del motor.
5. El PWM se genera con el Timer0 en los pines OC0A y OC0B. Solo se activa la
   salida correspondiente al sentido de giro solicitado.

Los parámetros PID actuales son `kp = 13.0`, `ki = 0.5` y `kd = 0.4`. El
programa limita el término integral a ±255 y espera 5 ms al final de cada
iteración.

## Componentes

- ATtiny85.
- Motor DC con potenciómetro acoplado mecánicamente al eje.
- Driver de motor DC tipo puente H, con entradas compatibles con señales PWM.
- Fuente adecuada para el motor y alimentación regulada para el ATtiny85.
- Conexiones para UART de nivel lógico compatible con el microcontrolador.

El driver y el motor deben seleccionarse según la tensión y la corriente
requeridas por el motor. No alimentes el motor desde un pin del ATtiny85.

## Conexiones del ATtiny85

Los pines siguientes corresponden al encapsulado DIP de 8 pines; para otro
encapsulado, consulta su hoja de datos.

| Señal | Puerto / función | Pin DIP | Conexión |
|---|---|---:|---|
| PWM sentido 1 | PB0 / OC0A | 5 | Entrada de control PWM del driver |
| PWM sentido 2 | PB1 / OC0B | 6 | Segunda entrada de control PWM del driver |
| Salida auxiliar | PB2 | 7 | Salida que cambia de estado al recibir el comando `200` |
| Potenciómetro | PB3 / ADC3 | 2 | Cursor (terminal central) del potenciómetro |
| UART RX | PB4 | 3 | TX del dispositivo que envía las consignas |
| Alimentación | VCC | 8 | Alimentación regulada según la hoja de datos |
| Tierra | GND | 4 | Tierra común |

Conecta los extremos del potenciómetro a VCC y GND. La tierra del ATtiny85,
del driver y del dispositivo UART debe ser común. Verifica la tabla de verdad
del driver antes de conectarlo: este firmware usa dos señales PWM, una por
cada sentido, y no está configurado para un modelo de driver específico.

## Comandos UART

Envía bytes individuales a **9600 baudios**:

| Byte recibido | Acción |
|---:|---|
| `1` a `181` | Establece la consigna entre 0° y 180° (`byte - 1`) |
| `200` | Alterna el estado de PB2 |
| Cualquier otro valor | No actualiza la consigna |

La entrada es un byte binario, no texto decimal. Por ejemplo, para solicitar
90°, envía el byte cuyo valor es `91` (no los caracteres `"91"`). No se
requieren terminadores de línea.

## Compilación y carga

El proyecto está preparado para **Atmel Studio 7** y el toolchain AVR-GCC:

1. Abre `Servomotor_propio.atsln`.
2. Selecciona la configuración `Debug` o `Release` y compila el proyecto.
3. Programa el archivo `.hex` generado en el ATtiny85 con un programador AVR
   compatible y la configuración de reloj adecuada.

El firmware define `F_CPU` como 8 MHz y el proyecto configura el oscilador
interno del ATtiny85 a 8 MHz. Asegúrate de que los fusibles y el programador
sean coherentes con esa configuración.

## Archivos principales

- `Servomotor_propio/main.c`: configuración de pines, ADC, PWM, temporizador
  y controlador PID.
- `Servomotor_propio/SoftwareUART.c` y `SoftwareUART.h`: UART por software
  para la recepción de comandos.

## Ajustes y puesta en marcha

- Ajusta `kp`, `ki` y `kd` según la carga, el motor y la mecánica. Comienza
  con el motor sin carga y aumenta gradualmente la respuesta.
- Comprueba el sentido del potenciómetro y del motor. Si la realimentación
  hace que el error aumente en vez de reducirse, corrige el sentido de giro
  o la conexión mecánica.
- Ajusta la alimentación, el driver y los límites mecánicos para evitar
  sobrecorriente o daños al mecanismo.
- La conversión de ADC a grados supone que el recorrido útil del potenciómetro
  corresponde aproximadamente a 0–180°. Calibra esta relación para el montaje
  real.
