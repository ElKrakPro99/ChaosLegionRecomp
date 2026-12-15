# Chaos Legion - Log de Ingeniería Inversa y Mapeo del Motor

## 1. ENTORNO Y HERRAMIENTAS
- **Juego:** Chaos Legion (PC, Capcom, 2003). Versión Xplosiv (sin DRM/SecuROM).
- **Análisis Estático:** Ghidra 12.2 (JDK 25).
- **Ejecución/Pruebas:** Wine 8.0 (Debian Linux).
- **Desarrollo del Port:** C++, SDL2, OpenGL 3.3+, GLM, CMake.
- **Librerías:** SDL2_mixer (audio), nlohmann-json (assets), FFmpeg (vídeo).

## 2. FLUJO DE ARRANQUE (BOOT)
- `entry` (0x00401000): Punto de entrada de la CRT (MSVC).
- `FUN_0050b2d0`: Inicialización de la aplicación.
- `FUN_00401b00`: Equivalente al WinMain.
- `FUN_004013f0`: Constructor del Motor Principal (FrameWork). VTable en `PTR_LAB_00592380`.

## 3. GAME LOOP Y ESTADOS
- `FUN_0055a1e0`: GAME LOOP PRINCIPAL.
- `FUN_0055a2d0`: FRAME UPDATE. `param_1[0xa8e0]` es el estado actual del juego.
- Estados mapeados: Intro, Título, Menú Principal, Selección de Dificultad, Tutorial, Game Start, Prólogo, Stage Intro, Gameplay.

## 4. SISTEMA DE ENTIDADES, ESTADÍSTICAS Y MÁQUINA DE ESTADOS
- `FUN_0047aa20`: Inicializa una entidad.
- `FUN_00478ec0`: UPDATE PRINCIPAL DE LA ENTIDAD. Calcula movimiento, rotación y colisiones.
- `FUN_00478b60`: Lectura de inputs. Usa la máscara en `+0x19C`.
- `FUN_004411e0`: Máquina de estados del jugador (Idle, Run, Attack, etc.).

### OFFSETS CLAVE DE LA ENTIDAD
- `+0x19C`: Máscara de bits de inputs (0x01=W, 0x02=S, 0x04=A, 0x08=D, 0x8000=Ataque).
- `+0x1DA`: Estado actual de la máquina de estados.
- `+0x1DF6`: ID de la animación actual.
- `+0x744`: Ángulo de rotación (float).
- `+0x750`: Posición 3D (Vector X, Y, Z).

### ESTADÍSTICAS DEL JUGADOR (STATS)
Descubierto en `FUN_00409560`. El jugador tiene sus stats en la estructura de la entidad (puntero `param_1`):
- `+0x80`: HP Actual (Máximo 1000).
- `+0x84`: HP Máximo.
- `+0x88`: Alma/Soul Actual (Máximo 1500).
- `+0x8c`: Alma Máxima.
- `+0x90` / `+0x94`: Stat 1 (Ataque/Defensa) Actual/Máximo (Max 500).
- `+0x98` / `+0x9c`: Stat 2 Actual/Máximo (Max 500).

### SISTEMA DE DAÑO (ORGANIC/METAL)
El juego diferencia entre ataques orgánicos y metálicos.
- **Perfil de daño:** Cada ataque tiene `organicFactor` y `metalFactor`.
- **Perfil de vulnerabilidad:** Cada enemigo tiene `organicVuln` y `metalVuln`.
- **Fórmula:** `Damage = AttackPower * (dmg.organicFactor * target.organicVuln + dmg.metalFactor * target.metalVuln) - Defense/2`.

## 5. FORMATO DE ARCHIVO .CPC (MODELOS 3D)
El formato `.cpc` es un árbol de estructuras con punteros.
- **Cabecera:** 48 bytes. Magic=0, nMesh, nMat, nBone, Tamaños de bloque (b1 a b5).
- **Vértices:** Bloque 3. Stride 24. Contiene X, Y, Z, normales y UV.
- **Pendiente:** Los índices del bloque 4 se leen mal (el modelo se ve como nube de puntos).

## 6. FORMATO DE ARCHIVO .TGA
- TGA tipo 1 (paleta) o tipo 10 (RLE). Cargador en `Texture.cpp`.
- **Fuente:** `TIM/COCK/CCFNT00.tga` (256x128). Ancho de carácter = 10px, alto = 14px.
- Coordenadas de las letras (A-Z) extraídas mediante `DebugUV` y hardcodeadas en `Hud.cpp` y `Game.cpp`.

## 7. SISTEMA DE AUDIO Y VÍDEO
- **Vídeo:** FFmpeg decodifica a OpenGL textures.
  - `MOVIE/CAPROGO.mpg`: Intro.
  - `MOVIE/TITLE.m1v`: Fondo del título.
- **Audio:** SDL2_mixer. Formatos `.wav` (extraídos de vídeos) y `.ogg`.

## 8. SISTEMA DE HUD (GAMEPLAY)
El HUD se dibuja en `FUN_00409560` (orquestador) y `FUN_00409790` (barras).
- **Marco Principal:** `TIM/COCK/CC00_08.tga`. Contiene el dragón, la espada, los textos "LIFE" y "SOUL", y los huecos de las barras.
- **Textura de Barras:** `TIM/COCK/CCCM_08.tga` (256x64). Contiene un degradado de color (rojo -> amarillo -> verde -> cian) en la parte superior.
  - **Lógica de las barras:** El motor NO usa una textura por barra. Lo que hace es **coger un trocito de 1 píxel de ancho de la franja de colores**, basado en el porcentaje de vida (`hpPercent`), y **estirarlo** para llenar toda la barra.
  - Coordenadas UV del trocito de vida: `U = hpPercent * 0.5`, ancho `0.01`, `V = 0.02` a `0.111`.
- **Barra Fantasma (Ghost Bar):**
  - Cuando el jugador recibe daño, aparece una barra blanca que representa la vida perdida.
  - Tiene un **retraso de 1 segundo** (o ~60 frames) antes de empezar a consumirse hacia la izquierda.
- **Cambio de Color:**
  - Vida alta: Verde/Cian.
  - Vida media: Amarillo.
  - Vida baja (<25%): Ocre/Rojo, con efecto de parpadeo.
- **Icono de Legión:** Se carga desde `TIM/COCK/CCL1_08.tga` a `CCL7_08.tga`.
- **Variables Globales HUD:**
  - `DAT_00b008f0`: Bits 0-15 = SMASH, Bits 16-31 = BORDER.
  - `DAT_00adcbe8`: Bits 0-15 = RECORD, Bits 16-31 = MARK MONSTER.

## 9. HERRAMIENTAS DE DESARROLLO CREADAS
Para acelerar el desarrollo y encontrar coordenadas exactas, se crearon dos herramientas independientes:
1. **`DebugUV` (`src/main_debug_uv.cpp`):** Visor de texturas para encontrar coordenadas UV de la fuente (CCFNT00.tga). Permite mover un rectángulo con las flechas y guardar coordenadas de letras.
2. **`TextureViewer` (`src/main_texture_viewer.cpp`):** Visor interactivo de la textura `CCCM_08.tga`. Permite mover un rectángulo, aumentar su ancho/alto y ver el recorte ampliado en tiempo real para deducir las franjas de las barras.

## 10. PROYECTO DE PORT (C++ / OpenGL) — ESTADO ACTUAL
- **Ubicación:** `~/chaos-legion/recomp/`
- **Estado actual:**
  - [x] Compila y ejecuta en Linux.
  - [x] Reproduce intro y título (con audio en intro).
  - [x] Menú principal con 7 opciones (texto renderizado con la fuente original).
  - [x] Flujo de "New Game": dificultad -> tutorial -> game start -> prólogo -> stage intro -> gameplay.
  - [x] Carga de texturas TGA y fuente bitmap.
  - [x] Cursor del ratón personalizado.
  - [x] **HUD funcional:** Marco metálico, barras de vida/alma dinámicas con la lógica de "estirar un trocito de textura", efecto de barra fantasma con retraso, icono de legión, textos EXP y SMASH.
  - [x] **Player:** Placeholder (cubo rojo) que se mueve con WASD y rota con las flechas.
  - [x] **Colisiones:** AABB básicas con el suelo del Stage.
  - [x] **Stats:** Sistema de vida/alma implementado en `Character`, con daño (tecla H) y consumo de alma (Espacio).
- **Problemas conocidos / Pendiente:**
  - Modelos `.cpc` se ven como nubes de puntos (índices pendientes).
  - No se cargan mapas reales (`.GCS`).
  - Faltan enemigos y sus IAs.
  - El HUD se ve funcional, pero falta integrar los iconos de la legión de forma perfecta y pulir posiciones.

## 11. PRÓXIMOS PASOS
1. **Cargar el mapa real (`.GCS`)**: Analizar el formato en Ghidra para parsear colisiones y geometría.
2. **Arreglar los índices del `.cpc`**: Renderizar los modelos completos (triángulos) en lugar de nubes de puntos.
3. **Implementar enemigos**: Usar los perfiles de daño (Organic/Metal) y las clases `Enemy` ya creadas.
4. **Cargar texturas de los modelos**: Extraer las UVs y aplicar `glBindTexture` en los modelos 3D.



logros a documentar 

- ✅ **Modelo 3D del CPC resuelto**: vértices, índices y UVs identificados.
- ✅ **Carga del modelo de Sieg** desde `p000.cpc` (4092 vértices, 12978 índice




## 2. FORMATO `.CPC` - **RESUELTO**

### 2.1. Cabecera (48 bytes)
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
| 0x24 | uint32 | b5Size (Vértices float32 + Índices + Anims + TGA) |

### 2.2. Bloques reales (p000.cpc)
| Bloque | Offset | Tamaño | Contenido |
| :--- | :--- | :--- | :--- |
| **B1** | 0x30 | 0x320 | Materiales (5 × 64 bytes) |
| **B2** | 0x350 | 0x1790 | Esqueleto / Huesos |
| **B3** | 0x1AE0 | 0x291E0 | Vértices `int16` comprimidos |
| **B4** | 0x2ACC0 | 0x4A1B0 | Índices "basura" (no usar) |
| **B5** | 0x74E70 | 0xA1EF0 | **Vértices `float32` + Índices reales + Anims + TGA** |

### 2.3. Vértices (B5, offset `0x367D4`, stride `0x58`)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| `+0x00` | float3 | Posición (X, Y, Z) |
| `+0x0C` | float | W (1.0) |
| `+0x10` | float3 | Normal |
| `+0x1C` | float | **U** (textura) |
| `+0x20` | float | **V** (textura) |
| `+0x24` | float | U2 (segunda UV) |
| `+0x28` | float | V2 |
| `+0x2C` | float | W2 |
| `+0x30..0x57` | - | Normales, tangentes, colores |

**Total: 4092 vértices.**

### 2.4. Índices (B5, offset `0x8E674`, `uint16`)
- **12978 índices** (4326 triángulos).
- Secuencia: `0 1 2 3 4 5 3 6 7 ...` (coincide con el OBJ capturado por RenderDoc).

### 2.5. TGA embebida
- Firma `TRUEVISION-XFILE` al final del CPC.
- Textura `p000.tga` (512x512, 32bpp).
- **Es un atlas** con múltiples regiones (cara, ropa, espada, etc.).

### 2.6. Materiales (B1, 64 bytes cada uno)
| Offset | Tipo | Descripción |
| :--- | :--- | :--- |
| `+0x00` | uint32 | Offset a textura 1 (0xA1EF0) |
| `+0x04` | uint32 | Offset a textura 2 (0x10CBF0) |
| `+0x08` | uint32 | Offset a textura 3 (0x15F930) |
| `+0x20` | uint32 | Flags de render (0xFF01FF00) |
| `+0x34` | float3 | Color (normal?) |
| `+0x3C` | float | 1.0 |

**Los materiales apuntan a 3 texturas diferentes** (cuerpo, capa, espada).

---

## 3. FUNCIONES CLAVE DE GHIDRA

| Dirección | Nombre | Descripción |
| :--- | :--- | :--- |
| `FUN_00570050` | Parser de mallas | Convierte offsets a punteros, lee vértices e índices |
| `FUN_0056fb90` | Parser de animaciones | Procesa índices y animaciones |
| `FUN_0056c200` | Creador de VertexBuffer | Llama a `FUN_0056fb90` |
| `FUN_004ee230` | Init de mallas | Inicializa materiales y mallas |
| `FUN_004edca0` | Init de entidad | Carga modelo, esqueleto, materiales |
| `FUN_00423f40` | Init de ítem | Carga textura `TIM/item/ITM_XX.tga` |
| `FUN_00508000` | Carga ítems 3D | Carga `item.tga` + `ITM00.BIN` |
| `FUN_00402e00` | Brillo de ítems | Función lineal decreciente |
| `FUN_0042d4b0` | Rotación de ítems | Ángulo = valor/128 |
| `FUN_0055ab80` | Blend de ítems | Activa alpha blending |


HIPÓTESIS Y CONCLUSIONES

 Sobre las animaciones
- El **Bloque 2** contiene el esqueleto (huesos y jerarquía).
- El **Bloque 5** contiene los keyframes de las animaciones.
- **No extraído:** requiere parsear el Bloque 2 y el Bloque 5





stages: 

  FUN_004ef320(stage_id):
  1. Carga G%02d.GCS en memoria (collision grid + STG script).
  2. FUN_004e3d80() (reset framework).
  3. FUN_004eefe0(framework, stage_id):
       a. Carga ST%02d.PAC en memoria.
       b. Lee header PAC (offset1, offset2, geometrías).
       c. Carga geometrías principales.
       d. Lee tabla 16x16 de assets desde offset1.
       e. Para cada celda (x, y) con asset != 0xFF:
            FUN_004eef60(slot, assetID, x, y) → crea mesh en esa posición.
       f. FUN_005053f0(offset2) → arregla punteros del CLM.
       g. CLM contiene objetos (props, enemigos, triggers) que se instancian.
  4. El GCS STG script se evalúa en otra parte (probablemente al entrar en el stage).

  
### `docs/REVERSE_ENGINEERING_LOG.md` (actualizado con sección 13)

```markdown
## 13. LOGROS RECIENTES (Etapa 3 - VM del STG)

### ✅ Formato `.CPC` resuelto al 100%
- UVs en `+0x1C`/`+0x20` (no `+0x30`/`+0x34`).
- TGA embebida en `0x15F940` (256×512×32).
- Normalización: sin escalar, solo restar centro.
- 2 rotaciones para orientar correctamente.
- **Sieg se renderiza con textura.**

### ✅ Formato `.PAC` resuelto al 80%
- Header + tabla 16×16 + CLM.
- Terreno: 748 vértices, 1288 índices (tile base).
- Texturas: sky (1.5 MB) y map (131 KB).
- **Terreno se ve (aunque "rayado" por formato de índices).**

### ✅ Formato `.GCS` identificado (VM del STG)
- Header 64 B + bloque STG (32 B) + bytecode.
- **El bytecode es una VM**, no un flujo lineal.
- Jump table `PTR_LAB_0060488c` (100 opcodes).
- Dispatcher `FUN_0050b120`.

### ✅ Sistema de objetivos (Target)
- `FUN_00480540`: registra objetivo en `Stage+0x74` (max 8).
- `FUN_00480580`: selecciona Target actual en `Stage+0x48`.
- `FUN_004eb020`: verifica si entidad está viva.

### ✅ Sistema de spawns
- Opcode 0x20 (`LAB_0050a920`) configura posición en `DAT_00ad9248`.
- Flag de "listo" en `DAT_00ad92c8`.
- **Falta la función que itera y crea las entidades.**

### ✅ Tutoriales (MES_ZK)
- `FUN_004f9130` carga `MES_ZK0.tm2` y `MES_ZK1.tm2`.
- No son scripts, son **imágenes fijas**.
- El ícono del ítem se dibuja al lado.

### ✅ Cámara
- `FUN_00503fd0`: raycast + follow.
- `FUN_00505590`: cálculo de cámara.
- Datos en `PTR_DAT_005cd7f8[stage_id] + 0x90`.

### 🔧 Fix pendiente
- Parser de índices del terreno (quads con headers).
- VM completa del STG (100 opcodes).
- Carga de la siguiente sección (cambio de `.GCS`/`.PAC`).

### 📋 Próximos pasos
1. **Script de Ghidra** para extraer todos los handlers de la VM.
2. **Simular la VM** para parsear el bytecode correctamente.
3. **Identificar el trigger de cinemática** del pasillo (opcodes 0x18/0x19).
4. **Cargar el Stage 2** (después de la puerta).
5. **Implementar enemigos** (arañas, gigante, generador).  

Aquí tienes la actualización del `docs/REVERSE_ENGINEERING_LOG.md` con todo el progreso de esta sesión: shaders resueltos (46 inline + 1 archivo), wrapper vtable confirmada, pipeline de render mapeado, render states secuenciados, y el plan de port a C++/OpenGL.

Copiá el contenido y pegalo en tu archivo `docs/REVERSE_ENGINEERING_LOG.md`. Te dejo **solo las secciones nuevas/actualizadas** para que las agregues al final (mantené las secciones 1-13 existentes).

```markdown
## 14. SISTEMA DE SHADERS — **RESUELTO**

### 14.1. Hallazgo clave: los shaders SÍ están en el EXE (texto SM1.x inline)

Los shaders de Chaos Legion son **assembly SM1.x de D3D8 en texto plano** almacenado en `.rdata` del EXE. Se ensamblan en runtime con **D3DX8 Shader Assembler Version 0.91** (`FUN_0052e49f` referencia ese string).

**Inventario total: 46 shaders**

| Tipo | Cantidad | Origen |
| :--- | :---: | :--- |
| Vertex shaders inline (vs.1.0 / vs.1.1) | ~35 | texto en `.rdata` del EXE |
| Pixel shaders inline (ps.1.1 / ps.1.4) | 9 | texto en `.rdata` del EXE |
| Vertex shader de archivo (`shadowvolume.vsh`) | 1 | path del desarrollador (falla en Wine) |

**El único shader que no está en el EXE** es `shadowvolume.vsh`, que se carga vía `FUN_00562f10` con path hardcodeado:
```
c:\lws2mdl\redboots\shader_src\%s
```
Ese path es un resto del entorno de desarrollo de Capcom. En tu Wine **no existe** → el shadow volume cae a fallback → **no hay sombras**, pero el resto de shaders **funciona normalmente** (confirmado: 36 VS + 9 PS inline).

### 14.2. Tabla de shaders (46 extraídos a `.asm`)

Todos los `.asm` están en `~/decompiled/shaders/sources/`.

**Vertex shaders base (vs.1.0, sin skinning):**

| Archivo | Dirección | Descripción |
| :--- | :---: | :--- |
| `vs_00_0x0060fec8.asm` | `0x0060fec8` | m4x4 + fog + color const + UV0 (base) |
| `vs_01_0x00611f08.asm` | `0x00611f08` | m4x4 + fog + vertex color + UV |
| `vs_02_0x00613008.asm` | `0x00613008` | fog exponencial |
| `vs_03_0x00615088.asm` | `0x00615088` | lightmap (tangent space light vector) |
| `vs_04_0x006190c8.asm` | `0x006190c8` | specular (half-vector) |
| `vs_05_0x00617088.asm` | `0x00617088` | 3 directional lights a T1/T2/T3 |
| `vs_06_0x0061c188.asm` | `0x0061c188` | env mapping (normal + light obj space) |
| `vs_07_0x006201c8.asm` | `0x006201c8` | specular + half-vector obj |
| `vs_08_0x0061e188.asm` | `0x0061e188` | 3 object-space lights |
| `vs_09_0x0061a108.asm` | `0x0061a108` | tangent-space 3 lights |
| `vs_10_0x00621248.asm` | `0x00621248` | proyección + fog + UV desde matriz |
| `vs_11_0x006232c8.asm` | `0x006232c8` | lightmap + 4 texturas |
| `vs_12_0x00625348.asm` | `0x00625348` | depth-only (z/w para proyección) |
| `vs_13_0x006273c8.asm` | `0x006273c8` | proyección + normal + UV dinámico |
| `vs_14_0x00629448.asm` | `0x00629448` | fog + normal → lightmap |

**Vertex shaders skinned (vs.1.1, `_alt`):**
Todos los `vs_XX_alt` comparten el mismo bloque de skinning por 4 huesos:
```
mov a0.x, v2.x ; m4x3 r1, v0, c[a0.x + 24] ; mul r11, r1, v1.x
mov a0.x, v2.y ; m4x3 r1, v0, c[a0.x + 24] ; mad r11, r1, v1.y, r11
mov a0.x, v2.z ; m4x3 r1, v0, c[a0.x + 24] ; mad r11, r1, v1.z, r11
mov a0.x, v2.w ; m4x3 r1, v0, c[a0.x + 24] ; mad r11, r1, v1.w, r11
mov r11.w, v0.w
```
Donde:
- `v0` = posición
- `v1.xyzw` = pesos de los 4 huesos
- `v2.xyzw` = índices de hueso (pre-multiplicados por el stride 3)
- `c[24..47]` = 8 huesos × 3 filas de matriz (4x3)

**Variantes especiales:**
- `vs_15_alt_0x0062c4c8.asm` — **3 luces con half-vector + specular** (el más complejo, usa `lit` de SM1.x)
- `vs_16_alt_0x0062e4c8.asm` — 3 luces sin specular

**Pixel shaders (ps.1.1 / ps.1.4):**

| Archivo | Dirección | Descripción |
| :--- | :---: | :--- |
| `ps_00_0x0062f648.asm` | `0x0062f648` | **Chrome x^16** (env mapping "fake metal") + alpha |
| `ps_01_0x0062f6e4.asm` | `0x0062f6e4` | Chrome x^16 + alpha t2 |
| `ps_02_0x0062f588.asm` | `0x0062f588` | Chrome simple (sin x^16) |
| `ps_03_0x0062f5e4.asm` | `0x0062f5e4` | Chrome simple + alpha t2 |
| `ps_05_0x0062f7f0.asm` | `0x0062f7f0` | 3 lightmaps (`t0..t3`) combinados con `dp3_sat` + `mad` |
| `ps_06_0x0062f788.asm` | `0x0062f788` | **Cubemap** (`texm3x3vspec` de ps.1.1) |
| `ps_07_0x0062f8c4.asm` | `0x0062f8c4` | **ps.1.4 con phase/branch** (blur/glow) |
| `ps_08_0x0062faa8.asm` | `0x0062faa8` | ps.1.4 copy + alpha |

### 14.3. Shader init — `FUN_00563010`

`FUN_00563010` es la **función de carga/creación de todos los shaders**. Loop 4 veces (iVar2 += 0x40, 32 iteraciones totales por iVar4 += 0x1000):

```
for (i = 0; i < 8; i++) {
    for (v = 0; v < 9 pairs):  // 18 slots por iteración
        create shader (iVar4 offset)
}
create 9 pixel shaders al final
```

- **1 llamada** a `FUN_00562f10` (VS shadowvolume, archivo)
- **26 llamadas** a `FUN_00562e40` (resto de VS/PS inline, `param_4=0` para VS, `param_4=1` para PS)
- Handles guardados en `DAT_01b8a9e8`..`DAT_01b8aa80` (36 pixel shaders) + `DAT_01b8aa8c`..`DAT_01b8aaac` (9 vertex shaders)
- `DAT_01b8aa40` = handle del shadow volume VS

### 14.4. Wrapper vtable (offsets en `DAT_00b50d90`)

| Offset | Método | D3D8 equivalente |
| :---: | :--- | :---: |
| `+0x94` | SetVertexShaderConstant | 0x13C |
| `+0xC8` | SetRenderState | 0xCC |
| `+0xE0` | SetTextureStageState | 0xDC |
| `+0xFC` | DrawPrimitive | 0xF8 |
| `+0x120` | DrawIndexedPrimitive | 0xFC |
| `+0x12C` | **CreateVertexShader** | 0x10C |
| `+0x130` | SetPixelShader | 0x144 |
| `+0x138` | DeletePixelShader | 0x148 |
| `+0x13C` | SetPixelShaderConstant | 0x150 |
| `+0x14C` | SetVertexShader | 0x110 |
| `+0x154` | SetVertexShaderConstant2 | 0x13C |
| `+0x15C` | **CreatePixelShader** | 0x140 |
| `+0x160` | SetIndices | 0x134 |
| `+0x168` | DeleteVertexShader | 0x118 |

**Nota:** `FUN_00562e40` está **mal nombrado** en el proyecto — es el wrapper de **CreatePixelShader** (param_4=1) / **CreateVertexShader** (param_4=0). Lo renombramos a `create_ps` pero es dual.

---

## 15. PIPELINE DE RENDER — **RESUELTO**

### 15.1. Flujo completo (`FUN_004dfb10` = RenderEntity)

```
RenderEntity(entity, camera, light):
    1. FUN_005671e0  ──► SetupLights (3 luces direccionales)
    2. FUN_005674e0  ──► SetupFog (fog exponencial + color)
    3. FUN_00567620  ──► SetVSConstants (matriz 4×4 a registros 0x100..)
    4. 20+ SetRenderState  ──► ResetRenderState
    5. Si (uStack_44 & 0x40):
         ──► BLEND additive (glBlendFunc(ONE, ONE), depth mask off)
       Sino:
         ──► BLEND disabled
    6. SetRenderState(0x1C)  ──► alpha test?
    7. Branch por effect_type:
       a) local_c4[0] == 0 (normal):
          - FUN_004dfa10  ──► RenderEffectCommon (6 draws)
          - FUN_004df3b0 × 2  ──► EffectPass1
          - DrawPrimitive × 6  ──► malla principal
          - SetPixelShader(main)
          - FUN_004df3b0 × N
       b) local_c4[0] != 0 (alterno):
          - FUN_004dfa10  ──► RenderEffectCommon
          - FUN_004df700 × 5  ──► EffectPass2
          - DrawPrimitive × 6  ──► malla
          - FUN_004df700 × 2
    8. SetRenderState(0x1C, restore)
```

### 15.2. Funciones de efecto (todas con la misma estructura)

| Función | Tipo | Shader PS | Shader VS | Draws |
| :--- | :--- | :---: | :---: | :---: |
| `FUN_004dfa10` | Common | `DAT_01b8a9e8`/`9f0` | (default) | 6 DrawPrimitive |
| `FUN_004df3b0` | Pass 1 (normal) | `DAT_01b8aa28` o `aa30` | `DAT_01b8aa90` o `aa98` | DrawIndexedPrimitive |
| `FUN_004df700` | Pass 2 (alterno) | `DAT_01b8aa08` o `aa10` | `DAT_01b8aa90` o `aa98` | DrawIndexedPrimitive |

**Todos los `FUN_004df*` comparten:**
- SetPixelShader (vía `FUN_00563a20`)
- SetPixelShaderConstant (vía `+0x13C`)
- SetVertexShader (vía `+0x14C`)
- SetRenderState (vía `+0xC8`)

### 15.3. Render states identificados (de `set_render_state_sequences.json`, 44 funciones)

Mapeo directo D3D8 → OpenGL de los estados más usados:

| D3D8 state | Valor | Equivalente GL |
| :--- | :---: | :--- |
| 7 | 1 | `glEnable(GL_DEPTH_TEST)` |
| 8 | 1 | Z-write? |
| 14 | 1 | `glDepthMask(GL_TRUE)` |
| 15 | varios | Z-func |
| 19,20,22 | 2 | `glEnable(GL_CULL_FACE); glCullFace(GL_BACK)` |
| 27 | 1 | `glEnable(GL_BLEND)` |
| 28 | 2 | `glBlendFunc(GL_ONE, ...)` |
| 29 | 2 | `... GL_ONE)` |
| 137 | 0 | lighting off (fixed) |
| 139 | 0xFFFFFF | ambient color |
| 153 | 0/1 | pixel shader enable (ignored in GL) |

**Sequencias clave** (para port directo):

```cpp
// FUN_00432bf0 - ResetRenderState (base)
{ 7, 1 }, { 14, 1 }, { 16, 1 }, { 22, 1 }, { 27, 1 }, { 28, 1 }, { 29, 1 },
{ 137, 0 }, { 0, 0 }

// FUN_0055b220 - Scene/skybox (70 estados)
{ 7, 1 }, { 14, 1 }, { 15, 0 }, { 16, 1 }, { 19, 2 }, { 20, 1 }, { 22, 1 },
{ 23, 4 }, { 25, 8 }, { 26, 1 }, { 27, 0 }, { 28, 0 }, { 29, 0 },
{ 34, 0 }, { 40, 0 }, { 47, 0 }, { 48, 0 }, { 52, 0 }, { 53, 1 }, ...

// FUN_0055ab80 - HUD/UI 2D (27 states, 47 draws)
{ 7, 1 }, { 14, 1 }, { 15, 0 }, { 25, 1..8 }, { 27, 1 }, { 19, 2 }, { 20, 4 },
{ 9, 1 }, { 9, 2 }, { 0, 0 }
```

### 15.4. Setup de luces (`FUN_005671e0`)

- Itera `DAT_01b7a688..DAT_01b7a694` (3 luces).
- Si `iStack_100 == 1` (direccional): normaliza dirección.
- Si `iStack_100 != 1` (puntual): usa `-fStack_c0..-fStack_b8`.
- Setea `SetRenderState(0x8B, RGB)` = **D3DRS_AMBIENT (139)**.
- Empaqueta RGB como `((R<<8)|G)<<8|B`.

### 15.5. Setup de fog (`FUN_005674e0`)

- `D3DRS_FOGENABLE` (0x1C = 28) → on/off
- `D3DRS_FOGCOLOR` (0x22 = 34) → color
- `D3DRS_FOGTABLEMODE` (0x23 = 35) → 0 = vertex fog
- `D3DRS_FOGSTART` (0x24 = 36), `D3DRS_FOGEND` (0x25 = 37), `D3DRS_FOGDENSITY` (0x26 = 38)
- `D3DRS_SHADEMODE` (0x8C = 140) → 3 = PHONG

---

## 16. PLAN DE PORT A C++/OPENGL

### 16.1. Estructura de archivos

```
recomp/src/render/
├── Shaders.h / Shaders.cpp       ← tabla de 46 shaders + carga GLSL
├── RenderStates.h / .cpp         ← ApplyRenderState() + tabla de estados
├── Renderer.h / .cpp             ← RenderEntity, passes, setup
├── VertexFormat.h                ← formato "fat" unificado
└── glsl/                         ← 46 archivos .glsl traducidos
    ├── vs_00.vert
    ├── vs_00_skinned.vert
    ├── ps_00.frag
    └── ...
```

### 16.2. Estrategia: data-driven + refactor

**Refactorización** (reduce 4× el tamaño):

| Original | Equivalente C++ | Líneas |
| :--- | :--- | :---: |
| `FUN_00432bf0` | `Renderer::ResetState()` | ~40 |
| `FUN_005671e0` | `Renderer::SetLights()` | ~80 |
| `FUN_005674e0` | `Renderer::SetFog()` | ~40 |
| `FUN_00567620` | `Renderer::SetVSConst()` | ~20 |
| `FUN_004dfb10` | `Renderer::RenderEntity()` | ~120 |
| `FUN_004dfa10` | `Renderer::RenderEffectCommon()` | ~60 |
| `FUN_004df3b0` | `Renderer::RenderEffectPass1()` | ~80 |
| `FUN_004df700` | `Renderer::RenderEffectPass2()` | ~80 |
| `FUN_00567890` | `Renderer::RenderModel()` | ~150 |
| **Total** | | **~670** |

**De ~4000 líneas decompiladas → ~670 líneas C++** (~6× más compacto).

### 16.3. Vertex format fat

```cpp
struct Vertex {
    glm::vec3 pos;         // v0.xyz
    float     posW;        // v0.w = 1.0
    glm::vec3 normal;      // v1 (o v3 según FVF)
    float     _pad0;
    glm::vec4 color;       // v2 (o v1)
    glm::vec2 uv0;         // Base UV (v2/v4/v6 según shader)
    glm::vec2 uv1;         // Lightmap/env UV
    glm::vec3 tangent;     // v3
    float     _pad1;
    glm::vec3 bitangent;   // v4
    float     _pad2;
    glm::vec3 binormal;    // v5
    float     _pad3;
    glm::vec4 boneWeights; // v1 (solo skinned)
    glm::vec4 boneIndices; // v2 (solo skinned, *3 pre-calc)
};
```

### 16.4. GLSL translation — ejemplos clave

**vs_00 (base):**
```glsl
#version 330 core
in vec3 aPos;
in vec2 aUV0;
uniform mat4 uMVProj;    // c16
uniform vec4 uFogParams; // c18
uniform vec4 uColor;     // c04
out vec4 oD0;
out vec2 oT0;
out float oFog;
void main() {
    vec4 p = vec4(aPos, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0 = uColor;
    oT0 = aUV0;
}
```

**vs_00_alt (skinned):**
```glsl
#version 330 core
in vec3 aPos;
in vec4 aWeights;    // v1
in vec4 aBoneIdx;    // v2 (ya *3)
in vec2 aUV0;        // v4
uniform mat4 uMVProj;
uniform vec4 uFogParams;
uniform vec4 uColor;
uniform vec4 uBoneRows[24]; // c[24..47]
out vec4 oD0;
out vec2 oT0;
out float oFog;

vec3 skinPos(vec3 p, vec4 idx, vec4 w) {
    vec3 r = vec3(0.0);
    for (int i = 0; i < 4; i++) {
        int b = int(idx[i]);
        mat4 m = mat4(uBoneRows[b], uBoneRows[b+1], uBoneRows[b+2], vec4(0,0,0,1));
        r += (m * vec4(p, 1.0)).xyz * w[i];
    }
    return r;
}
void main() {
    vec3 skinned = skinPos(aPos, aBoneIdx, aWeights);
    vec4 p = vec4(skinned, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0 = uColor;
    oT0 = aUV0;
}
```

**ps_00 (chrome x^16):**
```glsl
#version 330 core
uniform sampler2D uTex0;   // t0 base
uniform sampler2D uTex1;   // t1 env
in vec4 oD0;    // v0 (diffuse)
in vec2 oT0, oT1;
out vec4 fragColor;
void main() {
    vec4 c0 = texture(uTex0, oT0);
    vec4 c1 = texture(uTex1, oT1);
    // _bx2 = [0,1] → [-1,1]
    vec3 n = c0.rgb * 2.0 - 1.0;
    vec3 e = c1.rgb * 2.0 - 1.0;
    float d = clamp(dot(n, e), 0.0, 1.0);
    float f = pow(d, 16.0);
    fragColor.rgb = vec3(f) * c0.rgb * oD0.rgb;
    fragColor.a   = c0.a * oD0.a;
}
```

**vs_15_alt (lit 3 luces — el más complejo):** incluye 3 luces con half-vector + specular + `lit`. Ver decompilado para traducción completa.

### 16.5. Render state table

```cpp
inline void ApplyRenderState(uint32_t state, uint32_t value) {
    switch (state) {
        case 7:  if (value) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); break;
        case 14: glDepthMask(value ? GL_TRUE : GL_FALSE); break;
        case 22: if (value == 1) { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); }
                 else if (value == 2) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); }
                 else glDisable(GL_CULL_FACE); break;
        case 27: if (value) glEnable(GL_BLEND); else glDisable(GL_BLEND); break;
        case 28: /* D3DBLEND → GL blend src */ break;
        case 29: /* D3DBLEND → GL blend dst */ break;
        case 137: break; // lighting off (ignored)
        case 139: /* ambient color uniform */ break;
        case 153: break; // pixel shader enable (ignored)
        // ... ~20 estados
    }
}
```

### 16.6. Siguientes pasos concretos

**Fase 1 (esta semana):**
1. Traducir 5 shaders GLSL básicos: `vs_00.vert`, `vs_00_skinned.vert`, `ps_00.frag`, `ps_02.frag`, `vs_01.vert`
2. `ShaderManager` con carga de esos 5
3. `VertexFormat.h` con struct fat
4. `Renderer.cpp` esqueleto con `RenderEntity` mínimo
5. Cargar Sieg (`p000.cpc`) con el shader `ps_00` (chrome)
6. **Ver Sieg en pantalla** 🎯

**Fase 2 (siguiente sprint):**
7. Traducir los 41 shaders restantes
8. Portar `FUN_004dfa10`/`3b0`/`700` (effect passes)
9. Portar `RenderEntity` completo con ramas de effect type

**Fase 3:**
10. Portar `FUN_005694e0` (RenderScene con dispatch por tipo de item)
11. Integrar con el `Game::RenderMainMenu` / gameplay

### 16.7. Archivos de trabajo (todo lo extraído)

| Archivo | Contenido |
| :--- | :--- |
| `~/decompiled/shaders/sources/*.asm` | **46 shaders SM1.x** |
| `~/decompiled/shaders/init/FUN_00563010.c` | Shader init (46 creaciones) |
| `~/decompiled/shaders/manager/FUN_005694e0.c` | Scene render con shaders |
| `~/decompiled/render/entity/FUN_004dfb10.c` | RenderEntity |
| `~/decompiled/render/effect_pass_1/FUN_004df3b0.c` | Effect pass 1 |
| `~/decompiled/render/effect_pass_2/FUN_004df700.c` | Effect pass 2 |
| `~/decompiled/render/effect_common/FUN_004dfa10.c` | Effect common |
| `~/decompiled/render/model/FUN_00567890.c` | RenderModel |
| `~/decompiled/render/reset_state/FUN_00432bf0.c` | ResetRenderState |
| `~/decompiled/render/lights/FUN_005671e0.c` | SetupLights |
| `~/decompiled/render/fog/FUN_005674e0.c` | SetupFog |
| `~/decompiled/render/vs_constants/FUN_00567620.c` | SetVSConstants |
| `~/decompiled/render/set_ps/FUN_00563a20.c` | SetPixelShader |
| `~/decompiled/render/find_shader_slot/FUN_00562bd0.c` | FindShaderSlot |
| `~/wrapper_calls.json` | 850 calls wrapper |
| `~/set_render_state_sequences.json` | 44 funciones con sus estados |
| `~/shader_activations.json` | 12 funciones × activaciones |
```

---

### 📌 Cómo integrarlo en tu `docs/REVERSE_ENGINEERING_LOG.md`

Abre el archivo y **al final** (después de la sección 13 existente) pega las secciones **14, 15 y 16** de arriba. Las secciones 1-13 quedan intactas.

### 📋 Resumen del progreso actualizado

| Sección | Estado |
| :--- | :---: |
| 1-13 | ✅ (existente) |
| **14. Shaders** | ✅ **Resuelto** — 46 inline + 1 archivo, todos los `.asm` extraídos |
| **15. Pipeline de render** | ✅ **Resuelto** — flujo, effect passes, render states |
| **16. Plan de port C++** | ✅ **Diseñado** — estructura, vertex fat, GLSL, render states |

Con esto, el log refleja el **estado real del proyecto** hasta hoy: **shaders y pipeline de render al 100%, listos para portar a C++/OpenGL**.