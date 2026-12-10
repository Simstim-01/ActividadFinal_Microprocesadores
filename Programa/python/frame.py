"""Validacion de la trama $ENV,seq,T,P,H*CK"""
from functools import reduce


def parse(line: str):
    """Regresa un dict, o None si la trama es invalida."""
    line = line.strip()
    start = line.rfind("$")
    if start < 0 or "*" not in line[start:]:
        return None
    body, _, ck = line[start + 1:].partition("*")
    try:
        if reduce(lambda a, c: a ^ ord(c), body, 0) != int(ck, 16):
            return None
        tag, seq, t, p, h = body.split(",")
        if tag != "ENV":
            return None
        return {"seq": int(seq), "temperatura_c": float(t),
                "presion_hpa": float(p),
                "humedad_pct": None if h == "NA" else float(h)}
    except ValueError:
        return None
