# Estación ambiental: ATmega328P + BME280 + HM-10

## Conexiones (Arduino Uno)
| Módulo | Uno | Nota |
|---|---|---|
| BME280 VCC / GND | 3.3V o 5V / GND | 5V solo si el módulo tiene regulador y adaptador de nivel |
| BME280 SDA / SCL | A4 / A5 | Un módulo de 3.3 V no necesita pull-ups a 5 V |
| HM-10 VCC / GND | según el módulo / GND | Revisar la serigrafía |
| HM-10 RXD | D1 (TX) con divisor | 1 kΩ en serie y 2 kΩ a GND |
| HM-10 TXD | sin conectar | El firmware solo transmite |

Desconecta D1 del HM-10 si falla la carga del programa.

## Firmware
Abrir esta carpeta en VS Code con PlatformIO y usar **Build**, **Upload** y **Monitor** (9600).

## PC
    cd python
    pip install -r requirements.txt
    python logger.py --port COM5
    python plot.py datos.csv

El HM-10 es Bluetooth Low Energy y normalmente **no crea un puerto COM** al emparejarlo.
- `--port`: sirve con un segundo HM-10 (central) conectado por USB-serie, o con el USB del Arduino para pruebas.
- `--ble`: usa el Bluetooth de la PC (`python logger.py --scan` para hallar la dirección).

## Trama
`$ENV,seq,temp_C,pres_hPa,hum_pct*CK`
