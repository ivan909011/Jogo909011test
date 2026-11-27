#include "HealthPickup.h"
#include "HealthComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

AHealthPickup::AHealthPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetRelativeScale3D(FVector(0.4f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}

	Rotator = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Rotator"));
	Rotator->RotationRate = FRotator(0.f, 90.f, 0.f);
}

void AHealthPickup::Interact_Implementation(AActor* Interactor)
{
	UHealthComponent* Health = Interactor ? Interactor->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Health)
	{
		return;
	}

	if (Health->GetCurrentHealth() >= Health->GetMaxHealth())
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(3, 2.f, FColor::Yellow, TEXT("Vida já está cheia."));
		}
		return;
	}

	Health->Heal(HealAmount);
	Destroy();
}

FText AHealthPickup::GetInteractionText_Implementation() const
{
	return FText::Format(NSLOCTEXT("Jogo909011test", "HealPickup", "Curar {0}"), FText::AsNumber(HealAmount));
}
