#include "formats/GcsFile.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <ruta_al_GCS>\n";
        return 1;
    }

    GcsFile gcs;
    if (!gcs.Load(argv[1])) {
        std::cerr << "Error cargando " << argv[1] << "\n";
        return 1;
    }

    gcs.DumpInfo();
    return 0;
}