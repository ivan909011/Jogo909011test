# Jogo909011test

Projeto Unreal Engine 5.8 em C++.

## Requisitos
- Unreal Engine 5.8 para Linux
- Git + Git LFS

## Como compilar (Linux)
1. Clone: `git clone <url-do-repo>` (com Git LFS instalado)
2. Gere os arquivos de projeto:
   `<pasta-da-unreal>/Engine/Build/BatchFiles/Linux/GenerateProjectFiles.sh -project="$PWD/Jogo909011test.uproject" -game`
3. Compile:
   `<pasta-da-unreal>/Engine/Build/BatchFiles/Linux/Build.sh Jogo909011testEditor Linux Development -project="$PWD/Jogo909011test.uproject"`
4. Abra o editor:
   `<pasta-da-unreal>/Engine/Binaries/Linux/UnrealEditor "$PWD/Jogo909011test.uproject"`

## Estrutura
- `Config/` – configurações do projeto
- `Content/` – assets (.uasset/.umap via Git LFS)
- `Source/Jogo909011test/` – código C++
