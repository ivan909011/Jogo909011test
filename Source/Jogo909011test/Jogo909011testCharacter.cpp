#include "Jogo909011testCharacter.h"
#include "Jogo909011test.h"
#include "HealthComponent.h"
#include "Interactable.h"
#include "Ability.h"
#include "DashAbility.h"
#include "EnergyOrbAbility.h"
#include "TelekinesisAbility.h"
#include "TimeRiftAbility.h"
#include "TrainingDummy.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Dimensões da cápsula / cilindro base (unidades da Unreal = cm).
	constexpr float CapsuleRadius = 34.f;
	constexpr float CapsuleHalfHeight = 88.f;
	constexpr float BodyBaseWidth = 0.68f;  // cilindro padrão tem 100 cm de diâmetro
	constexpr float BodyBaseHeight = 1.76f; // e 100 cm de altura
	constexpr float HairBaseWidth = 0.42f;
	constexpr float HairBaseHeight = 0.25f;
}

AJogo909011testCharacter::AJogo909011testCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);

	// O personagem vira na direção do movimento; a câmera segue o controle.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 500.f, 0.f);
	Movement->JumpZVelocity = BaseJumpZVelocity;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = BaseWalkSpeed;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Corpo e cabelo provisórios com meshes da própria engine (sem assets externos).
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HairMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HairMesh"));
	HairMesh->SetupAttachment(RootComponent);
	HairMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		HairMesh->SetStaticMesh(SphereMesh.Object);
	}

	// Material com parâmetro "Color", necessário para mudar a cor do cabelo em tempo de execução.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial.Succeeded())
	{
		HairMesh->SetMaterial(0, ShapeMaterial.Object);
	}

	// Posição padrão para manequins da Epic (pés no chão, olhando para +X).
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -CapsuleHalfHeight), FRotator(0.f, -90.f, 0.f));

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	PowerComponent = CreateDefaultSubobject<UPowerComponent>(TEXT("PowerComponent"));

	// Poderes por estágio (teclas 1-4). O Último Recurso (G) é tratado à parte.
	Abilities.Add(CreateDefaultSubobject<UDashAbility>(TEXT("Ability_Dash")));
	Abilities.Add(CreateDefaultSubobject<UEnergyOrbAbility>(TEXT("Ability_EnergyOrb")));
	Abilities.Add(CreateDefaultSubobject<UTelekinesisAbility>(TEXT("Ability_Telekinesis")));
	Abilities.Add(CreateDefaultSubobject<UTimeRiftAbility>(TEXT("Ability_TimeRift")));

	ApplyVisuals(CurrentVisual);
}

void AJogo909011testCharacter::BeginPlay()
{
	// Se um modelo de verdade foi configurado (Blueprint), esconde o corpo provisório.
	USkeletalMeshComponent* Skeletal = GetMesh();
	bUsesSkeletalMesh = Skeletal && Skeletal->GetSkeletalMeshAsset() != nullptr;

	if (bUsesSkeletalMesh)
	{
		BaseSkeletalScale = Skeletal->GetRelativeScale3D();
		BodyMesh->SetVisibility(false);

		HairMesh->AttachToComponent(Skeletal, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HairSocketName);
		HairMesh->SetRelativeLocation(HairSocketOffset);

		// Material dinâmico em cada slot do modelo, para controlar o rasgo da roupa (e a cor do cabelo).
		MeshMaterials.Reset();
		for (int32 Slot = 0; Slot < Skeletal->GetNumMaterials(); ++Slot)
		{
			UMaterialInstanceDynamic* Material = Skeletal->CreateAndSetMaterialInstanceDynamic(Slot);
			MeshMaterials.Add(Material);
			if (Slot == HairMaterialSlotOnMesh)
			{
				MeshHairMaterial = Material;
			}
		}
	}
	HairMesh->SetVisibility(bShowPlaceholderHair);

	// Material dinâmico do cabelo provisório (BasicShapeMaterial expõe o parâmetro "Color").
	HairMaterial = HairMesh->CreateAndSetMaterialInstanceDynamic(0);

	FLinearColor Unused;
	if (!HairMaterial || !HairMaterial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), Unused))
	{
		UE_LOG(LogJogo909011test, Warning, TEXT("Material do cabelo não tem o parâmetro 'Color' — a cor não vai mudar."));
	}

	// Inscreve-se antes do Super::BeginPlay para receber o estado inicial dos componentes.
	HealthComponent->OnHealthChanged.AddDynamic(this, &AJogo909011testCharacter::HandleHealthChanged);
	HealthComponent->OnDeath.AddDynamic(this, &AJogo909011testCharacter::HandleDeath);
	PowerComponent->OnStageChanged.AddDynamic(this, &AJogo909011testCharacter::HandleStageChanged);
	PowerComponent->OnXPChanged.AddDynamic(this, &AJogo909011testCharacter::HandleXPChanged);

	Super::BeginPlay();

	for (UAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->Initialize(this);
		}
	}

	SpawnTransform = GetActorTransform();
	CurrentVisual = PowerComponent->GetCurrentStage();
	TargetVisual = CurrentVisual;
	ApplyVisuals(CurrentVisual);

	HandleHealthChanged(HealthComponent->GetCurrentHealth(), 0.f);
}

void AJogo909011testCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FinisherState != EFinisherState::None)
	{
		TickFinisher(DeltaSeconds);
	}

	for (UAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->TickAbility(DeltaSeconds);
		}
	}

	// Transição suave entre estágios.
	const float S = EvolutionBlendSpeed;
	CurrentVisual.BodyScale = FMath::FInterpTo(CurrentVisual.BodyScale, TargetVisual.BodyScale, DeltaSeconds, S);
	CurrentVisual.Muscle = FMath::FInterpTo(CurrentVisual.Muscle, TargetVisual.Muscle, DeltaSeconds, S);
	CurrentVisual.HairLength = FMath::FInterpTo(CurrentVisual.HairLength, TargetVisual.HairLength, DeltaSeconds, S);
	CurrentVisual.TearAmount = FMath::FInterpTo(CurrentVisual.TearAmount, TargetVisual.TearAmount, DeltaSeconds, S);
	CurrentVisual.HairColor = FMath::CInterpTo(CurrentVisual.HairColor, TargetVisual.HairColor, DeltaSeconds, S);

	ApplyVisuals(CurrentVisual);

	// Enquanto carrega, o cabelo "pulsa" levemente.
	if (PowerComponent->IsCharging() && HairMaterial)
	{
		const float Pulse = 1.f + 0.5f * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 8.f));
		HairMaterial->SetVectorParameterValue(TEXT("Color"), CurrentVisual.HairColor * Pulse);
	}
}

void AJogo909011testCharacter::ApplyVisuals(const FPowerStage& Visual)
{
	if (bUsesSkeletalMesh)
	{
		// Modelo de verdade: altura fixa; começa magro e alarga conforme ganha músculo.
		USkeletalMeshComponent* Skeletal = GetMesh();
		const float Width = FMath::Lerp(SkinnyWidth, MuscularWidth, Visual.Muscle);
		Skeletal->SetRelativeScale3D(BaseSkeletalScale * FVector(Width, Width, Visual.BodyScale));

		// Cabelo provisório no osso da cabeça (escala em relação ao mundo, pois não herda escala do socket).
		const float HairWidth = 0.28f * Visual.BodyScale;
		HairMesh->SetWorldScale3D(FVector(HairWidth * Visual.HairLength, HairWidth, HairWidth));

		// Pronto para MetaHuman/Skeletal Mesh: controla o morph target de músculo, se existir.
		Skeletal->SetMorphTarget(MuscleMorphTargetName, Visual.Muscle);

		if (MeshHairMaterial)
		{
			MeshHairMaterial->SetVectorParameterValue(HairColorParameterName, Visual.HairColor);
		}

		// Rasgo da roupa: materiais sem esse parâmetro simplesmente ignoram.
		for (UMaterialInstanceDynamic* Material : MeshMaterials)
		{
			if (Material)
			{
				Material->SetScalarParameterValue(TearParameterName, Visual.TearAmount);
			}
		}
	}
	else
	{
		// Corpo provisório: mais alto com BodyScale, mais largo com Muscle. A base fica sempre no chão.
		const float Width = BodyBaseWidth * Visual.BodyScale * FMath::Lerp(SkinnyWidth, MuscularWidth, Visual.Muscle);
		const float Height = BodyBaseHeight * Visual.BodyScale;
		BodyMesh->SetRelativeScale3D(FVector(Width, Width, Height));

		const float BodyHalfHeight = 50.f * Height;
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -CapsuleHalfHeight + BodyHalfHeight));

		// Cabelo: no topo do corpo, cresce com HairLength.
		const float HairWidth = HairBaseWidth * Visual.BodyScale * (1.f + 0.2f * Visual.Muscle);
		const float HairHeight = HairBaseHeight * Visual.HairLength;
		HairMesh->SetRelativeScale3D(FVector(HairWidth, HairWidth, HairHeight));
		HairMesh->SetRelativeLocation(FVector(0.f, 0.f, -CapsuleHalfHeight + 2.f * BodyHalfHeight + 25.f * HairHeight));
	}

	if (HairMaterial)
	{
		HairMaterial->SetVectorParameterValue(TEXT("Color"), Visual.HairColor);
	}
}

void AJogo909011testCharacter::CreateDefaultInput()
{
	if (DefaultMappingContext)
	{
		return; // assets já configurados no editor
	}

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;

	LookAction = NewObject<UInputAction>(this, TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	JumpAction->ValueType = EInputActionValueType::Boolean;

	InteractAction = NewObject<UInputAction>(this, TEXT("IA_Interact"));
	InteractAction->ValueType = EInputActionValueType::Boolean;

	ChargeAction = NewObject<UInputAction>(this, TEXT("IA_Charge"));
	ChargeAction->ValueType = EInputActionValueType::Boolean;

	SacrificeAction = NewObject<UInputAction>(this, TEXT("IA_Sacrifice"));
	SacrificeAction->ValueType = EInputActionValueType::Boolean;

	DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// WASD -> Axis2D (X = direita, Y = frente)
	{
		FEnhancedActionKeyMapping& W = DefaultMappingContext->MapKey(MoveAction, EKeys::W);
		W.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));

		FEnhancedActionKeyMapping& S = DefaultMappingContext->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
		S.Modifiers.Add(NewObject<UInputModifierNegate>(this));

		DefaultMappingContext->MapKey(MoveAction, EKeys::D);

		FEnhancedActionKeyMapping& A = DefaultMappingContext->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	DefaultMappingContext->MapKey(LookAction, EKeys::Mouse2D);
	DefaultMappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	DefaultMappingContext->MapKey(InteractAction, EKeys::E);
	DefaultMappingContext->MapKey(ChargeAction, EKeys::F);

	// Teclas 1-4 para os poderes.
	{
		const FKey AbilityKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		AbilityActions.Reset();
		for (int32 i = 0; i < UE_ARRAY_COUNT(AbilityKeys); ++i)
		{
			UInputAction* Action = NewObject<UInputAction>(this, *FString::Printf(TEXT("IA_Ability%d"), i + 1));
			Action->ValueType = EInputActionValueType::Boolean;
			DefaultMappingContext->MapKey(Action, AbilityKeys[i]);
			AbilityActions.Add(Action);
		}
	}

	// G segurado por SacrificeHoldTime segundos ativa o Último Recurso (uma vez por aperto).
	{
		FEnhancedActionKeyMapping& G = DefaultMappingContext->MapKey(SacrificeAction, EKeys::G);
		UInputTriggerHold* Hold = NewObject<UInputTriggerHold>(this);
		Hold->HoldTimeThreshold = SacrificeHoldTime;
		Hold->bIsOneShot = true;
		G.Triggers.Add(Hold);
	}
}

void AJogo909011testCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateDefaultInput();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AJogo909011testCharacter::Move);
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AJogo909011testCharacter::Look);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AJogo909011testCharacter::Interact);
		Input->BindAction(ChargeAction, ETriggerEvent::Started, this, &AJogo909011testCharacter::StartCharging);
		Input->BindAction(ChargeAction, ETriggerEvent::Completed, this, &AJogo909011testCharacter::StopCharging);
		Input->BindAction(SacrificeAction, ETriggerEvent::Triggered, this, &AJogo909011testCharacter::Sacrifice);

		if (AbilityActions.Num() >= 4)
		{
			Input->BindAction(AbilityActions[0], ETriggerEvent::Started, this, &AJogo909011testCharacter::OnAbility1Pressed);
			Input->BindAction(AbilityActions[0], ETriggerEvent::Completed, this, &AJogo909011testCharacter::OnAbility1Released);
			Input->BindAction(AbilityActions[1], ETriggerEvent::Started, this, &AJogo909011testCharacter::OnAbility2Pressed);
			Input->BindAction(AbilityActions[1], ETriggerEvent::Completed, this, &AJogo909011testCharacter::OnAbility2Released);
			Input->BindAction(AbilityActions[2], ETriggerEvent::Started, this, &AJogo909011testCharacter::OnAbility3Pressed);
			Input->BindAction(AbilityActions[2], ETriggerEvent::Completed, this, &AJogo909011testCharacter::OnAbility3Released);
			Input->BindAction(AbilityActions[3], ETriggerEvent::Started, this, &AJogo909011testCharacter::OnAbility4Pressed);
			Input->BindAction(AbilityActions[3], ETriggerEvent::Completed, this, &AJogo909011testCharacter::OnAbility4Released);
		}
	}
	else
	{
		UE_LOG(LogJogo909011test, Error, TEXT("InputComponent não é UEnhancedInputComponent. Verifique Config/DefaultInput.ini."));
	}
}

void AJogo909011testCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Input.X);
}

void AJogo909011testCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(-Input.Y);
}

void AJogo909011testCharacter::Interact()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Traça a partir da câmera, compensando o comprimento do braço da câmera.
	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * (CameraBoom->TargetArmLength + InteractionDistance);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(Interact), false, this);
	FHitResult Hit;

	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->Implements<UInteractable>())
		{
			UE_LOG(LogJogo909011test, Log, TEXT("Interagindo com %s"), *HitActor->GetName());
			IInteractable::Execute_Interact(HitActor, this);
		}
	}
}

void AJogo909011testCharacter::StartCharging()
{
	if (IsBusy())
	{
		return;
	}
	PowerComponent->StartCharging();
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * 0.3f; // fica mais lento enquanto concentra energia
}

void AJogo909011testCharacter::StopCharging()
{
	PowerComponent->StopCharging();
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * PowerComponent->GetCurrentStage().SpeedMultiplier;
}

bool AJogo909011testCharacter::IsBusy() const
{
	if (FinisherState != EFinisherState::None)
	{
		return true;
	}
	for (const UAbility* Ability : Abilities)
	{
		if (Ability && Ability->IsActive())
		{
			return true;
		}
	}
	return false;
}

void AJogo909011testCharacter::ActivateAbility(int32 Index)
{
	if (Abilities.IsValidIndex(Index) && Abilities[Index])
	{
		Abilities[Index]->TryActivate();
	}
}

void AJogo909011testCharacter::ReleaseAbility(int32 Index)
{
	if (Abilities.IsValidIndex(Index) && Abilities[Index])
	{
		Abilities[Index]->Release();
	}
}

void AJogo909011testCharacter::CancelAllAbilities()
{
	for (UAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->Cancel();
		}
	}
}

AActor* AJogo909011testCharacter::FindGrabTarget() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FindGrabTarget), false, this);
	World->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
		FCollisionShape::MakeSphere(GrabRange), Params);

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Candidate == this)
		{
			continue;
		}

		// Qualquer ator com vida (e vivo) pode ser agarrado.
		const UHealthComponent* Health = Candidate->FindComponentByClass<UHealthComponent>();
		if (!Health || Health->IsDead())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}

	return Best;
}

void AJogo909011testCharacter::Sacrifice()
{
	if (HealthComponent->IsDead() || IsBusy())
	{
		return;
	}

	if (PowerComponent->GetCurrentStageIndex() > SacrificeMaxStage)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 2.f, FColor::Yellow,
				TEXT("Último Recurso só pode ser usado no estágio mais fraco."));
		}
		return;
	}

	AActor* Target = FindGrabTarget();
	if (!Target)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 2.f, FColor::Yellow, TEXT("Nenhum inimigo perto o bastante para agarrar."));
		}
		return;
	}

	// Agarra: o inimigo fica à frente do personagem, preso a ele.
	GrabbedActor = Target;
	if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(Target))
	{
		Dummy->SetMovementLocked(true);
	}
	Target->SetActorEnableCollision(false);
	Target->SetActorLocationAndRotation(GetActorLocation() + GetActorForwardVector() * 90.f, GetActorRotation());
	Target->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);

	// Assume o controle do movimento.
	PowerComponent->StopCharging();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	FinisherApexZ = GetActorLocation().Z + AscendHeight;
	FinisherState = EFinisherState::Ascending;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(7, 3.f, FColor::Orange, TEXT("ÚLTIMO RECURSO!"), true, FVector2D(2.5f, 2.5f));
	}
	UE_LOG(LogJogo909011test, Warning, TEXT("%s agarrou %s (Último Recurso)."), *GetName(), *Target->GetName());
}

void AJogo909011testCharacter::TickFinisher(float DeltaSeconds)
{
	switch (FinisherState)
	{
	case EFinisherState::Ascending:
	{
		FVector Location = GetActorLocation();
		Location.Z = FMath::Min(Location.Z + AscendSpeed * DeltaSeconds, FinisherApexZ);
		SetActorLocation(Location);

		if (Location.Z >= FinisherApexZ)
		{
			// No topo: vira de ponta-cabeça (o inimigo preso vira junto).
			SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 180.f));
			FinisherTimer = ApexPause;
			FinisherState = EFinisherState::Apex;
		}
		break;
	}
	case EFinisherState::Apex:
	{
		FinisherTimer -= DeltaSeconds;
		if (FinisherTimer <= 0.f)
		{
			FinisherTimer = 5.f; // limite de segurança caso não haja chão
			FinisherState = EFinisherState::Diving;
		}
		break;
	}
	case EFinisherState::Diving:
	{
		FHitResult Hit;
		SetActorLocation(GetActorLocation() - FVector(0.f, 0.f, DiveSpeed * DeltaSeconds), true, &Hit);

		FinisherTimer -= DeltaSeconds;
		if (Hit.bBlockingHit || FinisherTimer <= 0.f)
		{
			FinisherImpact();
		}
		break;
	}
	default:
		break;
	}
}

void AJogo909011testCharacter::FinisherImpact()
{
	FinisherState = EFinisherState::None;

	UWorld* World = GetWorld();
	const FVector Origin = GetActorLocation();
	AActor* Victim = GrabbedActor.Get();
	GrabbedActor = nullptr;

	TArray<AActor*> Ignore;
	Ignore.Add(this);

	if (Victim)
	{
		Victim->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Victim->SetActorEnableCollision(true);
		UGameplayStatics::ApplyDamage(Victim, 99999.f, GetController(), this, UDamageType::StaticClass());
		Ignore.Add(Victim);
	}

	// Onda de choque em quem estiver por perto.
	UGameplayStatics::ApplyRadialDamage(World, ImpactDamage, Origin, ImpactRadius,
		UDamageType::StaticClass(), Ignore, this, GetController(), true);

	DrawDebugSphere(World, Origin, ImpactRadius, 32, FColor::Orange, false, 1.5f, 0, 4.f);

	// Volta à posição normal e paga o preço: a própria vida.
	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	UGameplayStatics::ApplyDamage(this, HealthComponent->GetMaxHealth() * 10.f, GetController(), this, UDamageType::StaticClass());
}

void AJogo909011testCharacter::CancelFinisher()
{
	if (FinisherState == EFinisherState::None)
	{
		return;
	}

	FinisherState = EFinisherState::None;

	if (AActor* Victim = GrabbedActor.Get())
	{
		Victim->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Victim->SetActorEnableCollision(true);
		if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(Victim))
		{
			Dummy->SetMovementLocked(false);
		}
	}
	GrabbedActor = nullptr;

	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
}

void AJogo909011testCharacter::HandleStageChanged(int32 NewStageIndex, const FPowerStage& NewStage)
{
	TargetVisual = NewStage;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->JumpZVelocity = BaseJumpZVelocity * NewStage.JumpMultiplier;
	if (!PowerComponent->IsCharging())
	{
		Movement->MaxWalkSpeed = BaseWalkSpeed * NewStage.SpeedMultiplier;
	}

	UE_LOG(LogJogo909011test, Log, TEXT("Novo estágio %d: %s"), NewStageIndex, *NewStage.DisplayName.ToString());

	if (GEngine && NewStageIndex > 0)
	{
		GEngine->AddOnScreenDebugMessage(5, 3.f, NewStage.HairColor.ToFColor(true),
			FString::Printf(TEXT("EVOLUIU! Estágio: %s"), *NewStage.DisplayName.ToString()), true, FVector2D(2.f, 2.f));
	}
}

void AJogo909011testCharacter::HandleXPChanged(float CurrentXP, float NextStageXP)
{
	if (!GEngine)
	{
		return;
	}

	const FString StageName = PowerComponent->GetCurrentStage().DisplayName.ToString();
	const FString Progress = NextStageXP > 0.f
		? FString::Printf(TEXT("%.0f / %.0f"), CurrentXP, NextStageXP)
		: FString::Printf(TEXT("%.0f (MÁXIMO)"), CurrentXP);

	GEngine->AddOnScreenDebugMessage(4, 10.f, FColor::Cyan,
		FString::Printf(TEXT("Poder: %s  |  XP: %s  (F: carregar | 1-4: poderes | G: Último Recurso)"), *StageName, *Progress));
}

void AJogo909011testCharacter::HandleHealthChanged(float NewHealth, float Delta)
{
	if (GEngine)
	{
		const FColor Color = NewHealth > 30.f ? FColor::Green : FColor::Red;
		GEngine->AddOnScreenDebugMessage(1, 10.f, Color,
			FString::Printf(TEXT("Vida: %.0f / %.0f"), NewHealth, HealthComponent->GetMaxHealth()));
	}
}

void AJogo909011testCharacter::HandleDeath()
{
	UE_LOG(LogJogo909011test, Warning, TEXT("%s morreu."), *GetName());

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(2, RespawnDelay, FColor::Red, TEXT("Você morreu! Renascendo..."));
	}

	PowerComponent->StopCharging();
	CancelFinisher();
	CancelAllAbilities();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	GetCharacterMovement()->DisableMovement();

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &AJogo909011testCharacter::Respawn, RespawnDelay, false);
}

void AJogo909011testCharacter::Respawn()
{
	TeleportTo(SpawnTransform.GetLocation(), SpawnTransform.Rotator());
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	HealthComponent->ResetHealth();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		EnableInput(PC);
	}
}
