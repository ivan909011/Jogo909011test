#include "Jogo909011testGameModeBase.h"
#include "Jogo909011test.h"
#include "Jogo909011testCharacter.h"

AJogo909011testGameModeBase::AJogo909011testGameModeBase()
{
	DefaultPawnClass = AJogo909011testCharacter::StaticClass();
}

void AJogo909011testGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogJogo909011test, Log, TEXT("Jogo909011test iniciado!"));
}
