# Technical Decisions

This document explains **how** the gameplay systems are built, **why** each decision was made, the
trade-offs, and the **real bugs** found and fixed during development.

- Engine: Unreal Engine 5.8.4 (Linux, Vulkan)
- Language: C++ (Blueprint is used only to assign the character mesh and animation)

---

## 1. Architecture: composition over inheritance

The character (`AJogo909011testCharacter`) is an **orchestrator**. It owns components and abilities and
reacts to their events, but holds no game rules itself.

| Responsibility | Lives in | Talks to others via |
|---|---|---|
| Health, damage, death | `UHealthComponent` | `OnHealthChanged`, `OnDeath` |
| XP and evolution stages | `UPowerComponent` | `OnStageChanged`, `OnXPChanged` |
| Special abilities | `UAbility` subclasses | Called by the character (press/release/tick) |
| Interaction | `IInteractable` | `Execute_Interact` |
| Visual evolution | The character | Listens to `OnStageChanged` |

**Why:** the same `UHealthComponent` runs on the hero and on the training dummy with zero duplicated code.
`UPowerComponent` knows nothing about visuals, so the visual layer can be replaced (placeholder meshes today,
a MetaHuman later) without touching progression logic.

## 2. Damage always goes through the engine's damage pipeline

No ability modifies health directly. Everything calls `UGameplayStatics::ApplyDamage` or
`ApplyRadialDamage`. `UHealthComponent` subscribes to its owner's `OnTakeAnyDamage` in `BeginPlay`.

**Why:** any damage source (abilities, the damage zone, the dummy's attack, future weapons) works
automatically on anything that has a health component. The attacker never needs to know the victim's type.

## 3. Data-driven progression (`FPowerStage`)

Each stage is a `USTRUCT` with: display name, required XP, body scale, muscle (0–1), hair colour and length,
`TearAmount` (suit tearing, 0–1), speed and jump multipliers. Defaults are set in the constructor, but the
array is `EditAnywhere`.

**Why:** a designer can rebalance the whole progression in the editor without recompiling.

**Trade-off:** defaults live in C++. A `UDataAsset` would be the next step for larger projects.

## 4. Visual evolution is interpolated, not snapped

Every `Tick`, the character interpolates its current visual (`FInterpTo` / `CInterpTo`) toward the target
stage: body width from 0.85 (slim) to 1.3 (max muscle), hair colour and size, and `TearAmount`.

- On a placeholder static mesh: width/height via component scale.
- On a skeletal mesh: X/Y scale, plus a `Muscle` morph target if the mesh has one.
- `TearAmount` is pushed as a scalar parameter to a `UMaterialInstanceDynamic` created for **every** material
  slot. Materials without the parameter simply ignore it.

**Why:** smooth transitions read better, and the code is ready for the final art (MetaHuman with a muscle
morph and a suit material with a tear mask) without changes.

## 5. Enhanced Input built in C++

`CreateDefaultInput()` creates `UInputAction` and `UInputMappingContext` objects with `NewObject` at runtime:

- WASD → one `Axis2D` action. `UInputModifierSwizzleAxis` turns W/S into the Y axis; `UInputModifierNegate`
  makes S and A negative.
- G → `UInputTriggerHold` (0.5 s, one-shot) to prevent accidental activation of a lethal move.
- 1–4 → one boolean action each, bound to *Started* (press) and *Completed* (release).

**Why:** the project runs with no input assets at all. Every property is `EditDefaultsOnly`, so assets
configured in a Blueprint take precedence when present.

## 6. Ability system (`UAbility`)

A simplified take on the Gameplay Ability System.

- `UAbility` is an abstract `UObject` marked `DefaultToInstanced` and `EditInlineNew`. The character creates
  the four abilities as default subobjects and stores them in an `Instanced` `TArray<TObjectPtr<UAbility>>`.
- Lifecycle: `TryActivate` → `OnActivate` → `OnTick` → `OnRelease` / `OnCancel` → `End(bStartCooldown)`.
- `TryActivate` centralises the rules: owner alive, owner not busy, stage within `RequiredStage`/`MaxStage`,
  cooldown elapsed. Failures show the reason on screen.
- Shared helpers: `FindDamageableActorsInSphere` (overlap filtered to living actors with a health component),
  `IsDamageable`, `ShowMessage`.
- `End(false)` is used when an ability fails (e.g. no target), so the player is not punished with a cooldown.

**Compared with GAS:** no attribute sets, gameplay effects, gameplay tags, prediction or replication. Those
would be the natural next steps for a multiplayer game.

## 7. Last Resort: a state machine

`EFinisherState { None, Ascending, Apex, Diving }`, advanced from `Tick`.

1. Sphere overlap (radius 250) picks the nearest living actor.
2. The target is attached with `AttachToActor(KeepWorldTransform)` and its collision disabled; player input
   is disabled and character movement set to none.
3. Ascend 1,500 units, flip (roll 180°), pause 0.4 s.
4. Dive with `SetActorLocation(..., bSweep = true)` until a blocking hit (5 s safety timeout).
5. Impact: detach, lethal damage to the target, radial shockwave, lethal damage to self.

**Why a state machine:** each phase has different rules, and dying mid-move must be safe — `CancelFinisher()`
releases the target and restores rotation from any state.

## 8. Crimson Core projectile: manual swept movement

`AEnergyProjectile` moves itself in `Tick` with a sweep instead of using `UProjectileMovementComponent`.

- Collision: blocks world geometry, **overlaps** pawns, ignores camera and visibility channels.
- A sweep that *starts* penetrating world geometry passes through (spawn safety); one that touches a living
  actor explodes.
- The ability checks point-blank first: a sweep from the character to the muzzle point. If it hits, the orb
  explodes immediately.
- Aim: if the camera sees a living target, aim at it; otherwise use the control rotation with pitch ≥ 0.
  Final direction always has Z ≥ 0, so the orb never dives into the floor.

**Why:** full control over what counts as a hit, and no interaction with the owner's own collision.

## 9. Psychic Grip: aim assist and interruptible hold

- Target selection: (1) camera-centre sphere sweep; (2) fallback aim assist — the living actor best aligned
  with the camera's horizontal forward vector, within 35°, with a clear line of sight.
- While held, the target floats in front of the player (`VInterpTo`) and takes 15 damage/s, applied in whole
  units through an accumulator.
- The ability subscribes to the **player's** `OnHealthChanged`; any damage taken breaks the grip and drops the
  target. It unsubscribes in `Cleanup()`.
- `TWeakObjectPtr` holds the target, so a destroyed actor never leaves a dangling pointer.

## 10. Time Rift: per-actor time dilation

Sets `CustomTimeDilation = 0.2` on living actors within 1,000 units. Because an actor's `Tick` receives a
`DeltaSeconds` already scaled by its dilation, the dummy's patrol **and** attack timer slow down with no
extra code.

The ability **ends immediately** and an `FTimerHandle` restores dilation after 5 s, so the player can combo
other abilities on slowed enemies.

## 11. Training dummy

Same `UHealthComponent` as the hero. Patrols with a sine offset, attacks the player within 800 units every
2 s (35% hit chance, 10 damage), respawns at its initial transform after 5 s. `SetMovementLocked()` pauses
patrol while grabbed and restarts it from the current position when released.

---

## Debugging log

Newest first. Each entry: symptom → root cause → fix.

| Symptom | Root cause | Fix |
|---|---|---|
| No ability worked after Time Rift | The ability stayed active for its 5 s duration; `IsBusy()` blocked everything | End immediately; restore dilation with a timer |
| Psychic Grip missed nearby targets | Screen-centre aim pointed at the floor in a third-person view | Horizontal aim-assist cone + line-of-sight check |
| Orb "didn't fly" and vanished near the hero | Camera pitched down → orb flew diagonally into the floor and exploded in < 0.3 s | Target-aware aim, Z ≥ 0 clamp |
| Point-blank orb passed through the enemy | Spawned 1.8 m ahead, inside the target; "started penetrating → pass through" rule | Pre-fire point-blank sweep; explode on living actors |
| Orb stuck on the hero | `BlockAllDynamic` collided with the hero's own mesh | Pawns set to overlap, manual sweep, `IgnoreActorWhenMoving(owner)` |
| Compile error: `'const FVector' does not provide a call operator` | Local variable `End` shadowed `UAbility::End()` | Renamed to `TraceStart` / `TraceEnd` |
| Enemy attacked but was invisible | Placed with negative Z, under the floor | Snap to floor (End key) |
| W moved backwards, A moved right | Skeletal mesh rotated 180° relative to the capsule | Mesh yaw −90°, now also set in the C++ constructor |
| Placeholder cylinder still shown after creating `BP_Heroi` | `ConstructorHelpers::FClassFinder` in the GameMode only runs at editor startup | Restart the editor after creating the Blueprint |
| Hair colour never changed | Default sphere material has no `Color` parameter | Assign `BasicShapeMaterial` before creating the dynamic instance |
| Endless death loop | Damage zone placed on top of the PlayerStart | Moved the zone away |
| SM6 warnings (Virtual Shadow Maps, Nanite) | Vulkan on Linux requires Shader Model 6 for these features | Regular shadow maps; lighter on an integrated GPU |
| Editor instability on Linux | Engine's SDL3 backend has issues under Wayland | Always launch with `SDL_VIDEODRIVER=x11` |

---

## Known limitations

- Debug text and debug shapes are used instead of UI and VFX.
- Placeholder hair (sphere) and Epic's mannequin instead of the final character.
- On the mannequin, "muscle" widens the whole mesh uniformly (no muscle morph target available).
- The dummy is a simple actor, not an AI-controlled pawn (no Behavior Tree / NavMesh).
- Single-player only; nothing is replicated.
- No automated tests and no profiling pass yet.
