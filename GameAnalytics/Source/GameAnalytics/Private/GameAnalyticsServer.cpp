#include "GameAnalyticsServer.h"

#ifdef GAMEANALYTICS_EXPERIMENTAL_SERVER

#include "GameAnalytics/Server/GAServer.h"

extern std::string  ToStdString(const FString& str);
extern FString      ToFString(std::string const& str);

static gameanalytics::Player k_nullPlayer;

#define GA_WARN_NOT_INIT() UE_LOG(LogGameAnalytics, Warning, TEXT("GameAnalytics Server SDK has not been initialized. UGameAnalyticsServer::initialize must be called first!"));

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

UGameAnalyticsServer::UGameAnalyticsServer(const FObjectInitializer& ObjectInitializer) :
    Super(ObjectInitializer)
{
}

bool UGameAnalyticsServer::InitializeServer(FString const& gameKey, FString const& secretKey, FString const& serverId, FString const& build, FString const& extServerId)
{
    if(!_gaServer)
    {
        _gaServer.Reset(new gameanalytics::GameAnalyticsServer(ToStdString(serverId), ToStdString(extServerId), ToStdString(build)));
        UGameAnalytics::Initialize(gameKey, secretKey);
        return true;
    }
    else
    {
        UE_LOG(LogGameAnalytics, Display, TEXT("GameAnalytics Server SDK has been already initialized!"));
        return false;
    }
}

gameanalytics::Player& UGameAnalyticsServer::getPlayer(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->getPlayer(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
    return k_nullPlayer;
}

bool UGameAnalyticsServer::addPlayer(gameanalytics::Player&& playerData)
{
    if(_gaServer)
    {
        return _gaServer->addPlayer(std::forward<gameanalytics::Player>(playerData));
    }

    GA_WARN_NOT_INIT();
    return false;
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
            gameanalytics::Player player(ToStdString(string));
            return player;
        }
    }

    return {};
}

void UGameAnalyticsServer::startPlayerSession(FString const& uid)
{
    if(_gaServer)
    {
        return _gaServer->startPlayerSession(ToStdString(uid));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::endPlayerSession(FString const& uid)
{
    if(_gaServer)
    {
        return _gaServer->endPlayerSession(ToStdString(uid));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerDesignEvent(gameanalytics::Player& player, FString const& eventId, double value, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerDesignEvent(player, ToStdString(eventId), value, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerBusinessEvent(gameanalytics::Player& player, FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerBusinessEvent(player, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ToStdString(cartType), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerResourceEvent(gameanalytics::Player& player, EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerResourceEvent(player, (gameanalytics::EGAResourceFlowType)flowType, ToStdString(currency), amount, ToStdString(itemType), ToStdString(itemId), ConvertFields(customFields));
    }
}

void UGameAnalyticsServer::addPlayerErrorEvent(gameanalytics::Player& player, EGAErrorSeverity severity, FString const& message, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerErrorEvent(player, (gameanalytics::EGAErrorSeverity)severity, ToStdString(message), ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

void UGameAnalyticsServer::addPlayerProgressionEvent(gameanalytics::Player& player, EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, bool sendScore, FGACustomFields const& customFields)
{
    if(_gaServer)
    {
        return _gaServer->addPlayerProgressionEvent(player, (gameanalytics::EGAProgressionStatus)progressionStatus, ToStdString(progression01),ToStdString(progression02), ToStdString(progression03), score, sendScore, ConvertFields(customFields));
    }

    GA_WARN_NOT_INIT();
}

bool UGameAnalyticsServer::AddPlayer(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->addPlayer(ToStdString(userId));
    }

    GA_WARN_NOT_INIT();
    return false;
}

bool UGameAnalyticsServer::RemovePlayer(FString const& userId)
{
    if(_gaServer)
    {
        return _gaServer->removePlayer(ToStdString(userId));
    }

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

void UGameAnalyticsServer::AddServerDesignEvent(FString const& eventId, double value, FGACustomFields const customFields)
{
    return AddDesignEventWithValue(eventId, value, customFields);
}
    
void UGameAnalyticsServer::AddServerBusinessEvent(FString const& currency, int amount, FString const& itemType, FString const& itemId, FString const& cartType, FGACustomFields const customFields)
{
    return AddBusinessEvent(currency, amount, itemType, itemId, cartType, "", customFields);
}
    
void UGameAnalyticsServer::AddServerResourceEvent(EGAResourceFlowType flowType, FString const& currency, float amount, FString const& itemType, FString const& itemId, FGACustomFields const customFields)
{
    return AddResourceEvent(flowType, currency, amount, itemType, itemId, customFields);
}

void UGameAnalyticsServer::AddServerErrorEvent(EGAErrorSeverity severity, FString const& message, FGACustomFields const customFields)
{
    return AddErrorEvent(severity, message, customFields);
}
    
void UGameAnalyticsServer::AddServerProgressionEvent(EGAProgressionStatus progressionStatus, FString const& progression01, FString const& progression02, FString const& progression03, int score, FGACustomFields const customFields)
{
    return AddProgressionEventWithScore(progressionStatus, score, progression01, progression02, progression03, customFields);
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

#endif // GAMEANALYTICS_EXPERIMENTAL_SERVER
