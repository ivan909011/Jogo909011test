#pragma once

#include "CoreMinimal.h"
#include "Ability.h"
#include "DashAbility.generated.h"

/** Investida Relâmpago: dispara em linha reta e acerta todos no caminho. */
UCLASS()
class JOGO909011TEST_API UDashAbility : public UAbility
{
	GENERATED_BODY()

public:
	UDashAbility();

protected:
	virtual void OnActivate() override;
	virtual void OnTick(float DeltaSeconds) override;
	virtual void OnCancel() override;

	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0"))
	float DashSpeed = 3000.f;

	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0.01"))
	float DashDuration = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0"))
	float HitRadius = 120.f;

	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0"))
	float Damage = 40.f;

private:
	void Finish();
	void ClearIgnoredActors();

	FVector Direction = FVector::ForwardVector;
	float Elapsed = 0.f;
	TArray<TWeakObjectPtr<AActor>> HitActors;
};
