# Formato .CPC (Modelos 3D) - Chaos Legion

## Cabecera (48 bytes)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| 0x00 | uint32 | Magic (0) |
| 0x04 | uint32 | nMesh |
| 0x08 | uint32 | nMat |
| 0x0C | uint32 | nBoneRoot |
| 0x10 | uint32 | hdrSize (0x30) |
| 0x14 | uint32 | b1Size (Materiales) |
| 0x18 | uint32 | b2Size (Esqueleto) |
| 0x1C | uint32 | b3Size (Vértices int16) |
| 0x20 | uint32 | b4Size (Índices basura) |
| 0x24 | uint32 | b5Size (Vértices float32 + Índices + TGA) |
| 0x28 | uint32 | animOff[0] |
| 0x2C | uint32 | animOff[1] |

## Bloques reales (p000.cpc)
| Bloque | Offset | Tamaño | Contenido |
| :--- | :--- | :--- | :--- |
| **B1** | 0x30 | 0x320 | Materiales (5 × 64 bytes) |
| **B2** | 0x350 | 0x1790 | Esqueleto / Huesos |
| **B3** | 0x1AE0 | 0x291E0 | Vértices `int16` comprimidos |
| **B4** | 0x2ACC0 | 0x4A1B0 | Índices "basura" (no usar) |
| **B5** | 0x74E70 | 0xA1EF0 | **Vértices `float32` + Índices reales** |

## Vértices (B5, offset `0x367D4`, stride `0x58`)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| `+0x00` | float3 | Posición (X, Y, Z) |
| `+0x0C` | float | W (1.0) |
| `+0x10` | float3 | Normal |
| **`+0x1C`** | **float** | **U (textura)** |
| **`+0x20`** | **float** | **V (textura)** |
| `+0x24` | float | U2 (segunda UV) |
| `+0x28` | float | V2 |
| `+0x2C` | float | W2 |
| `+0x30..0x57` | - | Normales, tangentes, colores |

**Total: 4092 vértices.**

**⚠️ IMPORTANTE:** Las UVs correctas son `+0x1C` (U) y `+0x20` (V). Las UVs `+0x30`/`+0x34` son la segunda capa (U2/V2).

## Índices (B5, offset `0x8E674`, `uint16`)
- **12978 índices** (4326 triángulos).
- `GL_TRIANGLES` con `i += 3`.
- Secuencia: `0 1 2 3 4 5 3 6 7 ...`

## TGA embebida
- **Offset: `0x15F940`** (absoluto desde inicio del archivo).
- **Dimensiones: 256×512, 32 bpp (RGBA).**
- **Tipo: raw (no RLE).**
- **Tamaño: 524,332 bytes** (18 cabecera + 256×512×4 datos + 26 footer).
- Firma `TRUEVISION-XFILE` al final.

## Normalización en Entity::LoadModel
- **NO normalizar a `[-1, 1]`** (eso hace que el modelo sea diminuto).
- **Solo restar el centro** (mantener escala original).
- **Aplicar 2 rotaciones:** `glRotatef(180, 0, 1, 0)` + `glRotatef(180, 1, 0, 0)`.

## Materiales (B1, 64 bytes cada uno)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| +0x00 | uint32 | Offset a textura 1 (0xA1EF0) |
| +0x04 | uint32 | Offset a textura 2 (0x10CBF0) |
| +0x08 | uint32 | Offset a textura 3 (0x15F930) |
| +0x20 | uint32 | Flags de render (0xFF01FF00) |
| +0x34 | float3 | Color |
| +0x3C | float | 1.0 |

## Funciones de Ghidra relevantes
| Dirección | Nombre | Descripción |
| :--- | :--- | :--- |
| 0x00570050 | FUN_00570050 | Parser de mallas (convierte offsets a punteros) |
| 0x0056fb90 | FUN_0056fb90 | Parser de animaciones |
| 0x0056c200 | FUN_0056c200 | Creador de VertexBuffer |
| 0x004ee230 | FUN_004ee230 | Init de mallas |
| 0x004edca0 | FUN_004edca0 | Init de entidad (carga modelo, esqueleto, materiales) |
| 0x004edc20 | FUN_004edc20 | Model getter |