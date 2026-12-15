import struct

def buscar_bloques_vertices(filename):
    with open(filename, 'rb') as f:
        data = f.read()
    
    num_floats = len(data) // 4
    floats = struct.unpack(f'<{num_floats}f', data[:num_floats*4])
    
    # Buscar bloques de 8 floats donde los últimos 3 (posición) sean variados
    bloques = []
    for i in range(0, num_floats - 7, 8):
        # Los 5 primeros floats (índices 0-4) suelen ser basura o ceros
        # Los 3 últimos (índices 5-7) son la posición X, Y, Z
        x, y, z = floats[i+5], floats[i+6], floats[i+7]
        
        # Filtrar: que no sean NaN, ni infinito, ni basura
        if abs(x) < 1000 and abs(y) < 1000 and abs(z) < 1000:
            # Que no sean todos cero
            if abs(x) > 0.001 or abs(y) > 0.001 or abs(z) > 0.001:
                bloques.append((i, x, y, z))
    
    print(f"Encontrados {len(bloques)} bloques de 8 floats con posición válida")
    
    # Mostrar los primeros 20 bloques
    for i, x, y, z in bloques[:20]:
        print(f"Offset {i*4}: ({x:.2f}, {y:.2f}, {z:.2f})")

if __name__ == "__main__":
    buscar_bloques_vertices("p000.cpc")