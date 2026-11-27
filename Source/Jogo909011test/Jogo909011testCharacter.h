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
class UAbility;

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
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Ocupado com o Último Recurso ou com outra habilidade ativa. */
	bool IsBusy() const;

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

	/** Habilidades nas teclas 1, 2, 3, 4 (na ordem). Cada uma define o estágio em que libera. */
	UPROPERTY(VisibleAnywhere, Instanced, BlueprintReadOnly, Category = "Abilities")
	TArray<TObjectPtr<UAbility>> Abilities;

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

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SacrificeAction;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> AbilityActions;

	// --- Corpo ---
	/** Largura do corpo no estágio mais fraco (magro). */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0.1"))
	float SkinnyWidth = 0.85f;

	/** Largura do corpo com musculatura máxima. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0.1"))
	float MuscularWidth = 1.3f;

	// --- Especial: Último Recurso (agarra, sobe, mergulha de ponta-cabeça) ---
	/** O especial só pode ser usado até este estágio (0 = só no estágio magro). */
	UPROPERTY(EditDefaultsOnly, Category = "Special")
	int32 SacrificeMaxStage = 0;

	/** Distância máxima para agarrar um inimigo. */
	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float GrabRange = 250.f;

	/** Altura que sobe carregando o inimigo. */
	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float AscendHeight = 1500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "1"))
	float AscendSpeed = 1200.f;

	/** Pausa no ponto mais alto antes de mergulhar. */
	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float ApexPause = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "1"))
	float DiveSpeed = 2500.f;

	/** Onda de choque do impacto em quem estiver perto (além do inimigo agarrado). */
	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float ImpactRadius = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float ImpactDamage = 200.f;

	/** Tempo segurando a tecla para ativar (evita uso acidental). */
	UPROPERTY(EditDefaultsOnly, Category = "Special", meta = (ClampMin = "0"))
	float SacrificeHoldTime = 0.5f;

	// --- Configuração ---
	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractionDistance = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "0"))
	float RespawnDelay = 3.f;

	/** Velocidade da transição visual entre estágios. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (ClampMin = "0.1"))
	float EvolutionBlendSpeed = 3.f;

	/** Socket/osso do Skeletal Mesh onde o cabelo provisório é preso (manequim: "head"). */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FName HairSocketName = TEXT("head");

	/** Ajuste fino da posição do cabelo provisório em relação ao socket. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FVector HairSocketOffset = FVector(12.f, 0.f, 0.f);

	/** Mostra o cabelo provisório (esfera). Desligue quando o modelo tiver cabelo próprio. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	bool bShowPlaceholderHair = true;

	/** Material do modelo cujo parâmetro de cor representa o cabelo (ex.: MetaHuman groom). Opcional. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	int32 HairMaterialSlotOnMesh = -1;

	/** Nome do parâmetro de cor no material do cabelo. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FName HairColorParameterName = TEXT("Color");

	/** Parâmetro escalar (0-1) nos materiais do modelo que controla o rasgo da roupa. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FName TearParameterName = TEXT("TearAmount");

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
	void Sacrifice();

	void ActivateAbility(int32 Index);
	void ReleaseAbility(int32 Index);
	void CancelAllAbilities();
	void OnAbility1Pressed() { ActivateAbility(0); }
	void OnAbility1Released() { ReleaseAbility(0); }
	void OnAbility2Pressed() { ActivateAbility(1); }
	void OnAbility2Released() { ReleaseAbility(1); }
	void OnAbility3Pressed() { ActivateAbility(2); }
	void OnAbility3Released() { ReleaseAbility(2); }
	void OnAbility4Pressed() { ActivateAbility(3); }
	void OnAbility4Released() { ReleaseAbility(3); }
	AActor* FindGrabTarget() const;
	void TickFinisher(float DeltaSeconds);
	void FinisherImpact();
	void CancelFinisher();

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

	/** true quando um Skeletal Mesh foi configurado (ex.: no Blueprint BP_Heroi). */
	bool bUsesSkeletalMesh = false;
	FVector BaseSkeletalScale = FVector::OneVector;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MeshHairMaterial;

	/** Materiais dinâmicos de todos os slots do modelo (roupa, corpo...). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MeshMaterials;

	enum class EFinisherState : uint8 { None, Ascending, Apex, Diving };
	EFinisherState FinisherState = EFinisherState::None;
	TWeakObjectPtr<AActor> GrabbedActor;
	float FinisherApexZ = 0.f;
	float FinisherTimer = 0.f;

	float BaseWalkSpeed = 500.f;
	float BaseJumpZVelocity = 600.f;
};
