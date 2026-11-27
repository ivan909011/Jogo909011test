#include "EnergyProjectile.h"
#include "Jogo909011test.h"
#include "HealthComponent.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AEnergyProjectile::AEnergyProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 4.f;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(20.f);
	// Bate em cenário/objetos; Pawns (inclusive o próprio jogador) só por sobreposição.
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRelativeScale3D(FVector(0.4f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Visual->SetStaticMesh(SphereMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial.Succeeded())
	{
		Visual->SetMaterial(0, ShapeMaterial.Object);
	}
}

void AEnergyProjectile::BeginPlay()
{
	Super::BeginPlay();

	Direction = GetActorForwardVector();
	if (AActor* MyOwner = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(MyOwner, true);
	}
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AEnergyProjectile::HandleOverlap);
}

void AEnergyProjectile::InitProjectile(float InDamage, float InRadius, float InScale, const FLinearColor& InColor)
{
	Damage = InDamage;
	Radius = InRadius;
	SetActorScale3D(FVector(InScale));

	if (UMaterialInstanceDynamic* Material = Visual->CreateAndSetMaterialInstanceDynamic(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), InColor);
	}
}

void AEnergyProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bExploded)
	{
		return;
	}

	const FVector Start = GetActorLocation();
	const FVector Target = Start + Direction * Speed * DeltaSeconds;

	FHitResult Hit;
	SetActorLocation(Target, true, &Hit);

	if (Hit.bBlockingHit)
	{
		const AActor* HitActor = Hit.GetActor();
		const UHealthComponent* HitHealth = HitActor ? HitActor->FindComponentByClass<UHealthComponent>() : nullptr;

		if (Hit.bStartPenetrating && !(HitHealth && !HitHealth->IsDead()))
		{
			// Já começou encostado em cenário (ex.: ao nascer): atravessa sem explodir.
			SetActorLocation(Target, false);
		}
		else
		{
			Explode(Hit.ImpactPoint, Hit.GetActor());
		}
	}
}

void AEnergyProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Só explode ao encostar em algo com vida (inimigos), nunca no dono nem em triggers.
	if (!OtherActor || OtherActor == GetOwner() || OtherActor == this)
	{
		return;
	}
	const UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>();
	if (Health && !Health->IsDead())
	{
		Explode(GetActorLocation(), OtherActor);
	}
}

void AEnergyProjectile::Explode(const FVector& Location, const AActor* HitActor)
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;

	UE_LOG(LogJogo909011test, Log, TEXT("Núcleo Carmesim explodiu em %s (acertou: %s)"),
		*Location.ToString(), *GetNameSafe(HitActor));

	TArray<AActor*> Ignore;
	if (AActor* MyOwner = GetOwner())
	{
		Ignore.Add(MyOwner);
	}

	UGameplayStatics::ApplyRadialDamage(this, Damage, Location, Radius, UDamageType::StaticClass(), Ignore,
		this, GetInstigatorController(), true);
	DrawDebugSphere(GetWorld(), Location, Radius, 24, FColor::Red, false, 1.f, 0, 3.f);

	Destroy();
}
