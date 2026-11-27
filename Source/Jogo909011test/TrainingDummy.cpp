#include "TrainingDummy.h"
#include "Jogo909011test.h"
#include "HealthComponent.h"

#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ATrainingDummy::ATrainingDummy()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable); // pode ser agarrado e carregado
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CylinderMesh.Object);
	}

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void ATrainingDummy::BeginPlay()
{
	Super::BeginPlay();

	InitialTransform = GetActorTransform();
	PatrolOrigin = GetActorLocation();

	HealthComponent->OnHealthChanged.AddDynamic(this, &ATrainingDummy::HandleHealthChanged);
	HealthComponent->OnDeath.AddDynamic(this, &ATrainingDummy::HandleDeath);
}

void ATrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); // DeltaSeconds já vem multiplicado por CustomTimeDilation

	if (HealthComponent->IsDead())
	{
		return;
	}

	if (bPatrol && !bMovementLocked)
	{
		PatrolTime += DeltaSeconds;
		const FVector Right = InitialTransform.GetRotation().GetRightVector();
		SetActorLocation(PatrolOrigin + Right * FMath::Sin(PatrolTime * PatrolSpeed) * PatrolDistance);
	}

	AttackTimer += DeltaSeconds;
	if (AttackTimer >= AttackInterval)
	{
		AttackTimer = 0.f;
		TryAttack();
	}
}

void ATrainingDummy::TryAttack()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player || FVector::Dist(Player->GetActorLocation(), GetActorLocation()) > AttackRange)
	{
		return;
	}

	const bool bHit = FMath::FRand() <= HitChance;
	DrawDebugLine(GetWorld(), GetActorLocation(), Player->GetActorLocation(), bHit ? FColor::Red : FColor::White,
		false, 0.3f, 0, bHit ? 4.f : 1.f);

	if (bHit)
	{
		UGameplayStatics::ApplyDamage(Player, AttackDamage, nullptr, this, UDamageType::StaticClass());
	}
}

void ATrainingDummy::SetMovementLocked(bool bLocked)
{
	bMovementLocked = bLocked;
	if (!bLocked)
	{
		PatrolOrigin = GetActorLocation();
		PatrolTime = 0.f;
	}
}

void ATrainingDummy::HandleHealthChanged(float NewHealth, float Delta)
{
	if (Delta < 0.f)
	{
		UE_LOG(LogJogo909011test, Log, TEXT("%s recebeu %.0f de dano (vida: %.0f)"), *GetName(), -Delta, NewHealth);
	}
}

void ATrainingDummy::HandleDeath()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Orange, FString::Printf(TEXT("%s foi derrotado!"), *GetName()));
	}

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	GetWorldTimerManager().SetTimer(ReviveTimerHandle, this, &ATrainingDummy::Revive, RespawnDelay, false);
}

void ATrainingDummy::Revive()
{
	SetActorTransform(InitialTransform);
	PatrolOrigin = InitialTransform.GetLocation();
	PatrolTime = 0.f;
	AttackTimer = 0.f;
	bMovementLocked = false;
	CustomTimeDilation = 1.f;

	HealthComponent->ResetHealth();
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}
