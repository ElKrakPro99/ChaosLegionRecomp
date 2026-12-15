#!/usr/bin/env python3
# tools/compare_cpc_headers.py
# Compara p000 y ct000 buscando el mismo "campo" en la misma posición relativa.
import struct, sys

p000 = sys.argv[1] if len(sys.argv) > 1 else "p000.cpc"
ct000 = sys.argv[2] if len(sys.argv) > 2 else "ct000.cpc"

def read_hdr(path):
    d = open(path, "rb").read()
    h = struct.unpack_from("<12I", d, 0)
    return {
        "data": d, "size": len(d),
        "nMesh": h[1], "nMat": h[2], "nBone": h[3],
        "hdrSize": h[4], "b1": h[5], "b2": h[6], "b3": h[7],
        "b4": h[8], "b5": h[9], "a0": h[10], "a1": h[11],
        "b5Start": h[4] + h[5] + h[6] + h[7] + h[8],
    }

p = read_hdr(p000)
c = read_hdr(ct000)

print(f"{'campo':12s} {'p000':>10s} {'ct000':>10s} {'ratio':>8s}")
print("-" * 45)
for k in ["nMesh","nMat","nBone","hdrSize","b1","b2","b3","b4","b5","b5Start"]:
    pv, cv = p[k], c[k]
    ratio = pv/cv if cv else 0
    print(f"{k:12s} {pv:10d} {cv:10d} {ratio:8.2f}")

# Del archivo p000, buscamos el "field offset" donde está el offset de vértices.
# Si lo encontramos, lo buscamos en ct000 en el mismo field offset (relativo a B5).

# Ejemplo (ajustar según Script 1):
# supongamos que en p000 el offset de vértices está en b5Data + 0x2A0
# busquemos el mismo 0x2A0 en ct000
print("\n[+] Para ct000, prueba leer los primeros uint32 de B5 y buscar")
print("    patrones: ¿0x13E0 = b5Size? ¿vert offsets 3-4 dígitos?")
b5 = c["data"][c["b5Start"]:c["b5Start"] + c["b5"]]
print(f"\n[+] ct000 B5 primeros 128 bytes:")
for i in range(0, min(128, len(b5)), 16):
    chunk = b5[i:i+16]
    hexstr = " ".join(f"{b:02X}" for b in chunk)
    print(f"  +0x{i:03X}: {hexstr}")