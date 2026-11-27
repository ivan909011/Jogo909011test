#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnergyProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Esfera de energia que voa em linha reta e explode ao colidir, causando dano em área.
 * O movimento é feito manualmente com sweep, ignorando o dono e colisões que já começam encostadas.
 */
UCLASS()
class JOGO909011TEST_API AEnergyProjectile : public AActor
{
	GENERATED_BODY()

public:
	AEnergyProjectile();

	virtual void Tick(float DeltaSeconds) override;

	void InitProjectile(float InDamage, float InRadius, float InScale, const FLinearColor& InColor);

	/** Explode imediatamente (ex.: disparo à queima-roupa). */
	void ExplodeAt(const FVector& Location, const AActor* HitActor) { Explode(Location, HitActor); }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(EditAnywhere, Category = "Projectile", meta = (ClampMin = "0"))
	float Speed = 2500.f;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void Explode(const FVector& Location, const AActor* HitActor);

	FVector Direction = FVector::ForwardVector;
	float Damage = 30.f;
	float Radius = 250.f;
	bool bExploded = false;
};
