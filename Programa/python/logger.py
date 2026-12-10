"""Registra las tramas en CSV.

  python logger.py --port COM5               (puerto serie, pyserial)
  python logger.py --scan                    (busca la direccion del HM-10)
  python logger.py --ble AA:BB:CC:DD:EE:FF   (Bluetooth de la PC, bleak)
"""
import argparse
import asyncio
import csv
from datetime import datetime
from pathlib import Path

from frame import parse

FIELDS = ["timestamp", "seq", "temperatura_c", "presion_hpa", "humedad_pct"]
UART_CHAR = "0000ffe1-0000-1000-8000-00805f9b34fb"   # HM-10


def save(line, writer, file):
    data = parse(line)
    if data is None:
        print("Descartada:", line.strip())
        return
    data["timestamp"] = datetime.now().isoformat(timespec="seconds")
    writer.writerow(data)
    file.flush()
    print(data)


def run_serial(port, writer, file):
    import serial
    with serial.Serial(port, 9600, timeout=3) as ser:
        while True:
            raw = ser.readline()
            if raw:
                save(raw.decode("ascii", errors="replace"), writer, file)


async def run_ble(address, writer, file):
    from bleak import BleakClient
    buffer = bytearray()

    def on_data(_, chunk):
        buffer.extend(chunk)            # BLE entrega la linea en pedazos
        while b"\n" in buffer:
            line, _, rest = bytes(buffer).partition(b"\n")
            buffer[:] = rest
            save(line.decode("ascii", errors="replace"), writer, file)

    async with BleakClient(address) as client:
        await client.start_notify(UART_CHAR, on_data)
        while client.is_connected:
            await asyncio.sleep(1)
    print("Conexion BLE perdida")


async def scan():
    from bleak import BleakScanner
    for device in await BleakScanner.discover(timeout=8):
        print(device.address, device.name)


def main():
    ap = argparse.ArgumentParser()
    source = ap.add_mutually_exclusive_group(required=True)
    source.add_argument("--port")
    source.add_argument("--ble")
    source.add_argument("--scan", action="store_true")
    ap.add_argument("--out", default="datos.csv")
    args = ap.parse_args()

    if args.scan:
        asyncio.run(scan())
        return

    new = not Path(args.out).exists() or Path(args.out).stat().st_size == 0
    with open(args.out, "a", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=FIELDS)
        if new:
            writer.writeheader()
        try:
            if args.port:
                run_serial(args.port, writer, file)
            else:
                asyncio.run(run_ble(args.ble, writer, file))
        except KeyboardInterrupt:
            print("\nRegistro detenido")


if __name__ == "__main__":
    main()
