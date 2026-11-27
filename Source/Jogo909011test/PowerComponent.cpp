#include "PowerComponent.h"

#define LOCTEXT_NAMESPACE "PowerComponent"

namespace
{
	FPowerStage MakeStage(const FText& Name, float XP, float Scale, float Muscle, const FLinearColor& Hair,
		float HairLength, float Speed, float Jump, float Tear)
	{
		FPowerStage Stage;
		Stage.DisplayName = Name;
		Stage.RequiredXP = XP;
		Stage.BodyScale = Scale;
		Stage.Muscle = Muscle;
		Stage.HairColor = Hair;
		Stage.HairLength = HairLength;
		Stage.SpeedMultiplier = Speed;
		Stage.JumpMultiplier = Jump;
		Stage.TearAmount = Tear;
		return Stage;
	}
}

UPowerComponent::UPowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // só tica enquanto carrega

	// Estágios padrão (originais): a altura fica fixa, a musculatura cresce e o terno vai rasgando.
	Stages = {
		MakeStage(LOCTEXT("Stage0", "Comum"),     0.f,    1.f, 0.00f, FLinearColor(0.25f, 0.15f, 0.08f), 1.0f, 1.00f, 1.00f, 0.00f),
		MakeStage(LOCTEXT("Stage1", "Desperto"),  100.f,  1.f, 0.25f, FLinearColor(0.72f, 0.36f, 0.12f), 1.3f, 1.15f, 1.10f, 0.20f),
		MakeStage(LOCTEXT("Stage2", "Ascendido"), 300.f,  1.f, 0.50f, FLinearColor(0.70f, 0.05f, 0.10f), 1.7f, 1.30f, 1.25f, 0.45f),
		MakeStage(LOCTEXT("Stage3", "Titã"),      700.f,  1.f, 0.80f, FLinearColor(0.45f, 0.15f, 0.90f), 2.2f, 1.50f, 1.40f, 0.70f),
		MakeStage(LOCTEXT("Stage4", "Lendário"),  1500.f, 1.f, 1.00f, FLinearColor(0.10f, 0.85f, 0.55f), 2.8f, 1.75f, 1.60f, 1.00f),
	};
}

void UPowerComponent::BeginPlay()
{
	Super::BeginPlay();

	Stages.Sort([](const FPowerStage& A, const FPowerStage& B) { return A.RequiredXP < B.RequiredXP; });
	CurrentStageIndex = 0;

	if (Stages.Num() > 0)
	{
		OnStageChanged.Broadcast(CurrentStageIndex, Stages[CurrentStageIndex]);
	}
	OnXPChanged.Broadcast(CurrentXP, GetNextStageXP());
}

void UPowerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsCharging)
	{
		AddXP(ChargeXPPerSecond * DeltaTime);
	}
}

void UPowerComponent::AddXP(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	CurrentXP += Amount;
	OnXPChanged.Broadcast(CurrentXP, GetNextStageXP());
	UpdateStage();
}

void UPowerComponent::UpdateStage()
{
	int32 NewIndex = CurrentStageIndex;
	while (Stages.IsValidIndex(NewIndex + 1) && CurrentXP >= Stages[NewIndex + 1].RequiredXP)
	{
		++NewIndex;
	}

	if (NewIndex != CurrentStageIndex)
	{
		CurrentStageIndex = NewIndex;
		OnStageChanged.Broadcast(CurrentStageIndex, Stages[CurrentStageIndex]);
	}
}

void UPowerComponent::StartCharging()
{
	bIsCharging = true;
	SetComponentTickEnabled(true);
}

void UPowerComponent::StopCharging()
{
	bIsCharging = false;
	SetComponentTickEnabled(false);
}

const FPowerStage& UPowerComponent::GetCurrentStage() const
{
	static const FPowerStage Empty;
	return Stages.IsValidIndex(CurrentStageIndex) ? Stages[CurrentStageIndex] : Empty;
}

float UPowerComponent::GetNextStageXP() const
{
	return Stages.IsValidIndex(CurrentStageIndex + 1) ? Stages[CurrentStageIndex + 1].RequiredXP : -1.f;
}

#undef LOCTEXT_NAMESPACE
