// src/render/Texture.cpp
#include "render/Texture.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <cstdint>
#include <algorithm>
#include <string>
#include "render/Texture.h"

// ─── Núcleo compartido: parsea desde cualquier istream ───
static GLuint LoadTGAFromStream(std::istream& in, int* outW, int* outH) {
    uint8_t header[18];
    in.read(reinterpret_cast<char*>(header), 18);
    if (!in) { std::cerr << "[TGA] Cabecera incompleta\n"; return 0; }

    uint8_t  idLength    = header[0];
    uint8_t  colorMapType = header[1];
    uint8_t  imageType   = header[2];
    uint16_t colorMapStart  = header[3] | (header[4] << 8);
    uint16_t colorMapLength = header[5] | (header[6] << 8);
    uint8_t  colorMapDepth  = header[7];
    uint16_t width  = header[12] | (header[13] << 8);
    uint16_t height = header[14] | (header[15] << 8);
    uint8_t  bpp        = header[16];
    uint8_t  imageDesc  = header[17];

    if (imageType != 1 && imageType != 2 && imageType != 3 && imageType != 10) {
        std::cerr << "[TGA] Tipo no soportado: " << (int)imageType << "\n";
        return 0;
    }

    if (idLength > 0) in.seekg(idLength, std::ios::cur);

    // Leer paleta si la hay
    std::vector<uint8_t> palette;
    if (colorMapType == 1) {
        int palBytes = (colorMapDepth + 7) / 8;
        palette.resize(colorMapLength * palBytes);
        in.read(reinterpret_cast<char*>(palette.data()), palette.size());
    }

    int bytesPerPixel = bpp / 8;
    int imageSize = width * height * bytesPerPixel;
    std::vector<uint8_t> data;

    if (imageType == 10) {
        // RLE
        while (data.size() < (size_t)imageSize) {
            uint8_t packetHeader;
            in.read(reinterpret_cast<char*>(&packetHeader), 1);
            if (!in) break;
            int count = (packetHeader & 0x7F) + 1;
            bool isRLE = (packetHeader & 0x80) != 0;

            if (isRLE) {
                uint8_t pixel[4];
                in.read(reinterpret_cast<char*>(pixel), bytesPerPixel);
                for (int i = 0; i < count; i++) {
                    data.insert(data.end(), pixel, pixel + bytesPerPixel);
                }
            } else {
                for (int i = 0; i < count; i++) {
                    uint8_t pixel[4];
                    in.read(reinterpret_cast<char*>(pixel), bytesPerPixel);
                    data.insert(data.end(), pixel, pixel + bytesPerPixel);
                }
            }
        }
        data.resize(imageSize);
    } else if (imageType == 1) {
        // Paleta
        std::vector<uint8_t> indices(width * height);
        in.read(reinterpret_cast<char*>(indices.data()), indices.size());

        int palBytes = (colorMapDepth + 7) / 8;
        int outBpp = (palBytes == 4) ? 4 : 3;
        data.resize(width * height * outBpp);

        for (int i = 0; i < width * height; i++) {
            int idx = indices[i] - colorMapStart;
            if (idx < 0 || idx >= colorMapLength) idx = 0;
            const uint8_t* palColor = &palette[idx * palBytes];
            for (int c = 0; c < outBpp; c++) {
                data[i * outBpp + c] = (c < palBytes) ? palColor[c] : 0xFF;
            }
        }
        bytesPerPixel = outBpp;
        imageSize = data.size();
    } else {
        data.resize(imageSize);
        in.read(reinterpret_cast<char*>(data.data()), imageSize);
    }

    // BGR → RGB
    for (int i = 0; i < imageSize; i += bytesPerPixel) {
        std::swap(data[i], data[i + 2]);
    }

    // TGA tipo 1 (paleta): negro → transparente
    if (imageType == 1 && bytesPerPixel == 3) {
        std::vector<uint8_t> newData(width * height * 4);
        for (int i = 0; i < width * height; i++) {
            uint8_t r = data[i * 3 + 0];
            uint8_t g = data[i * 3 + 1];
            uint8_t b = data[i * 3 + 2];
            newData[i * 4 + 0] = r;
            newData[i * 4 + 1] = g;
            newData[i * 4 + 2] = b;
            newData[i * 4 + 3] = (r == 0 && g == 0 && b == 0) ? 0 : 255;
        }
        data = newData;
        bytesPerPixel = 4;
    }

    // Voltear verticalmente si hace falta
    if (!(imageDesc & 0x20)) {
        for (int y = 0; y < height / 2; y++) {
            for (int x = 0; x < width * bytesPerPixel; x++) {
                std::swap(data[y * width * bytesPerPixel + x],
                          data[(height - 1 - y) * width * bytesPerPixel + x]);
            }
        }
    }

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    GLenum format = (bytesPerPixel == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                 format, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (outW) *outW = width;
    if (outH) *outH = height;

    return texID;
}

// ─── APIs públicas ───

GLuint LoadTGA(const char* filename) {
    return LoadTGAEx(filename, nullptr, nullptr);
}

GLuint LoadTGAEx(const char* filename, int* outW, int* outH) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "[TGA] No se pudo abrir " << filename << "\n";
        return 0;
    }
    return LoadTGAFromStream(file, outW, outH);
}

GLuint LoadTGAFromMemory(const uint8_t* data, size_t size) {
    if (!data || size == 0) return 0;

    // istringstream copia los bytes, pero es simple y seguro.
    // Para un TGA de 1 MB la copia es aceptable.
    std::string buf(reinterpret_cast<const char*>(data), size);
    std::istringstream in(buf, std::ios::binary);
    return LoadTGAFromStream(in, nullptr, nullptr);
}