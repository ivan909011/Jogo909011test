#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PowerComponent.generated.h"

/** Um estágio de evolução do personagem. Totalmente configurável no editor. */
USTRUCT(BlueprintType)
struct FPowerStage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	FText DisplayName;

	/** XP total necessário para alcançar este estágio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power", meta = (ClampMin = "0"))
	float RequiredXP = 0.f;

	/** Multiplicador de altura do corpo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0.1"))
	float BodyScale = 1.f;

	/** 0 = normal, 1 = musculatura máxima (alarga o corpo / controla morph target). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0", ClampMax = "1"))
	float Muscle = 0.f;

	/** Quanto a roupa está rasgada: 0 = terno intacto, 1 = totalmente rasgado (parâmetro de material). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0", ClampMax = "1"))
	float TearAmount = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor HairColor = FLinearColor(0.25f, 0.15f, 0.08f);

	/** Multiplicador do comprimento/volume do cabelo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0.1"))
	float HairLength = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gameplay", meta = (ClampMin = "0.1"))
	float SpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gameplay", meta = (ClampMin = "0.1"))
	float JumpMultiplier = 1.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStageChangedSignature, int32, NewStageIndex, const FPowerStage&, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnXPChangedSignature, float, CurrentXP, float, NextStageXP);

/**
 * Sistema de poder/evolução: acumula XP (ex.: carregando energia) e avança
 * por estágios definidos em dados. Não conhece o visual do dono — só emite eventos.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class JOGO909011TEST_API UPowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPowerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Power")
	void AddXP(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Power")
	void StartCharging();

	UFUNCTION(BlueprintCallable, Category = "Power")
	void StopCharging();

	UFUNCTION(BlueprintPure, Category = "Power")
	bool IsCharging() const { return bIsCharging; }

	UFUNCTION(BlueprintPure, Category = "Power")
	int32 GetCurrentStageIndex() const { return CurrentStageIndex; }

	UFUNCTION(BlueprintPure, Category = "Power")
	const FPowerStage& GetCurrentStage() const;

	UFUNCTION(BlueprintPure, Category = "Power")
	float GetCurrentXP() const { return CurrentXP; }

	/** XP do próximo estágio, ou -1 se já estiver no máximo. */
	UFUNCTION(BlueprintPure, Category = "Power")
	float GetNextStageXP() const;

	UPROPERTY(BlueprintAssignable, Category = "Power")
	FOnStageChangedSignature OnStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Power")
	FOnXPChangedSignature OnXPChanged;

protected:
	virtual void BeginPlay() override;

	/** Estágios em ordem crescente de RequiredXP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	TArray<FPowerStage> Stages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power", meta = (ClampMin = "0"))
	float ChargeXPPerSecond = 50.f;

private:
	void UpdateStage();

	float CurrentXP = 0.f;
	int32 CurrentStageIndex = 0;
	bool bIsCharging = false;
};
