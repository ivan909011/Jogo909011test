#include "TelekinesisAbility.h"
#include "Jogo909011testCharacter.h"
#include "HealthComponent.h"
#include "TrainingDummy.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "TelekinesisAbility"

UTelekinesisAbility::UTelekinesisAbility()
{
	DisplayName = LOCTEXT("Name", "Garra Psíquica");
	RequiredStage = 3;
	Cooldown = 4.f;
}

AActor* UTelekinesisAbility::FindTarget() const
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	UWorld* World = GetWorld();
	const UCameraComponent* Camera = Owner->GetFollowCamera();

	// 1) Mira exata pelo centro da tela.
	const FVector TraceStart = Camera->GetComponentLocation();
	const FVector TraceEnd = TraceStart + Camera->GetForwardVector() * Range;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(Telekinesis), false, Owner);
	if (World->SweepSingleByChannel(Hit, TraceStart, TraceEnd, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(AimRadius), Params) && IsDamageable(Hit.GetActor()))
	{
		return Hit.GetActor();
	}

	// 2) Mira assistida: o inimigo mais alinhado com a direção da câmera (só no plano horizontal),
	//    dentro do cone e com linha de visão livre a partir do personagem.
	const FVector Eye = Owner->GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector Forward = Camera->GetForwardVector().GetSafeNormal2D();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(AimAssistAngle));

	AActor* Best = nullptr;
	float BestDot = MinDot;

	for (AActor* Candidate : FindDamageableActorsInSphere(Owner->GetActorLocation(), Range))
	{
		const FVector ToCandidate = (Candidate->GetActorLocation() - Eye).GetSafeNormal2D();
		const float Dot = FVector::DotProduct(Forward, ToCandidate);
		if (Dot < BestDot)
		{
			continue;
		}

		FHitResult LineHit;
		const bool bBlocked = World->LineTraceSingleByChannel(LineHit, Eye, Candidate->GetActorLocation(),
			ECC_Visibility, Params) && LineHit.GetActor() != Candidate;
		if (!bBlocked)
		{
			BestDot = Dot;
			Best = Candidate;
		}
	}
	return Best;
}

void UTelekinesisAbility::OnActivate()
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();

	AActor* HitActor = FindTarget();
	if (!HitActor)
	{
		ShowMessage(DisplayName.ToString() + TEXT(": nenhum inimigo na sua frente."), FColor::Yellow);
		End(false);
		return;
	}

	Target = HitActor;
	State = EState::Holding;
	ChokeAccumulator = 0.f;

	Owner->GetCapsuleComponent()->IgnoreActorWhenMoving(HitActor, true);
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(HitActor->GetRootComponent()))
	{
		Root->IgnoreActorWhenMoving(Owner, true);
	}
	if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(HitActor))
	{
		Dummy->SetMovementLocked(true);
	}

	// Se o inimigo acertar o jogador, a pegada se desfaz.
	Owner->GetHealthComponent()->OnHealthChanged.AddDynamic(this, &UTelekinesisAbility::HandleOwnerHealthChanged);

	ShowMessage(DisplayName.ToString() + TEXT("! (solte para arremessar)"), FColor::Cyan);
}

void UTelekinesisAbility::OnTick(float DeltaSeconds)
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	AActor* Victim = Target.Get();
	if (!Owner || !Victim || !IsDamageable(Victim))
	{
		// O inimigo morreu (enforcado) ou sumiu.
		if (State == EState::Holding && Victim)
		{
			ShowMessage(TEXT("O inimigo não conseguiu se soltar..."), FColor::Cyan);
		}
		Cleanup();
		End();
		return;
	}

	if (State == EState::Holding)
	{
		// Flutua à frente do jogador, na direção da câmera.
		const FVector CameraForward = Owner->GetFollowCamera()->GetForwardVector();
		const FVector HoldPoint = Owner->GetActorLocation() + CameraForward * HoldDistance + FVector(0.f, 0.f, HoldHeight);
		Victim->SetActorLocation(FMath::VInterpTo(Victim->GetActorLocation(), HoldPoint, DeltaSeconds, 8.f));
		Victim->AddActorWorldRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));

		// Enforcamento: dano contínuo, aplicado em pequenos pacotes.
		ChokeAccumulator += ChokeDamagePerSecond * DeltaSeconds;
		if (ChokeAccumulator >= 1.f)
		{
			const float Damage = FMath::FloorToFloat(ChokeAccumulator);
			ChokeAccumulator -= Damage;
			UGameplayStatics::ApplyDamage(Victim, Damage, Owner->GetController(), Owner, UDamageType::StaticClass());
		}

		DrawDebugLine(GetWorld(), Owner->GetActorLocation() + FVector(0.f, 0.f, 50.f), Victim->GetActorLocation(),
			FColor::Cyan, false, 0.f, 0, 2.f);
	}
	else if (State == EState::Flying)
	{
		FHitResult Hit;
		Victim->SetActorLocation(Victim->GetActorLocation() + FlyDirection * ThrowSpeed * DeltaSeconds, true, &Hit);
		FlyTime += DeltaSeconds;

		if (Hit.bBlockingHit || FlyTime > 1.5f)
		{
			if (FlyDamage > 0.f)
			{
				UGameplayStatics::ApplyDamage(Victim, FlyDamage, Owner->GetController(), Owner, UDamageType::StaticClass());
				DrawDebugSphere(GetWorld(), Victim->GetActorLocation(), 150.f, 16, FColor::Cyan, false, 1.f, 0, 3.f);
			}
			Cleanup();
			End();
		}
	}
}

void UTelekinesisAbility::OnRelease()
{
	if (State == EState::Holding)
	{
		const AJogo909011testCharacter* Owner = GetOwnerCharacter();
		Throw(Owner->GetFollowCamera()->GetForwardVector(), ThrowDamage);
		ShowMessage(TEXT("Arremessado!"), FColor::Cyan);
	}
}

void UTelekinesisAbility::Throw(const FVector& Direction, float DamageOnImpact)
{
	State = EState::Flying;
	FlyDirection = Direction.GetSafeNormal();
	FlyDamage = DamageOnImpact;
	FlyTime = 0.f;
}

void UTelekinesisAbility::HandleOwnerHealthChanged(float NewHealth, float Delta)
{
	if (State == EState::Holding && Delta < 0.f)
	{
		// O inimigo acertou o jogador: ele se solta e cai.
		ShowMessage(TEXT("O inimigo te acertou e se soltou!"), FColor::Red);
		Throw(FVector::DownVector, 0.f);
	}
}

void UTelekinesisAbility::OnCancel()
{
	Cleanup();
}

void UTelekinesisAbility::Cleanup()
{
	AJogo909011testCharacter* Owner = GetOwnerCharacter();
	AActor* Victim = Target.Get();

	if (Owner)
	{
		Owner->GetHealthComponent()->OnHealthChanged.RemoveDynamic(this, &UTelekinesisAbility::HandleOwnerHealthChanged);
	}

	if (Victim)
	{
		if (Owner)
		{
			Owner->GetCapsuleComponent()->IgnoreActorWhenMoving(Victim, false);
		}
		if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Victim->GetRootComponent()))
		{
			Root->IgnoreActorWhenMoving(Owner, false);
		}
		if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(Victim))
		{
			Dummy->SetMovementLocked(false);
		}
	}

	Target = nullptr;
	State = EState::None;
}

#undef LOCTEXT_NAMESPACE
