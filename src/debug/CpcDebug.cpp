#include "debug/CpcDebug.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <initializer_list>

static void hexdump(const char* tag, const uint8_t* p, size_t n) {
    printf("[%s] %zu bytes:\n", tag, n);
    for (size_t i = 0; i < n; i++) {
        printf("%02X ", p[i]);
        if ((i & 15) == 15) printf("\n");
    }
    if (n & 15) printf("\n");
}

void debug_dump_cpc(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) { printf("[DBG] no se pudo abrir %s\n", path); return; }

    fseek(f, 0, SEEK_END); long fileSize = ftell(f); fseek(f, 0, SEEK_SET);

    uint32_t hdr[12] = {0};
    fread(hdr, 4, 12, f);

    printf("\n================ %s (0x%lX = %ld bytes) ================\n",
           path, fileSize, fileSize);
    printf("[HDR] magic=0x%X nMesh=%u nMat=%u nBone=%u\n",
           hdr[0], hdr[1], hdr[2], hdr[3]);
    printf("[HDR] hdrSize=0x%X  b1=0x%X  b2=0x%X  b3=0x%X\n",
           hdr[4], hdr[5], hdr[6], hdr[7]);
    long sum = 0x30L + hdr[5] + hdr[6] + hdr[7];
    printf("[HDR] sum=0x%lX  diff=0x%lX (diff==0 => bloques bien contados)\n",
           sum, fileSize - sum);

    // [HDR] primeros 512 bytes del archivo
    fseek(f, 0, SEEK_SET);
    uint8_t head[512];
    fread(head, 1, 512, f);
    hexdump("HDR+512", head, 512);

    // [B1] primeros 512 bytes del Bloque 1 (materiales)
    fseek(f, 0x30, SEEK_SET);
    uint8_t b1[512];
    fread(b1, 1, 512, f);
    hexdump("B1 ", b1, 512);

    // [B2] primeros 256 bytes del Bloque 2 (esqueleto)
    fseek(f, 0x30 + hdr[5], SEEK_SET);
    uint8_t b2[256];
    fread(b2, 1, 256, f);
    hexdump("B2 ", b2, 256);

    // [B3] primeros 512 bytes del Bloque 3 (vértices)
    long b3start = 0x30L + hdr[5] + hdr[6];
    printf("[B3 ] inicio=0x%lX\n", b3start);
    fseek(f, b3start, SEEK_SET);
    uint8_t b3[512];
    size_t got3 = fread(b3, 1, 512, f);
    hexdump("B3 ", b3, got3);

    // [TAIL] últimos 256 bytes
    fseek(f, fileSize - 256, SEEK_SET);
    uint8_t tail[256];
    fread(tail, 1, 256, f);
    hexdump("TAIL", tail, 256);

    // Búsqueda de firma CDCDCDCD en todo el archivo
    fseek(f, 0, SEEK_SET);
    std::vector<uint8_t> all(fileSize);
    fread(all.data(), 1, fileSize, f);
    int count = 0;
    for (long i = 0; i + 4 <= fileSize; i++) {
        if (all[i]==0xCD && all[i+1]==0xCD && all[i+2]==0xCD && all[i+3]==0xCD) {
            if (count < 20) printf("[CD] offset 0x%lX\n", i);
            count++;
        }
    }
    printf("[CD] total de ocurrencias de CDCDCDCD: %d\n", count);

    // Barrido de strides sobre B3
    printf("[B3 ] barrido de strides:\n");
    for (int stride : {24,28,32,36,40,44,48,52,56,60,64,68,72}) {
        int in = 0;
        int maxV = (int)(got3 / stride);
        if (maxV > 200) maxV = 200;
        for (int v = 0; v < maxV; v++) {
            float x, y, z;
            memcpy(&x, b3 + (size_t)v*stride,     4);
            memcpy(&y, b3 + (size_t)v*stride + 4, 4);
            memcpy(&z, b3 + (size_t)v*stride + 8, 4);
            if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z) &&
                std::fabs(x) < 10 && std::fabs(y) < 10 && std::fabs(z) < 10)
                in++;
        }
        printf("       stride=%2d  inRange=%3d/%3d\n", stride, in, maxV);
    }

    fclose(f);
}
