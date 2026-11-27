#include "DamageZone.h"

#include "Components/BoxComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADamageZone::ADamageZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(200.f, 200.f, 100.f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetHiddenInGame(false); // visível durante o jogo, para testes
	Box->ShapeColor = FColor::Red;
	Box->SetLineThickness(3.f);
}

void ADamageZone::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(DamageTimerHandle, this, &ADamageZone::ApplyDamageToOverlappingPawns,
		DamageInterval, true);
}

void ADamageZone::ApplyDamageToOverlappingPawns()
{
	TArray<AActor*> Overlapping;
	Box->GetOverlappingActors(Overlapping, APawn::StaticClass());

	const float Damage = DamagePerSecond * DamageInterval;
	for (AActor* Actor : Overlapping)
	{
		UGameplayStatics::ApplyDamage(Actor, Damage, nullptr, this, UDamageType::StaticClass());
	}
}
