#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Ability.generated.h"

class AJogo909011testCharacter;

/**
 * Base de um sistema de habilidades simples (inspirado no Gameplay Ability System).
 * Cada habilidade define estágio mínimo/máximo e cooldown; o personagem só repassa
 * input (pressionar/soltar) e Tick.
 */
UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class JOGO909011TEST_API UAbility : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(AJogo909011testCharacter* InOwner);

	/** Tenta ativar; mostra o motivo na tela se não puder. */
	bool TryActivate();
	void Release();
	void TickAbility(float DeltaSeconds);
	void Cancel();

	bool IsActive() const { return bActive; }
	bool IsUnlockedAtStage(int32 Stage) const;
	const FText& GetDisplayName() const { return DisplayName; }

	virtual UWorld* GetWorld() const override;

protected:
	virtual void OnActivate() {}
	virtual void OnRelease() {}
	virtual void OnTick(float DeltaSeconds) {}
	virtual void OnCancel() {}

	/** Encerra a habilidade. bStartCooldown = false quando ela "falhou" (ex.: sem alvo). */
	void End(bool bStartCooldown = true);

	AJogo909011testCharacter* GetOwnerCharacter() const { return OwnerCharacter.Get(); }

	/** Mensagem curta na tela (mesma linha para todas as habilidades). */
	void ShowMessage(const FString& Message, const FColor& Color = FColor::White, float Time = 2.f) const;

	/** Atores vivos com UHealthComponent dentro da esfera (exceto o dono). */
	TArray<AActor*> FindDamageableActorsInSphere(const FVector& Center, float Radius) const;
	static bool IsDamageable(const AActor* Actor);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText DisplayName;

	/** Estágio mínimo para liberar a habilidade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	int32 RequiredStage = 0;

	/** Estágio máximo em que pode ser usada (-1 = sem limite). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	int32 MaxStage = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Cooldown = 2.f;

private:
	TWeakObjectPtr<AJogo909011testCharacter> OwnerCharacter;
	bool bActive = false;
	float CooldownEndTime = 0.f;
};
