# Formato .GCS (Collision Grid + STG Script) - Chaos Legion

## Descripción general
Archivo `BG/G%02d.GCS` (43 archivos: `G00`–`G42`). Contiene:
1. **Header del stage** (64 B).
2. **Grid de colisión** (entre 0x40 y stgOffset).
3. **Bytecode STG** (spawns, puertas, triggers) — **es una VM**.

Magic: `"GCS\x1a"` (bytes `47 43 53 1A`).

## Header (64 bytes)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | char[4] | Magic = `"GCS\x1a"` |
| 0x04 | uint32 | version (1) |
| 0x08 | uint32 | stgOffset (offset al bloque STG) |
| 0x0C | uint32 | stgOffset2 (duplicado) |
| 0x10 | uint32 | tag1 = 0x25 |
| 0x14 | float3 | cellSize (tamaño de celda) |
| 0x20 | uint32 | tag2 = 0x26 |
| 0x24 | uint32 | flags |
| 0x28 | float3 | scale |
| 0x34 | uint32 | tag3 = 0x24 |
| 0x38 | float | worldW (256 típico) |
| 0x3C | float | worldH (384 típico) |

## Datos de colisión (0x40 – stgOffset)
Pendiente de mapear. Formato probable: array de AABBs (32 B cada uno: min + max).

## Bloque STG (en stgOffset)
Header STG (32 bytes):
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | char[4] | Magic = `"STG\x1a"` |
| 0x04 | uint32 | version (2, 6, ...) |
| 0x08 | uint32 | nRecords |
| 0x0C | uint32 | totalSize |
| 0x10 | uint8[16] | reserved |

**Bytecode (a partir de stgOffset + 0x20):** VM de opcodes (ver `08-vm_stg.md`).

## ⚠️ El bytecode NO es lineal
El bytecode **no es un flujo lineal de opcodes**. Tiene:
- **Sub-bloques** separados por `0x00 00 00 00`.
- **Saltos condicionales** (opcodes 0x08, 0x09, 0x22).
- **Subrutinas** (opcode 0x0B CALL).
- **Waits** (opcodes 0x04, 0x05) que pueden parar la VM.

**El parser lineal (Opción C de la conversación) solo funciona parcialmente.** Para parsear correctamente, hay que simular la VM.

## Observaciones clave
- `FUN_004ef320` carga el `.GCS` en `DAT_00b2194c`.
- `FUN_00509e00` prepara el bytecode STG.
- `FUN_0050b120` es el dispatcher de opcodes (VM).
- `DAT_00ad93ce` (256 bytes) son variables globales del STG.