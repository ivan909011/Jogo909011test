# Jogo909011test — Unreal Engine 5 C++ Gameplay Systems

> **Português:** [README.pt-BR.md](README.pt-BR.md)

A third-person action prototype built in **Unreal Engine 5.8.4** with **C++**, developed on **Linux**.
The hero is an ordinary office worker hiding an enormous power: as he charges energy he evolves through
**5 stages**, gains muscle, changes his hair, tears his suit — and unlocks a **new special ability at each stage**.

The focus of this project is **gameplay programming**: component-based architecture, a lightweight
ability system inspired by GAS, data-driven design, collision/trace work and real debugging.

![Overview: charging power and evolving through the stages](docs/media/overview.gif)

---

## Highlights

- **~2,900 lines of C++** across 14 gameplay classes — no Blueprint logic, no input assets.
- **Enhanced Input created entirely in C++** at runtime (Input Actions, Mapping Context, `Swizzle`/`Negate` modifiers, `Hold` trigger), with optional asset overrides via `EditDefaultsOnly`.
- **Reusable components**: `UHealthComponent` and `UPowerComponent` communicate only through dynamic multicast delegates.
- **Custom ability system** (`UAbility`): activation rules, stage gating, cooldowns and a full lifecycle (activate → tick → release/cancel → end).
- **Data-driven progression**: every evolution stage is an editable `USTRUCT` (`FPowerStage`).
- **State machine** for a multi-phase finisher (grab → ascend → flip → dive → impact).
- **Per-actor time dilation**, **aim assist**, **point-blank detection**, **manual swept projectile movement**.
- **Visual evolution** driven from C++: smooth interpolation of body width, hair colour/size and a `TearAmount` material parameter for the tearing suit.

## Abilities

| Key | Stage | Ability | What it does | Technique |
|---|---|---|---|---|
| G (hold) | Ordinary (only) | **Last Resort** | Grabs a nearby enemy, flies up, flips upside down and dives — both die on impact | State machine, `AttachToActor`, swept movement |
| 1 | Awakened | **Lightning Dash** | Dashes forward, hitting everyone in its path | Per-frame overlap, `IgnoreActorWhenMoving` |
| 2 (hold/release) | Ascended | **Crimson Core** | Charged energy orb: damage, radius and size scale with charge time | Spawned actor, manual sweep, `ApplyRadialDamage` |
| 3 (hold/release) | Titan | **Psychic Grip** | Telekinetic grab at range, chokes the target; release to throw. Getting hit breaks the grip | Aim assist (cone + line of sight), damage over time, delegates |
| 4 | Legendary | **Time Rift** | Enemies nearby move in slow motion for 5 s | `CustomTimeDilation` + timer |

## Demo

| Last Resort (G) | Lightning Dash (1) |
|---|---|
| ![Last Resort](docs/media/last-resort.gif) | ![Lightning Dash](docs/media/dash.gif) |
| **Crimson Core (2)** | **Psychic Grip (3)** |
| ![Crimson Core](docs/media/crimson-core.gif) | ![Psychic Grip](docs/media/psychic-grip.gif) |
| **Time Rift (4)** | |
| ![Time Rift](docs/media/time-rift.gif) | |

## Evolution stages

| Stage | XP | Body | Suit (`TearAmount`) | Hair | Speed / Jump |
|---|---|---|---|---|---|
| Ordinary | 0 | slim | intact (0.0) | brown | 1.00x / 1.00x |
| Awakened | 100 | toned | first tears (0.2) | copper | 1.15x / 1.10x |
| Ascended | 300 | muscular | jacket torn (0.45) | crimson | 1.30x / 1.25x |
| Titan | 700 | very muscular | shirt in shreds (0.7) | violet | 1.50x / 1.40x |
| Legendary | 1500 | max muscle | fully torn (1.0) | emerald | 1.75x / 1.60x |

Height stays constant — only muscle grows. Transitions are interpolated every frame.

## Architecture

```mermaid
flowchart LR
    GM[GameModeBase] -- spawns --> CH
    BP[BP_Heroi<br/>mesh + animation] -- inherits --> CH
    CH[Character<br/>camera, input,<br/>visuals, Last Resort]
    CH --> HC[UHealthComponent]
    CH --> PC[UPowerComponent<br/>FPowerStage data]
    CH -. calls .-> IN[IInteractable<br/>HealthPickup]
    CH --> AB[UAbility x4]
    AB --> PR[AEnergyProjectile]
    AB -- ApplyDamage --> TD[ATrainingDummy<br/>own UHealthComponent]
    PR -- ApplyRadialDamage --> TD
```

**Key idea:** the character owns components and abilities and reacts to their events — it holds no rules
itself. No ability touches health directly: everything goes through `UGameplayStatics::ApplyDamage` /
`ApplyRadialDamage`, which reaches the target's `UHealthComponent` via `OnTakeAnyDamage`. That is why the
hero, the dummy and the damage zone all share the same health code.

More detail: [docs/TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md)

## Controls

| Input | Action |
|---|---|
| W A S D / Mouse | Move / camera |
| Space | Jump |
| E | Interact (e.g. healing pickup) |
| F (hold) | Charge power (50 XP/s) |
| G (hold 0.5 s) | Last Resort (Ordinary stage only) |
| 1 · 2 · 3 · 4 | Stage abilities |

## Project structure

```
Source/Jogo909011test/
├── Jogo909011testCharacter.*      Hero: camera, input, visual evolution, Last Resort, ability wiring
├── Jogo909011testGameModeBase.*   Picks the pawn (BP_Heroi if present)
├── HealthComponent.*              Reusable health/damage/death + delegates
├── PowerComponent.*               XP, FPowerStage data, stage changes
├── Interactable.h                 Interaction interface (BlueprintNativeEvent)
├── HealthPickup.*                 Healing item implementing IInteractable
├── DamageZone.*                   Periodic damage volume
├── TrainingDummy.*                Enemy: patrol, attack, respawn, time-dilation aware
├── Ability.*                      Ability base class (stage gating, cooldown, lifecycle)
├── DashAbility.*                  Lightning Dash
├── EnergyOrbAbility.*             Crimson Core
├── EnergyProjectile.*             Crimson Core projectile
├── TelekinesisAbility.*           Psychic Grip
└── TimeRiftAbility.*              Time Rift
```

## Building (Linux)

Requirements: Unreal Engine 5.8 for Linux, Git + Git LFS.

```bash
git clone https://github.com/ivan909011/Jogo909011test.git
cd Jogo909011test
export UE_ROOT=~/UnrealEngine/UE_5.8
"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" Jogo909011testEditor Linux Development \
  -project="$PWD/Jogo909011test.uproject" -waitmutex
SDL_VIDEODRIVER=x11 "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/Jogo909011test.uproject"
```

`SDL_VIDEODRIVER=x11` avoids known editor issues under Wayland. Open `Content/MapaTeste` and press Play.

## Debugging highlights

A few real problems solved during development (full list in the technical doc):

- **Projectile exploded at the player's feet** — the third-person camera pitches slightly down, so the orb
  flew diagonally into the floor in under 0.3 s. Fixed with target-aware aiming and a non-negative Z direction.
- **Psychic Grip missed close targets** — screen-centre aim hit the floor. Added a 35° horizontal aim-assist cone with a line-of-sight check.
- **Other abilities locked after Time Rift** — the ability stayed active for its whole duration. It now ends immediately and a timer restores time dilation.
- **Compile error `'const FVector' does not provide a call operator`** — a local variable named `End` shadowed `UAbility::End()`.

## Roadmap

- [ ] UMG HUD (health, XP, cooldowns) instead of debug text
- [ ] Niagara VFX and sounds for each ability
- [ ] Final character: MetaHuman body, suit with tear material, real muscle morph target
- [ ] Behavior Tree AI enemy
- [ ] Profiling pass (Unreal Insights, `stat unit`)
- [ ] Multiplayer replication

## Credits

Placeholder character mesh and animations: Epic Games' Third Person template (Manny/Quinn).
All gameplay code in this repository was written for this project.
