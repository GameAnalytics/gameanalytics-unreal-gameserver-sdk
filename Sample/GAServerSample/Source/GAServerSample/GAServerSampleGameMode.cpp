#include "GAServerSampleGameMode.h"

#include "GAServerSampleSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
	UGAServerSampleSubsystem* Analytics(const UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UGAServerSampleSubsystem>() : nullptr;
	}
}

void AGAServerSampleGameMode::StartPlay()
{
	Super::StartPlay();

	MatchStartSeconds = FPlatformTime::Seconds();
	if (UGAServerSampleSubsystem* GA = Analytics(GetWorld()))
	{
		GA->OnMatchStarted(GetWorld()->GetMapName());
	}
}

void AGAServerSampleGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (UGAServerSampleSubsystem* GA = Analytics(GetWorld()))
	{
		const FString UserId = UGAServerSampleSubsystem::UserIdFor(NewPlayer);
		const FString Name   = NewPlayer->PlayerState ? NewPlayer->PlayerState->GetPlayerName() : UserId;

		// platform and os version would normally come from the client's login payload
		GA->OnPlayerLoggedIn(UserId, Name, TEXT("windows"), TEXT("windows 11"));
	}
}

void AGAServerSampleGameMode::Logout(AController* Exiting)
{
	if (UGAServerSampleSubsystem* GA = Analytics(GetWorld()))
	{
		GA->OnPlayerLoggedOut(UGAServerSampleSubsystem::UserIdFor(Cast<APlayerController>(Exiting)));
	}

	Super::Logout(Exiting);
}

void AGAServerSampleGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGAServerSampleSubsystem* GA = Analytics(GetWorld()))
	{
		GA->OnMatchEnded(GetWorld()->GetMapName(), static_cast<int32>(FPlatformTime::Seconds() - MatchStartSeconds));
	}

	Super::EndPlay(EndPlayReason);
}
