# ccrypt

CLI em C11 para comprimir arquivos com zlib e criptografar com OpenSSL.

Este commit adiciona o cabeçalho `ZCR1`, a I/O segura e o parsing da CLI. Os comandos de compressão e criptografia ainda não estão implementados.

## CLI

```
ccrypt pack       <entrada> [-o saida] [-f]
ccrypt unpack     <entrada> [-o saida] [-f]
ccrypt compress   <entrada> [-o saida] [-f]
ccrypt decompress <entrada> [-o saida] [-f]
ccrypt encrypt    <entrada> [-o saida] [-f]
ccrypt decrypt    <entrada> [-o saida] [-f]
ccrypt help
```

- A senha é pedida no terminal, sem eco, com confirmação ao proteger. `-p` fica só para testes e scripts.
- Saída padrão: `arquivo.ccrypt`, `arquivo.zz`, `arquivo.enc`. No unpack/decompress/decrypt, a extensão é removida se bater; senão `-o` é obrigatório.
- `-f` permite sobrescrever. Sem isso, a ferramenta recusa se o destino já existir.
- A escrita vai para um arquivo temporário no mesmo diretório e só então é renomeada.

## Formato do arquivo (versão 1)

Inteiros em big-endian. Cabeçalho fixo de 48 bytes:

- `0..3` magic `ZCR1`
- `4` versão `1`
- `5` flags: bit0 comprimido, bit1 criptografado
- `6..7` reservado `0`
- `8..11` iterações PBKDF2 (`0` se não criptografado)
- `12..27` salt de 16 bytes (zeros se não criptografado)
- `28..39` nonce GCM de 12 bytes (zeros se não criptografado)
- `40..47` tamanho original em uint64

Na leitura: rejeitar magic/versão/flags inválidos, iterações fora de `[100000, 5000000]`, e arquivo truncado.

## Build

Dependências: compilador C11, CMake 3.16+, zlib e OpenSSL (libcrypto).

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```
