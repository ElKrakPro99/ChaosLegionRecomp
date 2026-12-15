# Formato .PAC (Stage Package) - Chaos Legion

## Descripción general
Archivo `BG/st%02d.pac` (39 archivos: `st01`–`st39`, 4–13 MB cada uno). Contiene:
- Geometría del terreno (un tile base).
- Texturas (sky, map).
- Tabla 16×16 de IDs de mesh (layout del stage).
- Bloque CLM (colisión + objetos).

## Header (48 bytes)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | uint32 | nAssets (286 típico) |
| 0x04 | uint32 | offset1 (tabla 16×16 + materiales) |
| 0x08 | uint32 | offset2 (bloque CLM) |
| 0x0C | uint32 | reserved |
| 0x10-0x2F | uint8[32] | padding |
| 0x30-0x4F | uint32[8] | geomOffsets[0..7] |

## geomOffsets (st01.pac)
| Índice | Valor | Contenido |
| :--- | :--- | :--- |
| 0 | 0x8A10 | **TGA del sky** (sky.tga, 1024×384×32) |
| 1 | 0x188A40 | **TGA del mapa** (map.tga, 256×128×32) |
| 2 | 0x1A8A70 | Cabecera del mesh del skybox (`skydoom`) |
| 3 | 0x1AC880 | Padding (0x400 bytes de ceros) |
| 4 | 0x0 | No usado |
| 5 | 0x1ACC90 | Inicio de cabeceras `polySurface206` |
| 6 | 0x1B1790 | Más cabeceras |
| 7 | 0x0 | No usado |

## Tabla 16×16 (en offset1 + 4)
- 256 bytes, **Y invertida** (fila 15 arriba).
- Cada byte = ID de mesh. `0xFF` = celda vacía.
- **st01.pac: 90 celdas no vacías.**

Ejemplo:

y=14: . . . . . E6 E7 E8 E9 EA EB . . . .
y=13: . . . . . D5 D6 D7 D8 D9 DA DB . . .
...
y= 0: . . . . . . . 07 08 . . . . . . .


## Bloque CLM (en offset2)
Magic `"clm\x1a"`. Header (64 bytes):
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | char[4] | Magic = `"clm\x1a"` |
| 0x04 | uint16 | version |
| 0x06 | uint16 | nObjects (37 típico) |
| 0x08 | uint16 | nVertices (458 típico) |
| 0x0A | uint16 | nIndices (87 típico) |
| 0x0C-0x13 | uint16[4] | offsets |
| 0x14 | uint32 | reserved |
| 0x18 | uint32 | offsetLists |
| 0x1C | uint32 | offsetEnd |
| 0x20-0x2B | float3 | bboxMin |
| 0x2C-0x37 | float3 | bboxMax |
| 0x38 | uint32 | nVertices2 |
| 0x3C | uint32 | reserved |

**Objetos del CLM:** lista enlazada en `offsetLists`. Cada objeto (mín. 32 B):
- `+0x0C`: offset al siguiente objeto
- `+0x14`: puntero a data1
- `+0x18`: puntero a data2
- `+0x1C`: puntero a data3

**Pendiente:** parsear los 37 objetos (props, puertas, triggers).

## Geometría del terreno (tile base)
**Un solo tile** compartido por las 90 celdas del grid.

| Elemento | Offset | Formato |
| :--- | :--- | :--- |
| Vértices | 0x2264 | **32 B**: pos (12) + nrm (12) + uv (8) |
| Índices | 0x8000 | uint16 |
| Fin vértices | 0x8000 | (inicio índices) |
| Fin índices | 0x8A10 | (inicio TGA sky) |

**Total:** 748 vértices, 1288 índices.

**⚠️ Formato de índices:** probablemente **quads con headers** (4 índices + 2 de header). El parser actual usa `GL_QUADS` con `i += 6` pero el terreno se ve "rayado" (pendiente de mejora).

## Texturas embebidas
- **sky.tga** (`geomOffsets[0] = 0x8A10`): 1024×384×32, footer en `0x18AD2A`, tamaño 1,572,915 B.
- **map.tga** (`geomOffsets[1] = 0x188A40`): 256×128×32, footer en `0x18D2D4`, tamaño 131,123 B.

## Cabeceras `polySurface206` (instancias)
- 90 cabeceras, una por celda no vacía.
- Empiezan en `geomOffsets[5]` (0x1ACC90) y `geomOffsets[6]` (0x1B1790).
- Cada cabecera mide 224 B + geometría de instancia.
- **Los punteros internos son direcciones virtuales del motor original** (no offsets del archivo). **Ignorar.**

## Relación GCS ↔ PAC
| GCS | PAC | Descripción |
| :--- | :--- | :--- |
| `G00` | `st01` | Stage 1 (prólogo) |
| `G01` | `st02` | Stage 2 |
| ... | ... | ... |
| `G38` | `st39` | Stage 39 |
| `G39`–`G42` | (sin PAC) | Menús / arenas extra |

**Fórmula:** `GCS index = stage_id`, `PAC index = stage_id + 1`.