#include "formats/PacFile.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <ruta_al_PAC>\n";
        return 1;
    }

    PacFile pac;
    if (!pac.Load(argv[1])) {
        std::cerr << "Error cargando " << argv[1] << "\n";
        return 1;
    }

    pac.DumpInfo();

    // Test del terreno
    TerrainMesh mesh;
    if (pac.GetTerrainMesh(mesh)) {
        std::cout << "\n[Test] Terreno extraído:\n";
        std::cout << "  Vértices: " << mesh.GetVertexCount() << "\n";
        std::cout << "  Triángulos: " << mesh.GetTriangleCount() << "\n";

        // Mostrar los primeros 3 vértices
        std::cout << "  Primeros 3 vértices:\n";
        for (int i = 0; i < 3 && i < mesh.GetVertexCount(); i++) {
            std::cout << "    (" << mesh.vertices[i*3+0] << ", "
                      << mesh.vertices[i*3+1] << ", "
                      << mesh.vertices[i*3+2] << ")\n";
        }

        // Mostrar los primeros 9 índices (3 triángulos)
        std::cout << "  Primeros 9 índices: ";
        for (int i = 0; i < 9 && i < (int)mesh.indices.size(); i++) {
            std::cout << mesh.indices[i] << " ";
        }
        std::cout << "\n";
    }

    // Test de texturas
    size_t tgaSize = 0;
    const uint8_t* tga = pac.GetSkyTGA(&tgaSize);
    if (tga) {
        std::cout << "\n[Test] Sky TGA: " << tgaSize << " B\n";
    }

    tga = pac.GetTerrainTGA(&tgaSize);
    if (tga) {
        std::cout << "[Test] Terrain TGA: " << tgaSize << " B\n";
    }

    return 0;
}