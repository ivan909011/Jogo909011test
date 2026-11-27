#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "HealthPickup.generated.h"

class UStaticMeshComponent;
class URotatingMovementComponent;

/** Item de cura: olhe para ele e aperte E. */
UCLASS()
class JOGO909011TEST_API AHealthPickup : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AHealthPickup();

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionText_Implementation() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<URotatingMovementComponent> Rotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	float HealAmount = 25.f;
};
