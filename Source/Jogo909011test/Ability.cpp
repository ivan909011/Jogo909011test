#include "Ability.h"
#include "Jogo909011testCharacter.h"
#include "HealthComponent.h"
#include "PowerComponent.h"

#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

void UAbility::Initialize(AJogo909011testCharacter* InOwner)
{
	OwnerCharacter = InOwner;
}

UWorld* UAbility::GetWorld() const
{
	const AJogo909011testCharacter* Owner = OwnerCharacter.Get();
	return Owner ? Owner->GetWorld() : nullptr;
}

bool UAbility::IsUnlockedAtStage(int32 Stage) const
{
	return Stage >= RequiredStage && (MaxStage < 0 || Stage <= MaxStage);
}

bool UAbility::TryActivate()
{
	AJogo909011testCharacter* Owner = OwnerCharacter.Get();
	UWorld* World = GetWorld();
	if (!Owner || !World || bActive)
	{
		return false;
	}

	if (Owner->GetHealthComponent()->IsDead() || Owner->IsBusy())
	{
		return false;
	}

	const int32 Stage = Owner->GetPowerComponent()->GetCurrentStageIndex();
	if (!IsUnlockedAtStage(Stage))
	{
		ShowMessage(FString::Printf(TEXT("%s: libera no estágio %d."), *DisplayName.ToString(), RequiredStage + 1), FColor::Yellow);
		return false;
	}

	const float Now = World->GetTimeSeconds();
	if (Now < CooldownEndTime)
	{
		ShowMessage(FString::Printf(TEXT("%s: recarregando (%.1fs)"), *DisplayName.ToString(), CooldownEndTime - Now), FColor::Yellow);
		return false;
	}

	bActive = true;
	OnActivate();
	return true;
}

void UAbility::Release()
{
	if (bActive)
	{
		OnRelease();
	}
}

void UAbility::TickAbility(float DeltaSeconds)
{
	if (bActive)
	{
		OnTick(DeltaSeconds);
	}
}

void UAbility::Cancel()
{
	if (bActive)
	{
		OnCancel();
		End(false);
	}
}

void UAbility::End(bool bStartCooldown)
{
	bActive = false;
	if (bStartCooldown)
	{
		if (const UWorld* World = GetWorld())
		{
			CooldownEndTime = World->GetTimeSeconds() + Cooldown;
		}
	}
}

void UAbility::ShowMessage(const FString& Message, const FColor& Color, float Time) const
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(8, Time, Color, Message);
	}
}

bool UAbility::IsDamageable(const AActor* Actor)
{
	const UHealthComponent* Health = Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
	return Health && !Health->IsDead();
}

TArray<AActor*> UAbility::FindDamageableActorsInSphere(const FVector& Center, float Radius) const
{
	TArray<AActor*> Result;
	UWorld* World = GetWorld();
	AJogo909011testCharacter* Owner = OwnerCharacter.Get();
	if (!World)
	{
		return Result;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AbilityOverlap), false, Owner);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
		FCollisionShape::MakeSphere(Radius), Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (Actor && Actor != Owner && IsDamageable(Actor))
		{
			Result.AddUnique(Actor);
		}
	}
	return Result;
}
