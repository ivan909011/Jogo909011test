#pragma once

#include "CoreMinimal.h"
#include "Ability.h"
#include "EnergyOrbAbility.generated.h"

/** Núcleo Carmesim: segure para carregar uma esfera de energia; solte para disparar. */
UCLASS()
class JOGO909011TEST_API UEnergyOrbAbility : public UAbility
{
	GENERATED_BODY()

public:
	UEnergyOrbAbility();

protected:
	virtual void OnActivate() override;
	virtual void OnTick(float DeltaSeconds) override;
	virtual void OnRelease() override;

	UPROPERTY(EditAnywhere, Category = "Orb", meta = (ClampMin = "0.1"))
	float MaxChargeTime = 2.f;

	UPROPERTY(EditAnywhere, Category = "Orb", meta = (ClampMin = "0"))
	float MinDamage = 30.f;

	UPROPERTY(EditAnywhere, Category = "Orb", meta = (ClampMin = "0"))
	float MaxDamage = 150.f;

	UPROPERTY(EditAnywhere, Category = "Orb", meta = (ClampMin = "0"))
	float MinRadius = 150.f;

	UPROPERTY(EditAnywhere, Category = "Orb", meta = (ClampMin = "0"))
	float MaxRadius = 450.f;

	UPROPERTY(EditAnywhere, Category = "Orb")
	FLinearColor OrbColor = FLinearColor(0.9f, 0.05f, 0.1f);

private:
	float GetChargeAlpha() const;
	float ChargeStartTime = 0.f;
};
