"""python plot.py [datos.csv]  -> estadisticas y grafica.png"""
import sys

import matplotlib.pyplot as plt
import pandas as pd

df = pd.read_csv(sys.argv[1] if len(sys.argv) > 1 else "datos.csv",
                 parse_dates=["timestamp"])
df = df.dropna(subset=["timestamp", "temperatura_c", "presion_hpa"])
# descarta valores fuera del rango del sensor
df = df[df["temperatura_c"].between(-40, 85) & df["presion_hpa"].between(300, 1100)]
if df.empty:
    sys.exit("No hay datos validos")

series = [("temperatura_c", "Temperatura (°C)"),
          ("presion_hpa", "Presión (hPa)"),
          ("humedad_pct", "Humedad (%HR)")]
series = [(c, n) for c, n in series if df[c].notna().any()]

print(df[[c for c, _ in series]].describe().round(2))

fig, axes = plt.subplots(len(series), 1, sharex=True, figsize=(10, 8), squeeze=False)
for ax, (column, label) in zip(axes[:, 0], series):
    ax.plot(df["timestamp"], df[column], marker=".")
    ax.set_ylabel(label)
    ax.grid(True)
axes[-1, 0].set_xlabel("Hora")
fig.autofmt_xdate()
fig.tight_layout()
fig.savefig("grafica.png", dpi=150)
plt.show()
