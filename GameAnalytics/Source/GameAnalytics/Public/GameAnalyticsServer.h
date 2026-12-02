#pragma once

#if PLATFORM_MAC || PLATFORM_WINDOWS || PLATFORM_LINUX
    #define GAMEANALYTICS_EXPERIMENTAL_SERVER
#else
    #error unsupported platform
#endif

#include "GameAnalytics.h"

PRAGMA_PUSH_PLATFORM_DEFAULT_PACKING
#include "GameAnalytics/Server/GAServer.h"
PRAGMA_POP_PLATFORM_DEFAULT_PACKING

#include "GameAnalyticsServer.generated.h"

/**
 * Server authoritative GameAnalytics instance.
 *
 * Players are kept in the SDK's sqlite database and restored by InitializeServer, so
 * a player only has to be registered once. Sessions and progression updates are saved
 * automatically; call SavePlayer after changing a player's fields directly.
 *
 * Native callers get players as gameanalytics::PlayerPtr (a shared pointer). The object
 * outlives removal and eviction; Player::isRemoved() tells a holder it is gone.
 */
UCLASS(BlueprintType)
class GAMEANALYTICS_API UGameAnalyticsServer : public UGameAnalytics
{
    GENERATED_UCLASS_BODY()

    TUniquePtr<gameanalytics::GameAnalyticsServer> _gaServer;

    // configuration requested before InitializeServer, applied when the server is created
    std::shared_ptr<gameanalytics::PlayerCallbacks> _pendingCallbacks;
    int   _numPlayersHint   = -1;
    int   _maxInactiveDays  = 0;
    int64 _maxStoredPlayers = 0;
    bool  _hasRetention     = false;

    gameanalytics::PlayerPtr resolvePlayer(FString const& userId, const char* context) const;

public:

    #pragma region player_functions

    // returns the registered player or nullptr; never throws
    gameanalytics::PlayerPtr getPlayer(FString const& userId) const;
    gameanalytics::PlayerPtr findPlayer(FString const& userId) const;

    // callbacks fire on the GameAnalytics thread; may be set before InitializeServer
    void    setPlayerCallbacks(std::shared_ptr<gameanalytics::PlayerCallbacks> callbacks);

    // number of players to reserve room for in memory; only honored before InitializeServer
    void    setNumPlayersHint(int numPlayers);

    bool    addPlayer(gameanalytics::Player&& playerData);
    bool    removePlayer(FString const& userId, bool bEndSession = false);
    bool    savePlayer(FString const& userId);
    void    saveAllPlayers();
    void    startPlayerSession(FString const& userId);
    void    endPlayerSession(FString const& userId);

    void    addPlayerDesignEvent(gameanalytics::PlayerPtr const& player, FString const& eventId, double value = 0.0, FGACustomFields const& customFields = {});
    void    addPlayerBusinessEvent(gameanalytics::PlayerPtr const& player, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const& customFields = {});
    void    addPlayerResourceEvent(gameanalytics::PlayerPtr const& player, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const& customFields = {});
    void    addPlayerErrorEvent(gameanalytics::PlayerPtr const& player, EGAErrorSeverity severity, FString const& message, FGACustomFields const& customFields = {});
    void    addPlayerProgressionEvent(gameanalytics::PlayerPtr const& player, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const& customFields = {});

    TSharedPtr<FJsonObject> serializePlayer(gameanalytics::Player const& player);
    gameanalytics::Player   deserializePlayer(TSharedPtr<FJsonObject> const& data);

    // the value of a per-player remote config when it is valid json, nullptr otherwise
    TSharedPtr<FJsonValue> getPlayerRemoteConfigsValueAsJSON(FString const& userId, FString const& key) const;

    #pragma endregion

    /** Creates the server instance, initializes the SDK and restores the stored players. */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool InitializeServer(FString const& gameKey, FString const& secretKey, FString const& serverId, FString const& build, FString const& extServerId = TEXT(""));

    /**
     * Retention for stored players (0 = unlimited). Players without a running session are
     * evicted when last seen more than MaxInactiveDays ago, or when more than
     * MaxStoredPlayers are registered (least recently seen first).
     * Call before InitializeServer so the stored table is trimmed before it is loaded.
     */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void SetPlayerRetention(int MaxInactiveDays, int64 MaxStoredPlayers);

    /** Evicts players without a running session last seen more than Days ago; returns how many were removed. */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    int64 EvictPlayersInactiveSince(int Days);

    /** Registers a player; returns false when the id is already in use or the server is not initialized. */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool AddPlayer(FString const& userId, FString const& extUserId = TEXT(""));

    /**
     * Removes a player from the server and the store. A player with a running session is
     * refused unless bEndSession is set, in which case the session is ended first.
     */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool RemovePlayer(FString const& userId, bool bEndSession = false);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool IsExistingPlayer(FString const& userId) const;

    /** true while the player has a running session */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool IsPlayerActive(FString const& userId) const;

    /** number of players registered on this server (in memory) */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    int64 GetPlayerCount() const;

    /** Writes the player to the store; call after changing its fields directly. */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool SavePlayer(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void SaveAllPlayers();

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void StartPlayerSession(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void EndPlayerSession(FString const& userId);

    #pragma region player_data

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    void SetPlayerCountryCode(FString const& userId, FString const& countryCode);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    void SetPlayerPlatform(FString const& userId, FString const& platform, FString const& osVersion);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    void SetPlayerDevice(FString const& userId, FString const& device, FString const& manufacturer);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    void SetPlayerHardware(FString const& userId, FString const& cpuModel, FString const& gpuModel);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    void SetPlayerConnectionType(FString const& userId, FString const& connectionType);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    bool SetPlayerCustomDimension01(FString const& userId, FString const& dimension);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    bool SetPlayerCustomDimension02(FString const& userId, FString const& dimension);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    bool SetPlayerCustomDimension03(FString const& userId, FString const& dimension);

    /** Merges the given fields into the player's custom fields (sent with every event of the player). */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    bool SetPlayerCustomFields(FString const& userId, FGACustomFields const& customFields);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    int GetPlayerSessionCount(FString const& userId) const;

    /** total playtime in seconds, excluding the running session */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    int64 GetPlayerTotalPlaytime(FString const& userId) const;

    /** unix time (seconds) the player last started or ended a session */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|Player")
    int64 GetPlayerLastSeen(FString const& userId) const;

    #pragma endregion

    #pragma region player_remote_configs

    /** true once the player's init call completed (or cached configs were restored) */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    bool IsPlayerRemoteConfigsReady(FString const& userId) const;

    /** json array of {"key", "value"} objects for the configs active right now */
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    FString GetPlayerRemoteConfigsContentAsString(FString const& userId) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    FString GetPlayerRemoteConfigsValueAsString(FString const& userId, FString const& key, FString const& defaultValue = TEXT("")) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    int64 GetPlayerRemoteConfigsValueAsInt(FString const& userId, FString const& key, int64 defaultValue = 0) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    bool GetPlayerRemoteConfigsValueAsBool(FString const& userId, FString const& key, bool defaultValue = false) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    float GetPlayerRemoteConfigsValueAsFloat(FString const& userId, FString const& key, float defaultValue = 0.0f) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    FString GetPlayerABTestingId(FString const& userId) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer|RemoteConfigs")
    FString GetPlayerABTestingVariantId(FString const& userId) const;

    #pragma endregion

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerDesignEvent(FString const& eventId, double value = 0.0, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerBusinessEvent(FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerResourceEvent(EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerErrorEvent(EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerProgressionEvent(EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score = 0, bool sendScore = false, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddPlayerDesignEvent(FString const& userId, FString const& eventId, double value = 0.0, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddPlayerBusinessEvent(FString const& userId, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddPlayerResourceEvent(FString const& userId, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddPlayerErrorEvent(FString const& userId, EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields = FGACustomFields());

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddPlayerProgressionEvent(FString const& userId, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const customFields = FGACustomFields());
};
