#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Jogo909011testGameModeBase.generated.h"

UCLASS()
class JOGO909011TEST_API AJogo909011testGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AJogo909011testGameModeBase();

protected:
	virtual void BeginPlay() override;
};
