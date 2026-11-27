#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "PowerComponent.h"
#include "Jogo909011testCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UHealthComponent;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;

/**
 * Personagem em terceira pessoa com Enhanced Input, vida, interação e evolução de poder.
 * Se nenhum asset de input for configurado no editor, as Input Actions e o
 * Mapping Context são criados em C++ em tempo de execução.
 */
UCLASS()
class JOGO909011TEST_API AJogo909011testCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AJogo909011testCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UHealthComponent* GetHealthComponent() const { return HealthComponent; }
	UPowerComponent* GetPowerComponent() const { return PowerComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// --- Componentes ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Corpo provisório (substituível por um Skeletal Mesh / MetaHuman). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Cabelo provisório: muda cor e volume conforme o estágio. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HairMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPowerComponent> PowerComponent;

	// --- Input (opcional: sobrescreva com assets no editor) ---
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ChargeAction;

	// --- Configuração ---
	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractionDistance = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "0"))
	float RespawnDelay = 3.f;

	/** Velocidade da transição visual entre estágios. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0.1"))
	float EvolutionBlendSpeed = 3.f;

	/** Morph target usado quando o corpo for um Skeletal Mesh com blend shape de músculo. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FName MuscleMorphTargetName = TEXT("Muscle");

private:
	void CreateDefaultInput();

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void StartCharging();
	void StopCharging();

	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float Delta);

	UFUNCTION()
	void HandleDeath();

	UFUNCTION()
	void HandleStageChanged(int32 NewStageIndex, const FPowerStage& NewStage);

	UFUNCTION()
	void HandleXPChanged(float CurrentXP, float NextStageXP);

	void Respawn();
	void ApplyVisuals(const FPowerStage& Visual);

	FTransform SpawnTransform;
	FTimerHandle RespawnTimerHandle;

	/** Visual atual (interpolado) e alvo (do estágio atual). */
	FPowerStage CurrentVisual;
	FPowerStage TargetVisual;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HairMaterial;

	float BaseWalkSpeed = 500.f;
	float BaseJumpZVelocity = 600.f;
};
