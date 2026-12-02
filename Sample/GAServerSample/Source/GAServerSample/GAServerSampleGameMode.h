#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GAServerSampleGameMode.generated.h"

/**
 * Forwards the player lifecycle to the analytics subsystem: a player's GameAnalytics
 * session runs from PostLogin to Logout, and the match is reported as a server
 * progression event.
 */
UCLASS()
class AGAServerSampleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	double MatchStartSeconds = 0.0;
};
