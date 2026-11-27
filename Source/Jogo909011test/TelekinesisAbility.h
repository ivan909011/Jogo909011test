#pragma once

#include "CoreMinimal.h"
#include "Ability.h"
#include "TelekinesisAbility.generated.h"

/**
 * Garra Psíquica: agarra um inimigo à distância e o enforca aos poucos.
 * Soltar a tecla arremessa o inimigo. Se o inimigo acertar o jogador, ele se solta.
 */
UCLASS()
class JOGO909011TEST_API UTelekinesisAbility : public UAbility
{
	GENERATED_BODY()

public:
	UTelekinesisAbility();

protected:
	virtual void OnActivate() override;
	virtual void OnTick(float DeltaSeconds) override;
	virtual void OnRelease() override;
	virtual void OnCancel() override;

	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float Range = 3000.f;

	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float AimRadius = 80.f;

	/** Mira assistida: ângulo máximo (graus) entre a direção da câmera e o inimigo. */
	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0", ClampMax = "90"))
	float AimAssistAngle = 35.f;

	/** Distância à frente do jogador onde o inimigo fica flutuando. */
	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float HoldDistance = 450.f;

	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float HoldHeight = 150.f;

	/** Dano por segundo enquanto o inimigo está preso (enforcamento). */
	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float ChokeDamagePerSecond = 15.f;

	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float ThrowSpeed = 3000.f;

	UPROPERTY(EditAnywhere, Category = "Telekinesis", meta = (ClampMin = "0"))
	float ThrowDamage = 60.f;

private:
	enum class EState : uint8 { None, Holding, Flying };

	AActor* FindTarget() const;
	void Throw(const FVector& Direction, float DamageOnImpact);
	void Cleanup();

	UFUNCTION()
	void HandleOwnerHealthChanged(float NewHealth, float Delta);

	EState State = EState::None;
	TWeakObjectPtr<AActor> Target;
	FVector FlyDirection = FVector::ZeroVector;
	float FlyDamage = 0.f;
	float FlyTime = 0.f;
	float ChokeAccumulator = 0.f;
};
