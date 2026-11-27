#pragma once

#include "CoreMinimal.h"
#include "Ability.h"
#include "TimerManager.h"
#include "TimeRiftAbility.generated.h"

/**
 * Fenda Temporal: deixa os inimigos ao redor em câmera lenta por alguns segundos.
 * A habilidade termina na hora (o jogador fica livre para usar outros poderes);
 * um timer devolve a velocidade normal aos inimigos depois.
 */
UCLASS()
class JOGO909011TEST_API UTimeRiftAbility : public UAbility
{
	GENERATED_BODY()

public:
	UTimeRiftAbility();

protected:
	virtual void OnActivate() override;

	UPROPERTY(EditAnywhere, Category = "TimeRift", meta = (ClampMin = "0"))
	float Radius = 1000.f;

	UPROPERTY(EditAnywhere, Category = "TimeRift", meta = (ClampMin = "0.01", ClampMax = "1"))
	float TimeDilation = 0.2f;

	UPROPERTY(EditAnywhere, Category = "TimeRift", meta = (ClampMin = "0"))
	float Duration = 5.f;

private:
	void RestoreTime();

	TArray<TWeakObjectPtr<AActor>> AffectedActors;
	FTimerHandle RestoreTimerHandle;
};
