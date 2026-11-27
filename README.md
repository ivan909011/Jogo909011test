# Jogo909011test

Projeto Unreal Engine 5.8 em C++, desenvolvido no Linux.

## Funcionalidades
- **Personagem em terceira pessoa** (`AJogo909011testCharacter`) com câmera em spring arm.
- **Enhanced Input em C++**: as Input Actions e o Mapping Context são criados em tempo de execução
  quando nenhum asset é configurado — o projeto roda sem depender de assets de input. Podem ser
  sobrescritos por assets no editor (`EditDefaultsOnly`).
- **Sistema de vida desacoplado** (`UHealthComponent`): escuta `OnTakeAnyDamage` do dono e expõe
  os delegates `OnHealthChanged` e `OnDeath` (Blueprint-assignable). Morte desativa o input e
  renasce após um tempo configurável.
- **Interação por interface** (`IInteractable`, `BlueprintNativeEvent`): line trace a partir da
  câmera; qualquer ator que implemente a interface pode ser usado com **E**.
- **`AHealthPickup`**: item de cura que gira e implementa `IInteractable`.
- **`ADamageZone`**: área que aplica dano periódico via `UGameplayStatics::ApplyDamage`.
- **Sistema de evolução de poder** (`UPowerComponent`): segure **F** para concentrar energia e ganhar XP.
  Os estágios (`FPowerStage`, editáveis no editor) definem tamanho do corpo, musculatura, cor e
  volume do cabelo, velocidade e pulo. A transição visual é interpolada suavemente, e o valor de
  musculatura já controla um morph target caso o corpo seja um Skeletal Mesh (ex.: MetaHuman).

### Estágios padrão
| Estágio | XP | Corpo | Cabelo |
|---|---|---|---|
| Comum | 0 | normal | castanho |
| Desperto | 100 | +5%, mais forte | cobre |
| Ascendido | 300 | +12%, musculoso | carmesim |
| Titã | 700 | +22%, muito musculoso | violeta |
| Lendário | 1500 | +30%, musculatura máxima | esmeralda |

## Controles
| Tecla | Ação |
|---|---|
| W A S D | Mover |
| Mouse | Câmera |
| Espaço | Pular |
| E | Interagir |
| F (segurar) | Carregar poder / evoluir |

## Requisitos
- Unreal Engine 5.8 para Linux
- Git + Git LFS

## Como compilar (Linux)
```bash
export UE_ROOT=~/UnrealEngine/UE_5.8
"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" Jogo909011testEditor Linux Development \
  -project="$PWD/Jogo909011test.uproject" -waitmutex
SDL_VIDEODRIVER=x11 "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/Jogo909011test.uproject"
```

## Estrutura
```
Source/Jogo909011test/
├── Jogo909011testCharacter.*   Personagem, input, câmera, interação
├── HealthComponent.*           Componente de vida com delegates
├── PowerComponent.*            Evolução de poder baseada em estágios (dados)
├── Interactable.h              Interface de interação
├── HealthPickup.*              Item de cura (implementa IInteractable)
├── DamageZone.*                Área de dano periódico
└── Jogo909011testGameModeBase.* GameMode (define o pawn padrão)
```
