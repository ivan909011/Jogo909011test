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
  Os estágios (`FPowerStage`, editáveis no editor) definem musculatura (o personagem começa magro
  e vai alargando, sem mudar de altura), cor e volume do cabelo, velocidade e pulo. A transição visual é interpolada suavemente, e o valor de
  musculatura já controla um morph target caso o corpo seja um Skeletal Mesh (ex.: MetaHuman).

### Estágios padrão
| Estágio | XP | Corpo | Terno (`TearAmount`) | Cabelo |
|---|---|---|---|---|
| Comum | 0 | magro | intacto (0.0) | castanho |
| Desperto | 100 | definido | primeiros rasgos (0.2) | cobre |
| Ascendido | 300 | musculoso | paletó rasgado (0.45) | carmesim |
| Titã | 700 | muito musculoso | camisa em farrapos (0.7) | violeta |
| Lendário | 1500 | musculatura máxima | totalmente rasgado (1.0) | esmeralda |

**Conceito do personagem:** um executivo comum, de terno e gravata, que esconde um poder enorme. A cada estágio a roupa rasga mais — controlado por um parâmetro escalar `TearAmount` (0–1) aplicado em todos os materiais do modelo e interpolado suavemente.

### Especial: Último Recurso
Disponível **apenas no estágio mais fraco**. Segurando **G** perto de um inimigo, o personagem o
agarra, sobe carregando-o, vira de ponta-cabeça no topo e mergulha de volta ao chão — o impacto
derrota os dois. Implementado como uma pequena máquina de estados (subida → pausa → mergulho com
sweep de colisão → impacto). Qualquer ator com `UHealthComponent` pode ser agarrado. Alcance,
altura, velocidades, pausa e onda de choque são configuráveis.

### Poderes por estágio (sistema de habilidades)
Sistema de habilidades próprio, inspirado no Gameplay Ability System: a classe base `UAbility`
cuida de estágio mínimo/máximo, cooldown e ciclo de vida (ativar → tick → soltar/cancelar → fim);
cada poder é uma subclasse. Os poderes de estágios anteriores continuam disponíveis.

| Tecla | Estágio | Poder | Técnica |
|---|---|---|---|
| 1 | Desperto | **Investida Relâmpago**: dispara para frente acertando todos no caminho | sweep + `IgnoreActorWhenMoving` |
| 2 | Ascendido | **Núcleo Carmesim**: segure para carregar, solte para disparar uma esfera que explode | `UProjectileMovementComponent`, dano em área |
| 3 | Titã | **Garra Psíquica**: agarra o inimigo à distância e o enforca; soltar a tecla arremessa. Se o inimigo acertar o jogador, ele se solta | sweep pela câmera, dano contínuo, delegates |
| 4 | Lendário | **Fenda Temporal**: inimigos ao redor ficam em câmera lenta | `CustomTimeDilation` por ator |

- **`ATrainingDummy`**: inimigo de treino com `UHealthComponent`; patrulha, tenta acertar o
  jogador de tempos em tempos (afetado pela Fenda Temporal), é derrotado e reaparece.

## Controles
| Tecla | Ação |
|---|---|
| W A S D | Mover |
| Mouse | Câmera |
| Espaço | Pular |
| E | Interagir |
| F (segurar) | Carregar poder / evoluir |
| G (segurar) | Último Recurso: agarra o inimigo próximo (só no estágio magro) |
| 1 / 2 / 3 / 4 | Poderes liberados por estágio |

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
├── TrainingDummy.*             Inimigo de treino (patrulha e contra-ataque)
├── Ability.*                   Base do sistema de habilidades
├── DashAbility.*               Investida Relâmpago
├── EnergyOrbAbility.*          Núcleo Carmesim
├── EnergyProjectile.*          Projétil do Núcleo Carmesim
├── TelekinesisAbility.*        Garra Psíquica
├── TimeRiftAbility.*           Fenda Temporal
└── Jogo909011testGameModeBase.* GameMode (define o pawn padrão)
```
