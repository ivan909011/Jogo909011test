#include "TimeRiftAbility.h"
#include "Jogo909011testCharacter.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "TimeRiftAbility"

UTimeRiftAbility::UTimeRiftAbility()
{
	DisplayName = LOCTEXT("Name", "Fenda Temporal");
	RequiredStage = 4;
	Cooldown = 10.f;
}

void UTimeRiftAbility::OnActivate()
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	UWorld* World = GetWorld();
	const FVector Center = Owner->GetActorLocation();

	// Se ainda houver uma fenda anterior ativa, desfaz antes.
	World->GetTimerManager().ClearTimer(RestoreTimerHandle);
	RestoreTime();

	for (AActor* Actor : FindDamageableActorsInSphere(Center, Radius))
	{
		// CustomTimeDilation multiplica o DeltaTime do ator: 0.2 = 5x mais lento.
		Actor->CustomTimeDilation = TimeDilation;
		AffectedActors.Add(Actor);
	}

	DrawDebugSphere(World, Center, Radius, 32, FColor::Purple, false, Duration, 0, 3.f);
	ShowMessage(FString::Printf(TEXT("%s! %d inimigo(s) em câmera lenta por %.0fs."),
		*DisplayName.ToString(), AffectedActors.Num(), Duration), FColor::Purple, Duration);

	World->GetTimerManager().SetTimer(RestoreTimerHandle,
		FTimerDelegate::CreateUObject(this, &UTimeRiftAbility::RestoreTime), Duration, false);

	// Libera o jogador imediatamente para usar outros poderes; o cooldown começa agora.
	End();
}

void UTimeRiftAbility::RestoreTime()
{
	for (const TWeakObjectPtr<AActor>& Actor : AffectedActors)
	{
		if (Actor.IsValid())
		{
			Actor->CustomTimeDilation = 1.f;
		}
	}
	AffectedActors.Reset();
}

#undef LOCTEXT_NAMESPACE
