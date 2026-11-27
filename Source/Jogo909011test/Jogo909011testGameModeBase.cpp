#include "Jogo909011testGameModeBase.h"
#include "Jogo909011test.h"
#include "Jogo909011testCharacter.h"
#include "UObject/ConstructorHelpers.h"

AJogo909011testGameModeBase::AJogo909011testGameModeBase()
{
	DefaultPawnClass = AJogo909011testCharacter::StaticClass();

	// Se existir um Blueprint do herói (com modelo e animações), usa ele.
	static ConstructorHelpers::FClassFinder<APawn> HeroBP(TEXT("/Game/BP_Heroi"));
	if (HeroBP.Succeeded())
	{
		DefaultPawnClass = HeroBP.Class;
	}
}

void AJogo909011testGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogJogo909011test, Log, TEXT("Jogo909011test iniciado! Pawn: %s"), *GetNameSafe(DefaultPawnClass));
}
