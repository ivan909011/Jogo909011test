#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

class UStaticMeshComponent;
class UHealthComponent;

/**
 * Inimigo de treino: patrulha de um lado para o outro, tenta acertar o jogador
 * de tempos em tempos, é derrotado e reaparece após alguns segundos.
 */
UCLASS()
class JOGO909011TEST_API ATrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDummy();

	virtual void Tick(float DeltaSeconds) override;

	/** Trava a patrulha (ex.: enquanto está agarrado). Ao destravar, patrulha a partir de onde está. */
	void SetMovementLocked(bool bLocked);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy", meta = (ClampMin = "0"))
	float RespawnDelay = 5.f;

	// --- Patrulha ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Patrol")
	bool bPatrol = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Patrol", meta = (ClampMin = "0"))
	float PatrolDistance = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Patrol", meta = (ClampMin = "0"))
	float PatrolSpeed = 1.5f;

	// --- Ataque ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Attack", meta = (ClampMin = "0"))
	float AttackRange = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Attack", meta = (ClampMin = "0.1"))
	float AttackInterval = 2.f;

	/** Chance de acertar cada ataque (0 a 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float HitChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|Attack", meta = (ClampMin = "0"))
	float AttackDamage = 10.f;

private:
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float Delta);

	UFUNCTION()
	void HandleDeath();

	void Revive();
	void TryAttack();

	FTimerHandle ReviveTimerHandle;
	FTransform InitialTransform;
	FVector PatrolOrigin = FVector::ZeroVector;
	float PatrolTime = 0.f;
	float AttackTimer = 0.f;
	bool bMovementLocked = false;
};
