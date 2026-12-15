#!/usr/bin/env python3
# tools/find_b5_struct.py (v2 — busca en TODOS los bloques)
import struct, sys

path = sys.argv[1]
data = open(path, "rb").read()

hdr = struct.unpack_from("<12I", data, 0)
nMesh, nMat, nBone = hdr[1], hdr[2], hdr[3]
hdrSize, b1, b2, b3, b4, b5 = hdr[4], hdr[5], hdr[6], hdr[7], hdr[8], hdr[9]

blocks = {
    "B1": (hdrSize, hdrSize + b1),
    "B2": (hdrSize + b1, hdrSize + b1 + b2),
    "B3": (hdrSize + b1 + b2, hdrSize + b1 + b2 + b3),
    "B4": (hdrSize + b1 + b2 + b3, hdrSize + b1 + b2 + b3 + b4),
    "B5": (hdrSize + b1 + b2 + b3 + b4, hdrSize + b1 + b2 + b3 + b4 + b5),
}

print(f"[+] {path}")
print(f"[+] nMesh={nMesh} nMat={nMat} nBone={nBone}")

# Buscar patrón nMesh @ +4, nMat @ +0xC, nBone @ +0x14 en TODOS los bloques
for bname, (bstart, bend) in blocks.items():
    print(f"\n[+] Buscando en {bname} (0x{bstart:X}..0x{bend:X}, {bend-bstart} bytes)")
    b = data[bstart:bend]
    pat_mesh = struct.pack("<I", nMesh)
    pos = 0
    hits = 0
    while True:
        i = b.find(pat_mesh, pos)
        if i == -1: break
        if i + 0x14 + 4 <= len(b):
            if struct.unpack_from("<I", b, i + 8)[0] == nMat:
                if struct.unpack_from("<I", b, i + 0x10)[0] == nBone:
                    esi = i - 4
                    print(f"  ✓ esi = 0x{bstart + esi:X}  (dentro de {bname} + 0x{esi:X})")
                    hits += 1
        pos = i + 1
        if hits >= 10: break
    if hits == 0:
        print(f"  ✗ No encontrado")