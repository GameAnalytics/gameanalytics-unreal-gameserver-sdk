#include "GameAnalyticsServer.h"

#ifdef GAMEANALYTICS_EXPERIMENTAL_SERVER

#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

extern std::string  ToStdString(const FString& str);
extern FString      ToFString(std::string const& str);

#define GA_WARN_NOT_INIT() UE_LOG(LogGameAnalytics, Warning, TEXT("GameAnalytics Server SDK has not been initialized. UGameAnalyticsServer::InitializeServer must be called first!"))

namespace
{
    gameanalytics::CustomFields ConvertFields(FGACustomFields const& f)
    {
        gameanalytics::CustomFields fields;

        for(auto& val : f.Values)
        {
            switch(val.ValueType)
            {
                case EGAValueType::value_number:
                    fields.setFloat(ToStdString(val.Key), val.ValueNumber);
                    break;

                case EGAValueType::value_bool:
                    fields.setBool(ToStdString(val.Key), val.ValueBool);
                    break;

                case EGAValueType::value_string:
                default:
                    fields.setString(ToStdString(val.Key), ToStdString(val.ValueString));
                    break;
            }
        }

        return fields;
    }
}

UGameAnalyticsServer::UGameAnalyticsServer(const FObjectInitializer& ObjectInitializer) :
    Super(ObjectInitializer)
{
}

bool UGameAnalyticsServer::InitializeServer(FString const& gameKey, FString const& secretKey, FString const& serverId, FString const& build, FString const& extServerId)
{
    if(_gaServer)
    {
        UE_LOG(LogGameAnalytics, Display, TEXT("GameAnalytics Server SDK has been already initialized!"));
        return false;
    }

    _gaServer.Reset(new gameanalytics::GameAnalyticsServer(ToStdString(serverId), ToStdString(extServerId), ToStdString(build), _numPlayersHint));

    if(_pendingCallbacks)
    {
        _gaServer->setPlayerCallbacks(_pendingCallbacks);
        _pendingCallbacks.reset();
    }

    if(_hasRetention)
    {
        _gaServer->setPlayerRetention(_maxInactiveDays, static_cast<size_t>(_maxStoredPlayers));
    }

    ConfigureEngineVersions();

    // goes through the server instance (not UGameAnalytics::Initialize) so the stored
    // players are restored once the sqlite store is open
    _gaServer->initialize(ToStdString(gameKey), ToStdString(secretKey));
    return true;
}

gameanalytics::PlayerPtr UGameAnalyticsServer::resolvePlayer(FString const& userId, const char* context) const
{
    if(!_gaServer)
    {
        GA_WARN_NOT_INIT();
        return nullptr;
    }

    gameanalytics::PlayerPtr player = _gaServer->findPlayer(ToStdString(userId));
    if(!player)
    {
        UE_LOG(LogGameAnalytics, Warning, TEXT("%hs: unknown player id: %s"), context, *userId);
    }

    return player;
}

#pragma region player_functions

gameanalytics::PlayerPtr UGameAnalyticsServer::getPlayer(FString const& userId) const
{
    return resolvePlayer(userId, "getPlayer");
}

gameanalytics::PlayerPtr UGameAnalyticsServer::findPlayer(FString const& userId) const
{
    if(!_gaServer)
    {
        GA_WARN_NOT_INIT();
        return nullptr;
    }

    return _gaServer->findPlayer(ToStdString(userId));
}

void UGameAnalyticsServer::setPlayerCallbacks(std::shared_ptr<gameanalytics::PlayerCallbacks> callbacks)
{
    if(_gaServer)
    {
        _gaServer->setPlayerCallbacks(std::move(callbacks));
    }
    else
    {
        _pendingCallbacks = std::move(callbacks);
    }
}

void UGameAnalyticsServer::setNumPlayersHint(int numPlayers)
{
    if(_gaServer)
    {
        UE_LOG(LogGameAnalytics, Warning, TEXT("setNumPlayersHint must be called before InitializeServer"));
        return;
    }

    _numPlayersHint = numPlayers;
}

bool UGameAnalyticsServer::addPlayer(gameanalytics::Player&& playerData)
{
    if(_gaServer)
    {
        return _gaServer->addPlayer(std::move(playerData));
    }

    GA_WARN_NOT_INIT();
    return false;
}

bool UGameAnalyticsServer::removePlayer(FString const& userId, bool bEndSession)
{
    return RemovePlayer(userId, bEndSession);
}

bool UGameAnalyticsServer::savePlayer(FString const& userId)
{
    return SavePlayer(userId);
}

void UGameAnalyticsServer::saveAllPlayers()
{
    SaveAllPlayers();
}

void UGameAnalyticsServer::startPlayerSession(FString const& userId)
{
    StartPlayerSession(userId);
}

void UGameAnalyticsServer::endPlayerSession(FString const& userId)
{
    EndPlayerSession(userId);
}

TSharedPtr<FJsonObject> UGameAnalyticsServer::serializePlayer(gameanalytics::Player const& player)
{
    const FString data = ToFString(player.serialize());

    TSharedRef<TJsonReader<>> reader = TJsonReaderFactory<>::Create(data);
    TSharedPtr<FJsonObject> json = MakeShareable(new FJsonObject());

    if(FJsonSerializer::Deserialize(reader, json))
    {
        return json;
    }

    return nullptr;
}

gameanalytics::Player UGameAnalyticsServer::deserializePlayer(TSharedPtr<FJsonObject> const& data)
{
    if(data)
    {
        FString string;
        TSharedRef<TJsonWriter<>> writer = TJsonWriterFactory<>::Create(&string);

        if(FJsonSerializer::Serialize(data.ToSharedRef(), writer))
        {
            gameanalytics::Player player;
            player.deserialize(ToStdString(string));
            return player;
        }
    }

    return {};
}

TSharedPtr<FJsonValue> UGameAnalyticsServer::getPlayerRemoteConfigsValueAsJSON(FString const& userId, FString const& key) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "getPlayerRemoteConfigsValueAsJSON");
    if(!player)
    {
        return nullptr;
    }

    const FString JsonString = ToFString(player->getRemoteConfigsValueAsJson(ToStdString(key)));
    if(JsonString.IsEmpty())
    {
        return nullptr;
    }

    TSharedPtr<FJsonValue> Value;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
    if(FJsonSerializer::Deserialize(Reader, Value))
    {
        return Value;
    }

    return nullptr;
}

void UGameAnalyticsServer::addPlayerDesignEvent(gameanalytics::PlayerPtr const& player, FString const& eventId, double value, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerDesignEvent(player, ToStdString(eventId), value, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerBusinessEvent(gameanalytics::PlayerPtr const& player, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerBusinessEvent(player, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ToStdString(cartType), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerResourceEvent(gameanalytics::PlayerPtr const& player, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerResourceEvent(player, (gameanalytics::EGAResourceFlowType)flowType, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerErrorEvent(gameanalytics::PlayerPtr const& player, EGAErrorSeverity severity, FString const& message, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerErrorEvent(player, (gameanalytics::EGAErrorSeverity)severity, ToStdString(message), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerProgressionEvent(gameanalytics::PlayerPtr const& player, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerProgressionEvent(player, (gameanalytics::EGAProgressionStatus)progressionStatus, ToStdString(progression01), ToStdString(progression02), ToStdString(progression03), score, sendScore, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

#pragma endregion

#pragma region blueprint_player_management

void UGameAnalyticsServer::SetPlayerRetention(int MaxInactiveDays, int64 MaxStoredPlayers)
{
    _maxInactiveDays  = MaxInactiveDays;
    _maxStoredPlayers = FMath::Max<int64>(0, MaxStoredPlayers);
    _hasRetention     = true;

    if(_gaServer)
    {
        _gaServer->setPlayerRetention(_maxInactiveDays, static_cast<size_t>(_maxStoredPlayers));
    }
}

int64 UGameAnalyticsServer::EvictPlayersInactiveSince(int Days)
{
    if(_gaServer)
    {
        return static_cast<int64>(_gaServer->evictPlayersInactiveSince(Days));
    }

    GA_WARN_NOT_INIT();
    return 0;
}

bool UGameAnalyticsServer::AddPlayer(FString const& userId, FString const& extUserId)
{
    if(_gaServer)
    {
        return _gaServer->addPlayer(gameanalytics::Player(ToStdString(userId), ToStdString(extUserId)));
    }

    GA_WARN_NOT_INIT();
    return false;
}

bool UGameAnalyticsServer::RemovePlayer(FString const& userId, bool bEndSession)
{
    if(_gaServer)
    {
        return _gaServer->removePlayer(ToStdString(userId), bEndSession);
    }

    GA_WARN_NOT_INIT();
    return false;
}

bool UGameAnalyticsServer::IsExistingPlayer(FString const& userId) const
{
    if(_gaServer)
    {
        return _gaServer->isExistingPlayer(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
    return false;
}

bool UGameAnalyticsServer::IsPlayerActive(FString const& userId) const
{
    if(!_gaServer)
    {
        GA_WARN_NOT_INIT();
        return false;
    }

    gameanalytics::PlayerPtr player = _gaServer->findPlayer(ToStdString(userId));
    return player && player->isActive();
}

int64 UGameAnalyticsServer::GetPlayerCount() const
{
    if(_gaServer)
    {
        return static_cast<int64>(_gaServer->getPlayerCount());
    }

    GA_WARN_NOT_INIT();
    return 0;
}

bool UGameAnalyticsServer::SavePlayer(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->savePlayer(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
    return false;
}

void UGameAnalyticsServer::SaveAllPlayers()
{
    if(_gaServer)
    {
        return _gaServer->saveAllPlayers();
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::StartPlayerSession(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->startPlayerSession(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::EndPlayerSession(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->endPlayerSession(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
}

#pragma endregion

#pragma region blueprint_player_data

void UGameAnalyticsServer::SetPlayerCountryCode(FString const& userId, FString const& countryCode)
{
    if(gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerCountryCode"))
    {
        player->countryCode = ToStdString(countryCode);
        _gaServer->savePlayer(player->getUserId());
    }
}

void UGameAnalyticsServer::SetPlayerPlatform(FString const& userId, FString const& platform, FString const& osVersion)
{
    if(gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerPlatform"))
    {
        player->platform  = ToStdString(platform);
        player->osVersion = ToStdString(osVersion);
        _gaServer->savePlayer(player->getUserId());
    }
}

void UGameAnalyticsServer::SetPlayerDevice(FString const& userId, FString const& device, FString const& manufacturer)
{
    if(gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerDevice"))
    {
        player->device       = ToStdString(device);
        player->manufacturer = ToStdString(manufacturer);
        _gaServer->savePlayer(player->getUserId());
    }
}

void UGameAnalyticsServer::SetPlayerHardware(FString const& userId, FString const& cpuModel, FString const& gpuModel)
{
    if(gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerHardware"))
    {
        player->cpuModel = ToStdString(cpuModel);
        player->gpuModel = ToStdString(gpuModel);
        _gaServer->savePlayer(player->getUserId());
    }
}

void UGameAnalyticsServer::SetPlayerConnectionType(FString const& userId, FString const& connectionType)
{
    if(gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerConnectionType"))
    {
        player->connectionType = ToStdString(connectionType);
        _gaServer->savePlayer(player->getUserId());
    }
}

bool UGameAnalyticsServer::SetPlayerCustomDimension01(FString const& userId, FString const& dimension)
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerCustomDimension01");
    if(player && player->setCustomDimension1(ToStdString(dimension)))
    {
        _gaServer->savePlayer(player->getUserId());
        return true;
    }

    return false;
}

bool UGameAnalyticsServer::SetPlayerCustomDimension02(FString const& userId, FString const& dimension)
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerCustomDimension02");
    if(player && player->setCustomDimension2(ToStdString(dimension)))
    {
        _gaServer->savePlayer(player->getUserId());
        return true;
    }

    return false;
}

bool UGameAnalyticsServer::SetPlayerCustomDimension03(FString const& userId, FString const& dimension)
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerCustomDimension03");
    if(player && player->setCustomDimension3(ToStdString(dimension)))
    {
        _gaServer->savePlayer(player->getUserId());
        return true;
    }

    return false;
}

bool UGameAnalyticsServer::SetPlayerCustomFields(FString const& userId, FGACustomFields const& customFields)
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "SetPlayerCustomFields");
    if(player && player->customFields.merge(ConvertFields(customFields)))
    {
        _gaServer->savePlayer(player->getUserId());
        return true;
    }

    return false;
}

int UGameAnalyticsServer::GetPlayerSessionCount(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerSessionCount");
    return player ? player->getSessionCount() : 0;
}

int64 UGameAnalyticsServer::GetPlayerTotalPlaytime(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerTotalPlaytime");
    return player ? static_cast<int64>(player->totalPlaytime()) : 0;
}

int64 UGameAnalyticsServer::GetPlayerLastSeen(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerLastSeen");
    return player ? static_cast<int64>(player->getLastSeen()) : 0;
}

#pragma endregion

#pragma region blueprint_player_remote_configs

bool UGameAnalyticsServer::IsPlayerRemoteConfigsReady(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "IsPlayerRemoteConfigsReady");
    return player && player->isRemoteConfigsReady();
}

FString UGameAnalyticsServer::GetPlayerRemoteConfigsContentAsString(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerRemoteConfigsContentAsString");
    return player ? ToFString(player->getRemoteConfigs()) : TEXT("[]");
}

FString UGameAnalyticsServer::GetPlayerRemoteConfigsValueAsString(FString const& userId, FString const& key, FString const& defaultValue) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerRemoteConfigsValueAsString");
    return player ? ToFString(player->getRemoteConfigsValueAsString(ToStdString(key), ToStdString(defaultValue))) : defaultValue;
}

int64 UGameAnalyticsServer::GetPlayerRemoteConfigsValueAsInt(FString const& userId, FString const& key, int64 defaultValue) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerRemoteConfigsValueAsInt");
    return player ? static_cast<int64>(player->getRemoteConfigsValueAsInt(ToStdString(key), defaultValue)) : defaultValue;
}

bool UGameAnalyticsServer::GetPlayerRemoteConfigsValueAsBool(FString const& userId, FString const& key, bool defaultValue) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerRemoteConfigsValueAsBool");
    return player ? player->getRemoteConfigsValueAsBool(ToStdString(key), defaultValue) : defaultValue;
}

float UGameAnalyticsServer::GetPlayerRemoteConfigsValueAsFloat(FString const& userId, FString const& key, float defaultValue) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerRemoteConfigsValueAsFloat");
    return player ? static_cast<float>(player->getRemoteConfigsValueAsFloat(ToStdString(key), defaultValue)) : defaultValue;
}

FString UGameAnalyticsServer::GetPlayerABTestingId(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerABTestingId");
    return player ? ToFString(player->getABId()) : TEXT("");
}

FString UGameAnalyticsServer::GetPlayerABTestingVariantId(FString const& userId) const
{
    gameanalytics::PlayerPtr player = resolvePlayer(userId, "GetPlayerABTestingVariantId");
    return player ? ToFString(player->getABVariantId()) : TEXT("");
}

#pragma endregion

#pragma region blueprint_events

void UGameAnalyticsServer::AddServerDesignEvent(FString const& eventId, double value, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addServerDesignEvent(ToStdString(eventId), value, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddServerBusinessEvent(FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addServerBusinessEvent(ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ToStdString(cartType), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddServerResourceEvent(EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addServerResourceEvent((gameanalytics::EGAResourceFlowType)flowType, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddServerErrorEvent(EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addServerErrorEvent((gameanalytics::EGAErrorSeverity)severity, ToStdString(message), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddServerProgressionEvent(EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addServerProgressionEvent((gameanalytics::EGAProgressionStatus)progressionStatus, ToStdString(progression01), ToStdString(progression02), ToStdString(progression03), score, sendScore, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddPlayerDesignEvent(FString const& userId, FString const& eventId, double value, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerDesignEvent(ToStdString(userId), ToStdString(eventId), value, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddPlayerBusinessEvent(FString const& userId, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerBusinessEvent(ToStdString(userId), ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ToStdString(cartType), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddPlayerResourceEvent(FString const& userId, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerResourceEvent(ToStdString(userId), (gameanalytics::EGAResourceFlowType)flowType, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddPlayerErrorEvent(FString const& userId, EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerErrorEvent(ToStdString(userId), (gameanalytics::EGAErrorSeverity)severity, ToStdString(message), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::AddPlayerProgressionEvent(FString const& userId, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerProgressionEvent(ToStdString(userId), (gameanalytics::EGAProgressionStatus)progressionStatus, ToStdString(progression01), ToStdString(progression02), ToStdString(progression03), score, sendScore, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

#pragma endregion

#endif // GAMEANALYTICS_EXPERIMENTAL_SERVER
