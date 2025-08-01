#pragma once

#if PLATFORM_MAC || PLATFORM_WINDOWS || PLATFORM_LINUX
    #define GAMEANALYTICS_EXPERIMENTAL_SERVER
#else
    #error unsupported platform
#endif

#include "GameAnalytics.h"
#include "GameAnalytics/Server/GAServer.h"
#include "GameAnalyticsServer.generated.h"


UCLASS(BlueprintType)
class GAMEANALYTICS_API UGameAnalyticsServer : public UGameAnalytics
{
    GENERATED_UCLASS_BODY()

    TUniquePtr<gameanalytics::GameAnalyticsServer> _gaServer;

    public:
    
    #pragma region player_functions

    gameanalytics::Player& getPlayer(FString const& userId);
    void    setPlayerCallbacks(std::shared_ptr<gameanalytics::PlayerCallbacks> callbacks);
    bool    addPlayer(gameanalytics::Player&& playerData);
    void    startPlayerSession(FString const& userId);
    void    endPlayerSession(FString const& userId);
    void    addPlayerDesignEvent(gameanalytics::Player& player, FString const& eventId, double value = 0.0, FGACustomFields const& customFields = {});
    void    addPlayerBusinessEvent(gameanalytics::Player& player, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const& customFields = {});
    void    addPlayerResourceEvent(gameanalytics::Player& player, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const& customFields = {});
    void    addPlayerErrorEvent(gameanalytics::Player& player, EGAErrorSeverity severity, FString const& message, FGACustomFields const& customFields = {});
    void    addPlayerProgressionEvent(gameanalytics::Player& player, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const& customFields = {});

    TSharedPtr<FJsonObject> serializePlayer(gameanalytics::Player const& player);
    gameanalytics::Player   deserializePlayer(TSharedPtr<FJsonObject> const& data);

    #pragma endregion

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool InitializeServer(FString const& gameKey, FString const& secretKey, FString const& serverId, FString const& build, FString const& extServerId = TEXT(""));
    
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool AddPlayer(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool RemovePlayer(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    bool IsExistingPlayer(FString const& userId) const;

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void StartPlayerSession(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void EndPlayerSession(FString const& userId);

    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerDesignEvent(FString const& eventId, double value = 0.0, FGACustomFields const customFields = FGACustomFields());
    
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerBusinessEvent(FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields = FGACustomFields());
    
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerResourceEvent(EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields = FGACustomFields());
    
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerErrorEvent(EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields = FGACustomFields());
    
    UFUNCTION(BlueprintCallable, Category = "GameAnalyticsServer")
    void AddServerProgressionEvent(EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, FGACustomFields const customFields = FGACustomFields());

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
