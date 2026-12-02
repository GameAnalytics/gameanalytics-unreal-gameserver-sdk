#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameAnalyticsServer.h"
#include "GAServerSampleSubsystem.generated.h"

class APlayerController;

/**
 * Owns the GameAnalytics server instance for the lifetime of the game instance and
 * shows the usage a dedicated server needs:
 *
 *  - initialize once with the keys from DefaultGame.ini (players stored by earlier runs are restored)
 *  - register a player and start its session when it logs in, end it when it logs out
 *  - send player events and server events
 *  - read per-player remote configs
 *
 * Everything is also reachable through "ga.server.*" console commands so the API can be
 * exercised from the editor's console without a real multiplayer setup.
 */
UCLASS()
class UGAServerSampleSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** stable id used as the GameAnalytics user id for a connected player */
	static FString UserIdFor(const APlayerController* Player);

	// --- player lifecycle, called by the game mode ---

	/**
	 * Registers the player when unknown, fills in what we know about them and starts a session.
	 * Platform and OsVersion follow the GameAnalytics conventions ("windows" / "windows 11",
	 * "mac" / "mac 15.1", ...); events with other values are rejected by the backend.
	 */
	void OnPlayerLoggedIn(const FString& UserId, const FString& PlayerName, const FString& Platform, const FString& OsVersion);

	/** ends the player's session */
	void OnPlayerLoggedOut(const FString& UserId);

	// --- gameplay hooks ---

	void OnMatchStarted(const FString& MapName);
	void OnMatchEnded(const FString& MapName, int32 DurationSeconds);
	void OnPlayerScored(const FString& UserId, int32 Points);
	void OnPlayerBoughtItem(const FString& UserId, const FString& ItemType, const FString& ItemId, int32 PriceCents);

	UGameAnalyticsServer* Server() const { return GAServer; }

private:
	/** callbacks fired by the SDK on its own thread when players join and leave */
	struct FCallbacks : public gameanalytics::PlayerCallbacks
	{
		virtual void onNewPlayer(gameanalytics::Player& Player) override;
		virtual void onPlayerJoin(gameanalytics::Player& Player) override;
		virtual void onPlayerExit(gameanalytics::Player& Player) override;
	};

	UPROPERTY()
	TObjectPtr<UGameAnalyticsServer> GAServer = nullptr;

	std::shared_ptr<FCallbacks> Callbacks;
};
