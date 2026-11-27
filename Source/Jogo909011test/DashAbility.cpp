#include "DashAbility.h"
#include "Jogo909011testCharacter.h"

#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "DashAbility"

UDashAbility::UDashAbility()
{
	DisplayName = LOCTEXT("Name", "Investida Relâmpago");
	RequiredStage = 1;
	Cooldown = 3.f;
}

void UDashAbility::OnActivate()
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();

	Direction = FRotator(0.f, Owner->GetControlRotation().Yaw, 0.f).Vector();
	Owner->SetActorRotation(Direction.Rotation());
	Owner->GetCharacterMovement()->StopMovementImmediately();

	Elapsed = 0.f;
	HitActors.Reset();
	ShowMessage(DisplayName.ToString() + TEXT("!"), FColor::Orange);
}

void UDashAbility::OnTick(float DeltaSeconds)
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	if (!Owner)
	{
		End();
		return;
	}

	// Acerta quem estiver perto e passa através dele.
	for (AActor* Actor : FindDamageableActorsInSphere(Owner->GetActorLocation(), HitRadius))
	{
		if (!HitActors.Contains(Actor))
		{
			HitActors.Add(Actor);
			Owner->GetCapsuleComponent()->IgnoreActorWhenMoving(Actor, true);
			UGameplayStatics::ApplyDamage(Actor, Damage, Owner->GetController(), Owner, UDamageType::StaticClass());
		}
	}

	const FVector Start = Owner->GetActorLocation();
	FHitResult Hit;
	Owner->SetActorLocation(Start + Direction * DashSpeed * DeltaSeconds, true, &Hit);
	DrawDebugLine(GetWorld(), Start, Owner->GetActorLocation(), FColor::Yellow, false, 0.5f, 0, 6.f);

	Elapsed += DeltaSeconds;
	if (Elapsed >= DashDuration || Hit.bBlockingHit)
	{
		Finish();
	}
}

void UDashAbility::Finish()
{
	ClearIgnoredActors();
	if (AJogo909011testCharacter* Owner = GetOwnerCharacter())
	{
		Owner->GetCharacterMovement()->Velocity = Direction * 600.f; // sai do dash com um pouco de embalo
	}
	End();
}

void UDashAbility::OnCancel()
{
	ClearIgnoredActors();
}

void UDashAbility::ClearIgnoredActors()
{
	if (AJogo909011testCharacter* Owner = GetOwnerCharacter())
	{
		for (const TWeakObjectPtr<AActor>& Actor : HitActors)
		{
			if (Actor.IsValid())
			{
				Owner->GetCapsuleComponent()->IgnoreActorWhenMoving(Actor.Get(), false);
			}
		}
	}
	HitActors.Reset();
}

#undef LOCTEXT_NAMESPACE
