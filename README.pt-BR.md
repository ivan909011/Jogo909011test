# Jogo909011test — Sistemas de gameplay em Unreal Engine 5 com C++

> **English:** [README.md](README.md)

Protótipo de ação em terceira pessoa feito em **Unreal Engine 5.8.4** com **C++**, desenvolvido no **Linux**.
O protagonista é um executivo comum que esconde um poder enorme: ao carregar energia ele evolui por
**5 estágios**, ganha músculos, muda o cabelo, rasga o terno e libera **um golpe especial novo a cada estágio**.

O foco do projeto é **programação de gameplay**: arquitetura por componentes, um sistema de habilidades
inspirado no GAS, design orientado a dados, colisões/traces e debugging real.

![Visão geral: carregando poder e evoluindo de estágio](docs/media/overview.gif)

---

## Destaques

- **~2.900 linhas de C++** em 14 classes de gameplay, sem lógica em Blueprint e sem assets de input.
- **Enhanced Input criado inteiramente em C++** em tempo de execução (Input Actions, Mapping Context, modificadores `Swizzle`/`Negate`, trigger `Hold`), com opção de sobrescrever por assets (`EditDefaultsOnly`).
- **Componentes reutilizáveis**: `UHealthComponent` e `UPowerComponent` se comunicam só por delegates dinâmicos.
- **Sistema de habilidades próprio** (`UAbility`): regras de ativação, liberação por estágio, cooldown e ciclo de vida completo.
- **Progressão orientada a dados**: cada estágio é um `USTRUCT` editável (`FPowerStage`).
- **Máquina de estados** para um golpe em várias fases (agarrar → subir → virar → mergulhar → impacto).
- **Câmera lenta por ator**, **mira assistida**, **detecção de queima-roupa** e **projétil com movimento manual por sweep**.
- **Evolução visual controlada pelo C++**: interpolação suave da largura do corpo, cor/tamanho do cabelo e do parâmetro de material `TearAmount` (rasgo do terno).

## Poderes

| Tecla | Estágio | Poder | O que faz | Técnica |
|---|---|---|---|---|
| G (segurar) | Comum (só nele) | **Último Recurso** | Agarra o inimigo, sobe, vira de ponta-cabeça e mergulha — os dois morrem no impacto | Máquina de estados, `AttachToActor`, movimento com sweep |
| 1 | Desperto | **Investida Relâmpago** | Dispara para frente acertando todos no caminho | Overlap por frame, `IgnoreActorWhenMoving` |
| 2 (segurar/soltar) | Ascendido | **Núcleo Carmesim** | Esfera carregada: dano, raio e tamanho crescem com o tempo de carga | Ator spawnado, sweep manual, `ApplyRadialDamage` |
| 3 (segurar/soltar) | Titã | **Garra Psíquica** | Agarra à distância e enforca; soltar arremessa. Se o inimigo acertar o jogador, ele se solta | Mira assistida (cone + linha de visão), dano contínuo, delegates |
| 4 | Lendário | **Fenda Temporal** | Inimigos por perto em câmera lenta por 5 s | `CustomTimeDilation` + timer |

## Demonstração

| Último Recurso (G) | Investida Relâmpago (1) |
|---|---|
| ![Último Recurso](docs/media/last-resort.gif) | ![Investida Relâmpago](docs/media/dash.gif) |
| **Núcleo Carmesim (2)** | **Garra Psíquica (3)** |
| ![Núcleo Carmesim](docs/media/crimson-core.gif) | ![Garra Psíquica](docs/media/psychic-grip.gif) |
| **Fenda Temporal (4)** | |
| ![Fenda Temporal](docs/media/time-rift.gif) | |

## Estágios de evolução

| Estágio | XP | Corpo | Terno (`TearAmount`) | Cabelo | Velocidade / Pulo |
|---|---|---|---|---|---|
| Comum | 0 | magro | intacto (0,0) | castanho | 1,00x / 1,00x |
| Desperto | 100 | definido | primeiros rasgos (0,2) | cobre | 1,15x / 1,10x |
| Ascendido | 300 | musculoso | paletó rasgado (0,45) | carmesim | 1,30x / 1,25x |
| Titã | 700 | muito musculoso | camisa em farrapos (0,7) | violeta | 1,50x / 1,40x |
| Lendário | 1500 | musculatura máxima | totalmente rasgado (1,0) | esmeralda | 1,75x / 1,60x |

## Arquitetura

```mermaid
flowchart LR
    GM[GameModeBase] -- spawna --> CH
    BP[BP_Heroi<br/>modelo + animação] -- herda de --> CH
    CH[Character<br/>câmera, input,<br/>visual, Último Recurso]
    CH --> HC[UHealthComponent]
    CH --> PC[UPowerComponent<br/>dados FPowerStage]
    CH -. chama .-> IN[IInteractable<br/>HealthPickup]
    CH --> AB[UAbility x4]
    AB --> PR[AEnergyProjectile]
    AB -- ApplyDamage --> TD[ATrainingDummy<br/>seu próprio UHealthComponent]
    PR -- ApplyRadialDamage --> TD
```

**Ideia central:** o personagem possui componentes e habilidades e reage aos eventos deles — ele não guarda
as regras. Nenhum golpe mexe na vida diretamente: tudo passa por `ApplyDamage` / `ApplyRadialDamage`, que
chega ao `UHealthComponent` do alvo pelo `OnTakeAnyDamage`.

Detalhes: [docs/TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md) (em inglês)

## Controles

| Tecla | Ação |
|---|---|
| W A S D / Mouse | Andar / câmera |
| Espaço | Pular |
| E | Interagir (ex.: cubo de cura) |
| F (segurar) | Carregar poder (50 XP/s) |
| G (segurar 0,5 s) | Último Recurso (só no estágio Comum) |
| 1 · 2 · 3 · 4 | Poderes por estágio |

## Como compilar (Linux)

```bash
git clone https://github.com/ivan909011/Jogo909011test.git
cd Jogo909011test
export UE_ROOT=~/UnrealEngine/UE_5.8
"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" Jogo909011testEditor Linux Development \
  -project="$PWD/Jogo909011test.uproject" -waitmutex
SDL_VIDEODRIVER=x11 "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/Jogo909011test.uproject"
```

Abra `Content/MapaTeste` e aperte Play.

## Próximos passos

- [ ] HUD em UMG (vida, XP, cooldowns)
- [ ] Efeitos Niagara e sons
- [ ] Personagem final: MetaHuman, terno com material de rasgo, morph de músculo
- [ ] Inimigo com Behavior Tree
- [ ] Profiling (Unreal Insights, `stat unit`)
- [ ] Replicação multiplayer

## Créditos

Modelo e animações provisórios: template Terceira Pessoa da Epic Games (Manny/Quinn).
