# Formato .ALG (System Script) - Chaos Legion

## Descripción general
Directorio `ALG/`, 60 archivos: `P00.ALG`–`P7A.ALG`.
Magic: `"SYS\x1a"` (bytes `53 59 53 1A`).
Tamaños: 718 B – 25,860 B.

**Función probable:** scripts de IA de enemigos, triggers complejos, cinemáticas.
**Estado:** no decompilado aún (prioridad baja — el bytecode STG del `.GCS` cubre los eventos básicos).

## Header (64 bytes, estimado)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | char[4] | Magic = `"SYS\x1a"` |
| 0x04 | uint16 | version (0x1C = 28?) |
| 0x06 | uint16 | flags (0x80 = 128?) |
| 0x08 | uint32 | offset1 (0x1D = 29) |
| 0x0C | uint32 | offset2 (0x21 = 33) |
| 0x10 | uint32 | offset3 (0x4A = 74) |
| 0x14 | uint32 | offset4 (0x4A34 = 18,996) |
| 0x18-0x38 | uint32[9] | más offsets |
| 0x3C | uint32 | reserved |

## Lista de archivos (60)

P00 P01 P07 P14 P15 P16 P18 P19 P31 P32 P33 P34 P35 P36 P37 P38 P39
P3A P3B P3C P3D P3E P3F P40 P41 P42 P43 P44 P45 P4A P4B P4C P4D P4E
P4F P50 P51 P52 P53 P55 P57 P59 P5C P5D P5E P5F P6C P6D P6E P6F P70
P71 P72 P73 P74 P76 P77 P78 P7A


## Hipótesis de mapeo
- `P00`–`P0F`: prólogo / tutorial.
- `P10`–`P2F`: stages 1–20.
- `P30`–`P5F`: stages 21–39 + extras.
- `P60`–`P7F`: final/boss.

## Pendiente
- Decompilar el parser (`SYS\x1a`).
- Identificar opcodes y estructura.
- Implementar en el port (después del STG).