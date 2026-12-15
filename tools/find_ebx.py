#!/usr/bin/env python3
# tools/find_ebx.py
# Busca el bloque (B1..B5) que cumple bStart + *(bStart+0x10) == 0xAB644
# para p000.
import struct, sys

data = open(sys.argv[1], "rb").read()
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

# Puntero esperado de vértices = b5Start + 0x367D4 (por doc)
# Pero también puede ser = b5Start + vert_off
# Vamos a probar cada bloque como base "ebx"
b5Start = hdrSize + b1 + b2 + b3 + b4

# Para p000, sabemos:
#   - offset de vértices dentro de B5 = 0x367D4
#   - offset de índices dentro de B5 = 0x8E674
#   - puntero de vértices real = 0xAB644
#   - puntero de índices real = 0x1034E4
# Si ebx = B5 inicio:
#   *(ebx + 0x10) = 0x367D4
#   *(ebx + 0x14) = 0x8E674

print(f"[+] Buscando bloque 'ebx' tal que bStart + *(bStart+0x10) = 0xAB644")
print(f"[+] y bStart + *(bStart+0x14) = 0x1034E4")
print()

targets_vert = [0xAB644, 0x367D4]  # ptr real o offset
targets_idx  = [0x1034E4, 0x8E674]

for bname, (bs, be) in blocks.items():
    # Leer los 32 bytes del inicio del bloque
    if bs + 0x20 > len(data):
        continue
    header = struct.unpack_from("<8I", data, bs)
    print(f"[+] {bname} @ 0x{bs:X}:")
    for i, val in enumerate(header):
        off = i * 4
        # Ver si bStart + val es un target
        if bs + val in targets_vert:
            print(f"    +0x{off:X}: 0x{val:X}  → bStart+val = 0x{bs+val:X}  ✓ VÉRTICES")
        elif bs + val in targets_idx:
            print(f"    +0x{off:X}: 0x{val:X}  → bStart+val = 0x{bs+val:X}  ✓ ÍNDICES")
        else:
            print(f"    +0x{off:X}: 0x{val:X}  (bStart+val = 0x{bs+val:X})")
    print()