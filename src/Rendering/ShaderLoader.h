#pragma once
#include <bgfx/bgfx.h>

#include <fstream>

//! Loads a precompiled bgfx shader binary from disk. Returns an invalid handle if the file is missing.
inline bgfx::ShaderHandle LoadShader(const char* path)
{
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file.is_open())
    return BGFX_INVALID_HANDLE;

  std::streamsize size = file.tellg();
  file.seekg(0, std::ios::beg);

  const bgfx::Memory* mem = bgfx::alloc(uint32_t(size) + 1);
  file.read(reinterpret_cast<char*>(mem->data), size);
  mem->data[size] = '\0';

  return bgfx::createShader(mem);
}
