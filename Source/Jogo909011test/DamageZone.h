#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DamageZone.generated.h"

class UBoxComponent;

/** Área que causa dano contínuo a qualquer Pawn dentro dela. */
UCLASS()
class JOGO909011TEST_API ADamageZone : public AActor
{
	GENERATED_BODY()

public:
	ADamageZone();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0"))
	float DamagePerSecond = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.05"))
	float DamageInterval = 0.5f;

private:
	void ApplyDamageToOverlappingPawns();

	FTimerHandle DamageTimerHandle;
};
