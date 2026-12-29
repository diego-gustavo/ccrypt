# ccrypt

CLI em C11 para comprimir arquivos com zlib e criptografar com OpenSSL.

Este commit traz só o esqueleto CMake. Os comandos ainda não estão implementados.

## Build

Dependências: compilador C11, CMake 3.16+, zlib e OpenSSL (libcrypto).

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```
