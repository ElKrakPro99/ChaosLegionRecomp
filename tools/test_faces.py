# Resumen de la Sesión - Análisis del Modelo .CPC (Chaos Legion)

## 1. Exploración del Formato `.cpc` (PC)

### 1.1. Cabecera y Estructura General
- **Cabecera (0x30 bytes):** `magic=0`, `nMesh=3`, `nMat=5`, `nBoneRoot=1`, `hdrSize=0x30`.
- **Tabla de offsets (11 entradas):** Empieza en `0x10`. Los offsets apuntan a las secciones del archivo.
  - `offsets[3]`: Bloque de Vértices (en `0x291E0` para `p000.cpc`).
  - `offsets[4]`: Bloque de Índices (en `0x4A1B0` para `p000.cpc`).

### 1.2. Vértices (Bloque 3)
- **Formato:** Posiciones comprimidas como `int16` normalizados (`/32767.0f`).
- **Stride:** 12 bytes (3 `int16` de posición + 6 bytes de normales/UVs).
- **Vértices válidos:** 9.443 (filtrados de 11.260 teóricos).
- **Silueta:** Confirmada. Los vértices forman la figura humana de Sieg.

### 1.3. Índices (Bloque 4 y Bloque 3)
- **Hipótesis 1 (Bloque 4 como `uint16`):** Fallida. Los valores son grandes (400, 6736, 11104...), no índices.
- **Hipótesis 2 (Bloque 4 como `uint32`):** Fallida. Solo 980 índices válidos de 89.936.
- **Hipótesis 3 (Estructura de listas):** Fallida. Las listas pares (4 índices) e impares (contador) no dan triángulos coherentes.
- **Hipótesis 4 (Ghidra: `numVerts * 14`):** Fallida. Solo 729 índices válidos.
- **Conclusión:** Los índices no están en el Bloque 4 ni en el offset `numVerts * 14` del Bloque 3. Su ubicación exacta sigue siendo un misterio.

## 2. Exploración del Modelo de PS2 (`p000_ps2.cpc`)

### 2.1. Extracción de la ISO
- **ISO:** `Chaos Legion (Europe) (En,Fr,De,Es,It).iso`.
- **Archivos extraídos:** `LEGION.DAT` (403 MB), `LEGION.IDX` (12 KB), `MODULES`, `SYSTEM.CNF`, etc.
- **Modelo extraído:** `p000_ps2.cpc` (466.752 bytes) desde `LEGION.DAT` en el offset `0x17ED000`.

### 2.2. Comparación PS2 vs PC
- **Cabecera:** Idéntica (`nMesh=3`, `nMat=5`, `nBone=1`).
- **Tamaño:** PS2 es 4 veces más pequeño (466 KB vs 1.9 MB).
- **Offsets:** Los bloques de PS2 son más pequeños (`b3=53.488` bytes vs `135.120` en PC).
- **Índices en PS2:** También son basura (`6816, 48879, 25690...`).
- **Conclusión:** El formato `.cpc` es el mismo en PS2 y PC, pero el `.DAT` de PS2 está empaquetado de una forma que no hemos podido desentrañar. El `.IDX` no es una tabla de offsets directos.

## 3. Herramientas y Scripts Desarrollados

- **`analyze_cpc.py`:** Búsqueda de firmas `.cpc` en `LEGION.DAT` y análisis de offsets.
- **`export_obj.py`:** Exportación de vértices e índices a `.obj` para visualización en Blender/ViewSTL.
- **`find_ps2_model.py`:** Extracción del modelo de PS2 desde `LEGION.DAT`.
- **`compare_indices.py`:** Comparación de índices entre PS2 y PC.
- **`verify_ps2_model.py`:** Verificación del modelo extraído contra el `.IDX`.
- **`test_indices_block3.py`:** Prueba de lectura de índices desde `b3_start + numVerts * 14`.

## 4. Estado Actual del Proyecto

- **Modelo `.cpc`:** Vértices correctos (9.443), índices incorrectos (729, insuficientes para 4.943 triángulos).
- **Visualización:** El modelo se ve como una maraña de triángulos en `ModelDebugger` y en ViewSTL.
- **Juego (`Game.cpp`):** Menú, intro, HUD, player y stage funcionan. El modelo de Sieg es un placeholder (cubo o cápsula).
- **Próximos pasos:** 
  1. Dejar el modelo 3D en pausa y centrarse en el gameplay.
  2. Volver a Ghidra y decompilar `FUN_0056c200` (la función que crea el IndexBuffer).
  3. Buscar herramientas de modding de Chaos Legion en la comunidad.

## 5. Lecciones Aprendidas

- **No rendirse con el análisis estático:** Ghidra es la herramienta más fiable, pero requiere tiempo y paciencia.
- **Comparar con otras versiones:** La ISO de PS2 nos dio pistas valiosas (misma cabecera, mismo formato).
- **Usar scripts de Python para validar hipótesis:** Es más rápido que modificar el código C++ cada vez.
- **Aceptar los límites:** A veces es mejor dejar un problema en pausa y seguir con otras partes del proyecto.