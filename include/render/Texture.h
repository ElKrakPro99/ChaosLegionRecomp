// include/render/Texture.h
#pragma once
#include <GL/glew.h>
#include <cstdint>
#include <cstddef>

GLuint LoadTGA(const char* filename);
GLuint LoadTGAEx(const char* filename, int* outW, int* outH);

// Carga un TGA desde memoria (bytes crudos del archivo TGA completo)
// Devuelve 0 si falla.
GLuint LoadTGAFromMemory(const uint8_t* data, size_t size);