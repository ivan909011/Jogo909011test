#include "EnergyOrbAbility.h"
#include "EnergyProjectile.h"
#include "Jogo909011testCharacter.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "EnergyOrbAbility"

UEnergyOrbAbility::UEnergyOrbAbility()
{
	DisplayName = LOCTEXT("Name", "Núcleo Carmesim");
	RequiredStage = 2;
	Cooldown = 1.5f;
}

float UEnergyOrbAbility::GetChargeAlpha() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Clamp((World->GetTimeSeconds() - ChargeStartTime) / MaxChargeTime, 0.f, 1.f) : 0.f;
}

void UEnergyOrbAbility::OnActivate()
{
	ChargeStartTime = GetWorld()->GetTimeSeconds();
}

void UEnergyOrbAbility::OnTick(float DeltaSeconds)
{
	ShowMessage(FString::Printf(TEXT("%s: carregando %.0f%% (solte para disparar)"),
		*DisplayName.ToString(), GetChargeAlpha() * 100.f), OrbColor.ToFColor(true), 0.2f);
}

void UEnergyOrbAbility::OnRelease()
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		End(false);
		return;
	}

	const float Alpha = GetChargeAlpha();
	const FVector MuzzleStart = Owner->GetActorLocation() + FVector(0.f, 0.f, 60.f);

	// Mira: a câmera de terceira pessoa olha levemente para baixo, então não usamos a direção dela direto.
	// 1) Se houver um inimigo na mira da câmera, mira nele.
	// 2) Senão, atira na direção da câmera, mas nunca para baixo.
	const UCameraComponent* Camera = Owner->GetFollowCamera();
	FVector AimDirection;
	{
		const FVector CameraStart = Camera->GetComponentLocation();
		const FVector CameraEnd = CameraStart + Camera->GetForwardVector() * 5000.f;

		FHitResult AimHit;
		FCollisionQueryParams AimParams(SCENE_QUERY_STAT(EnergyOrbAim), false, Owner);
		const bool bAimHit = World->SweepSingleByChannel(AimHit, CameraStart, CameraEnd, FQuat::Identity,
			ECC_Visibility, FCollisionShape::MakeSphere(60.f), AimParams);

		if (bAimHit && IsDamageable(AimHit.GetActor()))
		{
			AimDirection = (AimHit.GetActor()->GetActorLocation() - MuzzleStart).GetSafeNormal();
		}
		else
		{
			FRotator AimRotation = Owner->GetControlRotation();
			AimRotation.Pitch = FRotator::NormalizeAxis(AimRotation.Pitch);
			AimRotation.Pitch = FMath::Max(AimRotation.Pitch, 0.f);
			AimDirection = AimRotation.Vector();
		}

		// Regra de ouro: a esfera nunca desce (só vai reto ou para cima), para não bater no chão.
		AimDirection.Z = FMath::Max(AimDirection.Z, 0.f);
		AimDirection = AimDirection.GetSafeNormal();
		if (AimDirection.IsNearlyZero())
		{
			AimDirection = Owner->GetActorForwardVector();
		}
	}
	FVector SpawnLocation = MuzzleStart + AimDirection * 180.f;

	// Queima-roupa: se houver algo entre o personagem e o ponto de saída, explode ali mesmo.
	FHitResult CloseHit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnergyOrbMuzzle), false, Owner);
	const bool bPointBlank = World->SweepSingleByChannel(CloseHit, MuzzleStart, SpawnLocation, FQuat::Identity,
		ECC_Visibility, FCollisionShape::MakeSphere(30.f), QueryParams);
	if (bPointBlank)
	{
		SpawnLocation = CloseHit.Location;
	}

	FActorSpawnParameters Params;
	Params.Owner = Owner;
	Params.Instigator = Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AEnergyProjectile* Projectile = World->SpawnActor<AEnergyProjectile>(
		AEnergyProjectile::StaticClass(), SpawnLocation, AimDirection.Rotation(), Params))
	{
		Projectile->InitProjectile(
			FMath::Lerp(MinDamage, MaxDamage, Alpha),
			FMath::Lerp(MinRadius, MaxRadius, Alpha),
			FMath::Lerp(1.f, 3.f, Alpha),
			OrbColor);

		if (bPointBlank)
		{
			Projectile->ExplodeAt(CloseHit.ImpactPoint, CloseHit.GetActor());
		}
	}

	ShowMessage(FString::Printf(TEXT("%s! (%.0f%%)"), *DisplayName.ToString(), Alpha * 100.f), OrbColor.ToFColor(true));
	End();
}

#undef LOCTEXT_NAMESPACE
