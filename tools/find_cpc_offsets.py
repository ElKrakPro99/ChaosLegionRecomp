#!/usr/bin/env python3
# tools/find_cpc_offsets.py
# Busca valores conocidos de p000.cpc dentro del archivo para encontrar
# dónde se almacenan los offsets de vértices/índices.
import struct, sys

p000 = sys.argv[1] if len(sys.argv) > 1 else "p000.cpc"
data = open(p000, "rb").read()
print(f"[+] {p000}: {len(data)} bytes")

# Leer header
hdr = struct.unpack_from("<12I", data, 0)
magic, nMesh, nMat, nBone, hdrSize, b1, b2, b3, b4, b5, a0, a1 = hdr
print(f"[HDR] nMesh={nMesh} nMat={nMat} nBone={nBone}")
print(f"[HDR] hdrSize=0x{hdrSize:X} b1=0x{b1:X} b2=0x{b2:X} b3=0x{b3:X} b4=0x{b4:X} b5=0x{b5:X}")

b5Start = hdrSize + b1 + b2 + b3 + b4
print(f"[HDR] b5Start = 0x{b5Start:X} ({b5Start})")

# Valores que conocemos de la doc:
known = [
    ("b5Start",         b5Start),
    ("vert_off_b5",     0x367D4),         # offset dentro de B5
    ("vert_abs",        b5Start + 0x367D4),
    ("idx_off_b5",      0x8E674),
    ("idx_abs",         b5Start + 0x8E674),
    ("vert_count",      4092),
    ("idx_count",       12978),
    ("stride",          0x58),
    ("b5Size",          b5),
    ("hdrSize",         hdrSize),
    ("b1Size",          b1),
    ("b2Size",          b2),
    ("b3Size",          b3),
    ("b4Size",          b4),
]

print("\n[+] Buscando valores conocidos (little-endian uint32):")
for name, val in known:
    pat = struct.pack("<I", val)
    occ = []
    pos = 0
    while True:
        i = data.find(pat, pos)
        if i == -1: break
        occ.append(i)
        pos = i + 1
        if len(occ) >= 20: break
    if occ:
        locs = " ".join(f"0x{x:X}" for x in occ[:10])
        more = f" (+{len(occ)-10} más)" if len(occ) > 10 else ""
        print(f"  0x{val:X} ({name:14s}) → {locs}{more}")
    else:
        print(f"  0x{val:X} ({name:14s}) → NO encontrado")

print("\n[+] Interpretación:")
print("  - Si 'vert_off_b5' aparece UNA VEZ en el archivo → ESA es la ubicación")
print("    del campo que guarda el offset de vértices. La estructura a su")
print("    alrededor te dice dónde está en B5/B2.")
print("  - Si aparece MUCHAS VECES → coincidencia, filtrar por contexto.")
print("  - Si NO aparece → el offset se calcula (no se guarda).")