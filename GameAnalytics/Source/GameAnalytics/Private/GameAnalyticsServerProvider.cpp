#include "GameAnalyticsServerProvider.h"
#include "GameAnalyticsModule.h"
#include "Misc/ConfigCacheIni.h"
#include "Interfaces/IAnalyticsProvider.h"
#include "GameAnalyticsServer.h"

#include "GameAnalyticsUtil.h"

#define GA_SERVER_EVENT TEXT("server_event")

FString FGameAnalyticsServerProvider::GetAnalyticsPath() const
{
    #if (ENGINE_MAJOR_VERSION >= 4 && ENGINE_MINOR_VERSION >= 18) || (ENGINE_MAJOR_VERSION >= 5 && ENGINE_MINOR_VERSION >= 0)
        return FPaths::ProjectSavedDir();
    #else
        return FPaths::GameSavedDir();
    #endif
}

thread_local FString FGameAnalyticsServerProvider::ActiveUserId;

// Provider
FGameAnalyticsServerProvider::FGameAnalyticsServerProvider(UGameAnalyticsServer* GameAnalytics) :
    bWasInitialized(false),
    GameAnalytics(GameAnalytics)
{
    AnalyticsFilePath = GetAnalyticsPath() + TEXT("Analytics/");
}

FGameAnalyticsServerProvider::~FGameAnalyticsServerProvider()
{
    UE_LOG(LogGameAnalytics, Display, TEXT("FGameAnalyticsModule ~FGameAnalyticsServerProvider"));
}

void FGameAnalyticsServerProvider::SetDefaultEventAttributes(TArray<FAnalyticsEventAttribute>&& Attributes)
{
    (void)Attributes;
}

TArray<FAnalyticsEventAttribute> FGameAnalyticsServerProvider::GetDefaultEventAttributesSafe() const
{
    return {};
}

int32 FGameAnalyticsServerProvider::GetDefaultEventAttributeCount() const
{
    return 0;
}

FAnalyticsEventAttribute FGameAnalyticsServerProvider::GetDefaultEventAttribute(int AttributeIndex) const
{
    (void)AttributeIndex;
    return FAnalyticsEventAttribute();
}

void FGameAnalyticsServerProvider::OnQuit()
{
    UE_LOG(LogGameAnalytics, Display, TEXT("FGameAnalyticsModule OnQuit"));
     GameAnalytics->OnQuit();
}

bool FGameAnalyticsServerProvider::StartSession(const TArray<FAnalyticsEventAttribute>& Attributes)
{
    if(!bWasInitialized)
    {
        ProjectSettings = FGameAnalyticsModule::LoadProjectSettings();
        
        auto PlatformInfo = ProjectSettings.GetActivePlatform();
        
        GameAnalytics->SetWritablePath(GetAnalyticsPath());

        ////// Enable log
        GameAnalytics->SetEnabledInfoLog(ProjectSettings.InfoLogBuild);
        GameAnalytics->SetEnabledVerboseLog(ProjectSettings.VerboseLogBuild);

        if(ProjectSettings.AutoDetectAppVersion)
        {
            GameAnalytics->ConfigureAutoDetectAppVersion(ProjectSettings.AutoDetectAppVersion);
        }

        if (ProjectSettings.DisableDeviceInfo)
        {
            GameAnalytics->DisableDeviceInfo();
        }

        //// Configure build version
        if(!ProjectSettings.AutoDetectAppVersion)
        {
            GameAnalytics->ConfigureBuild(PlatformInfo.Build);
        }

        ////// Configure available virtual currencies and item types
        if (ProjectSettings.ResourceCurrencies.Num() > 0)
        {
            GameAnalytics->ConfigureAvailableResourceCurrencies(ProjectSettings.ResourceCurrencies);
        }

        if (ProjectSettings.ResourceItemTypes.Num() > 0)
        {
            GameAnalytics->ConfigureAvailableResourceItemTypes(ProjectSettings.ResourceItemTypes);
        }

        // Configure available custom dimensions
        if (ProjectSettings.CustomDimensions01.Num() > 0)
        {
            GameAnalytics->ConfigureAvailableCustomDimensions01(ProjectSettings.CustomDimensions01);
        }

        if (ProjectSettings.CustomDimensions02.Num() > 0)
        {
            GameAnalytics->ConfigureAvailableCustomDimensions02(ProjectSettings.CustomDimensions02);
        }

        if (ProjectSettings.CustomDimensions03.Num() > 0)
        {
            GameAnalytics->ConfigureAvailableCustomDimensions03(ProjectSettings.CustomDimensions03);
        }

        if(ProjectSettings.UseManualSessionHandling)
        {
            GameAnalytics->SetEnabledManualSessionHandling(ProjectSettings.UseManualSessionHandling);
        }

        GameAnalytics->SetEnabledErrorReporting(ProjectSettings.UseErrorReporting);

        const int32 AttrCount = Attributes.Num();
        FString GameKey;
        FString SecretKey;
        FString ServerId;
        FString ExtServerId;
        FString Build;

        if (AttrCount > 0)
        {
            for (auto& Attr : Attributes)
            {
                if (Attr.GetName() == TEXT("game_key"))
                {
                    GameKey = Attr.GetValue();
                }
                else if (Attr.GetName() == TEXT("secret_key"))
                {
                    SecretKey = Attr.GetValue();
                }
                else if(Attr.GetName() == TEXT("server_id"))
                {
                    ServerId = Attr.GetValue();
                }
                else if(Attr.GetName() == TEXT("ext_server_id"))
                {
                    ExtServerId = Attr.GetValue();
                }
                else if(Attr.GetName() == TEXT("build"))
                {
                    Build = Attr.GetValue();
                }
            }
        }
        else
        {
            GameKey   = PlatformInfo.GameKey;
            SecretKey = PlatformInfo.SecretKey;
        }

        GameAnalytics->InitializeServer(GameKey, SecretKey, ServerId, Build, ExtServerId);
        bWasInitialized = true;
    }
    else if(ProjectSettings.UseManualSessionHandling)
    {
        GameAnalytics->StartSession();
    }

    return bWasInitialized;
}

void FGameAnalyticsServerProvider::EndSession()
{
    if (bWasInitialized)
    {
        if(ProjectSettings.UseManualSessionHandling)
        {
            GameAnalytics->EndSession();
        }
        else
        {
            UE_LOG(LogGameAnalytics, Warning, TEXT("FGameAnalyticsServerProvider::EndSession ignored."));
        }
    }
}

void FGameAnalyticsServerProvider::FlushEvents()
{
    UE_LOG(LogGameAnalytics, Warning, TEXT("FGameAnalyticsServerProvider::FlushEvents ignored."));
}

void FGameAnalyticsServerProvider::SetUserID(const FString& InUserID)
{
    if(InUserID.IsEmpty() || InUserID == GameAnalytics->GetUserId())
    {
        // the server itself: subsequent events are server events
        ActiveUserId = TEXT("");
        return;
    }

    if(GameAnalytics->IsExistingPlayer(InUserID))
    {
        ActiveUserId = InUserID;
    }
    else
    {
        UE_LOG(LogGameAnalytics, Warning, TEXT("Invalid user id: %s"), *InUserID);
        ActiveUserId = TEXT("");
    }
}

FString FGameAnalyticsServerProvider::GetUserID() const
{
    return ActiveUserId;
}

FString FGameAnalyticsServerProvider::GetSessionID() const
{
    UE_LOG(LogGameAnalytics, Warning, TEXT("FGameAnalyticsServerProvider::GetSessionID ignored."));
    return SessionId;
}

bool FGameAnalyticsServerProvider::SetSessionID(const FString& InSessionID)
{
    UE_LOG(LogGameAnalytics, Warning, TEXT("FGameAnalyticsServerProvider::SetSessionID ignored."));
    return !bWasInitialized;
}

void FGameAnalyticsServerProvider::RecordEvent(const FString& EventName, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    if(EventName == TEXT("session_start"))
    {
        if(!ActiveUserId.IsEmpty())
        {
            GameAnalytics->StartPlayerSession(ActiveUserId);
        }

        return;
    }
    else if(EventName == TEXT("session_end"))
    {
        if(!ActiveUserId.IsEmpty())
        {
            GameAnalytics->EndPlayerSession(ActiveUserId);
        }

        return;
    }
    else
    {
        bool bIsServerEvent = false;
        double Value = 0.0;
        for(auto& Attr : Attributes)
        {
            if(Attr.GetName() == TEXT("value"))
            {
                FString V = Attr.GetValue();
                if(V.IsNumeric())
                {
                    Value = FCString::Atod(*V);
                }

                break;
            }
            else if(Attr.GetName() == GA_SERVER_EVENT)
            {
                bIsServerEvent = Attr.GetValue().ToBool();
            }
        }

        if(!ActiveUserId.IsEmpty() && !bIsServerEvent)
        {
            GameAnalytics->AddPlayerDesignEvent(ActiveUserId, EventName, Value);
        }
        else
        {
            GameAnalytics->AddDesignEventWithValue(EventName, Value);
        }
    }
}

void FGameAnalyticsServerProvider::SetAge(int InAge)
{
}

void FGameAnalyticsServerProvider::SetGender(const FString& InGender)
{
}

void FGameAnalyticsServerProvider::RecordError(const FString& Error)
{
    RecordError(Error, {});
}

void FGameAnalyticsServerProvider::RecordError(const FString& Error, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    const int32 AttrCount = Attributes.Num();
    EGAErrorSeverity ErrorSeverity = EGAErrorSeverity::error;
    bool bIsServerEvent = false;

    for (auto& Attr : Attributes)
    {
        if (Attr.GetName() == TEXT("severity"))
        {
            FString const Key = Attr.GetValue().ToLower();
            if (!kSeverityStrings.Contains(Key))
            {
                UE_LOG(LogGameAnalytics, Warning, TEXT("RecordError: Severity value must be either debug, info, warning, error, critical. Error=%s"), *Error);
                return;
            }
                
            ErrorSeverity = kSeverityStrings[Key];
        }
        else if(Attr.GetName() == GA_SERVER_EVENT)
        {
            bIsServerEvent = Attr.GetValue().ToBool();
        }
    }

    if(ActiveUserId.IsEmpty() || bIsServerEvent)
    {
        GameAnalytics->AddErrorEvent(ErrorSeverity, Error);
    }
    else
    {
        GameAnalytics->AddPlayerErrorEvent(ActiveUserId, ErrorSeverity, Error);
    }
}

void FGameAnalyticsServerProvider::RecordProgress(const FString& ProgressType, const FString& ProgressHierarchy)
{
    return RecordProgress(ProgressType, ProgressHierarchy, {});
}

void FGameAnalyticsServerProvider::RecordProgress(const FString& ProgressType, const FString& ProgressHierarchy, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    return RecordProgress(ProgressType, TArray<FString>{ProgressHierarchy}, Attributes);
}

void FGameAnalyticsServerProvider::RecordProgress(const FString& ProgressType, const TArray<FString>& ProgressHierarchy, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    if(!ProgressHierarchy.Num())
    {
        UE_LOG(LogGameAnalytics, Warning, TEXT("Progression "));
        return;
    }

    FString const Key = ProgressType.ToLower();
    if (!kProgressionStrings.Contains(Key))
    {
        UE_LOG(LogGameAnalytics, Warning, TEXT("RecordProgress: ProgressType value must be either start, complete or fail. ProgressType=%s"), *ProgressType);
        return;
    }
    
    EGAProgressionStatus ProgressionStatus = kProgressionStrings[Key];
    int Value = 0;

    bool bIsServerEvent = false;
    bool bSendScore = false;
    for (auto& Attr : Attributes)
    {
        if (Attr.GetName() == TEXT("value"))
        {
            FString V = Attr.GetValue();
            if(V.IsNumeric())
            {
                Value = FCString::Atod(*V);
                bSendScore = true;
            }
        }
        else if(Attr.GetName() == GA_SERVER_EVENT)
        {
            bIsServerEvent = Attr.GetValue().ToBool();
        }
    }

    const FString progression1 = ProgressHierarchy[0];
    const FString progression2 = ProgressHierarchy.Num() > 1 ? ProgressHierarchy[1] : TEXT("");
    const FString progression3 = ProgressHierarchy.Num() > 2 ? ProgressHierarchy[2] : TEXT("");

    if(ActiveUserId.IsEmpty() || bIsServerEvent)
    {
        GameAnalytics->AddServerProgressionEvent(ProgressionStatus, progression1, progression2, progression3, Value, bSendScore);
    }
    else
    {
        GameAnalytics->AddPlayerProgressionEvent(ActiveUserId, ProgressionStatus, progression1, progression2, progression3, Value, bSendScore);
    }
}

void FGameAnalyticsServerProvider::RecordItemPurchase(const FString& ItemId, const FString& Currency, int PerItemCost, int ItemQuantity)
{
    UE_LOG(LogGameAnalytics, Warning, TEXT("Please use FGameAnalyticsServerProvider::RecordItemPurchase(const FString& ItemId, const FString& Currency, int PerItemCost, int ItemQuantity) ignored. Please use instead: FGameAnalyticsServerProvider::RecordItemPurchase(const FString& ItemId, int ItemQuantity, const TArray<FAnalyticsEventAttribute>& Attributes)"));
}

void FGameAnalyticsServerProvider::RecordItemPurchase(const FString& ItemId, int ItemQuantity, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    EGAResourceFlowType FlowType = EGAResourceFlowType::source;
    FString Currency;
    FString ItemType;
    bool bIsServerEvent = false;

    const int32 AttrCount = Attributes.Num();
    if (AttrCount > 0)
    {
        for (auto& Attr : Attributes)
        {
            if (Attr.GetName() == TEXT("flowType"))
            {
                FString const Key = Attr.GetValue().ToLower();
                if (!kFlowTypes.Contains(Key))
                {
                    UE_LOG(LogGameAnalytics, Warning, TEXT("RecordItemPurchaseError: FlowType value must be either sink or source. flowType=%s"), *Attr.GetValue());
                    return;
                }
                
                FlowType = kFlowTypes[Key];
            }
            else if (Attr.GetName() == TEXT("currency"))
            {
                Currency = Attr.GetValue();
            }
            else if (Attr.GetName() == TEXT("itemType"))
            {
                ItemType = Attr.GetValue();
            }
            else if (Attr.GetName() == GA_SERVER_EVENT)
            {
                bIsServerEvent = Attr.GetValue().ToBool();
            }
        }

        if (!Currency.IsEmpty() && !ItemType.IsEmpty())
        {
            if(!ActiveUserId.IsEmpty() && !bIsServerEvent)
            {
                GameAnalytics->AddPlayerResourceEvent(ActiveUserId, FlowType, Currency, ItemQuantity, ItemType, ItemId);
            }
            else
            {
                GameAnalytics->AddResourceEvent(FlowType, Currency, ItemQuantity, ItemType, ItemId);
            }
        }
        else
        {
            GA_USAGE_WARNING();
        }
    }
    else
    {
        GA_USAGE_WARNING();
    }
}

void FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const FString& RealCurrencyType, float RealMoneyCost, const FString& PaymentProvider)
{
    UE_LOG(LogGameAnalytics, Display, TEXT("Please use FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const FString& RealCurrencyType, float RealMoneyCost, const FString& PaymentProvider) - ignoring call. Instead use: FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes)"));
}

void FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount)
{
    UE_LOG(LogGameAnalytics, Display, TEXT("Please use FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount) - ignoring call. Instead use: FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes)"));
}

void FGameAnalyticsServerProvider::RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    FString ItemType;
    FString ItemId;
    FString CartType;
    FString Receipt;
    FString Signature;
    FString Store;
    bool AutoFetchReceipt = false;
    bool bIsServerEvent = false;

    const int32 AttrCount = Attributes.Num();
    if (AttrCount > 0)
    {
        for (auto& Attr : Attributes)
        {
            if (Attr.GetName() == TEXT("itemType"))
            {
                ItemType = Attr.GetValue();
            }
            else if (Attr.GetName() == TEXT("itemId"))
            {
                ItemId = Attr.GetValue();
            }
            else if (Attr.GetName() == TEXT("cartType"))
            {
                CartType = Attr.GetValue();
            }
            else if (Attr.GetName() == TEXT("store"))
            {
                Store = Attr.GetValue();
            }
            else if(Attr.GetName() == GA_SERVER_EVENT)
            {
                bIsServerEvent = Attr.GetValue().ToBool();
            }
        }

        if (!ItemType.IsEmpty() && !ItemId.IsEmpty() && !CartType.IsEmpty())
        {
            if (!ActiveUserId.IsEmpty() && !bIsServerEvent)
            {
                GameAnalytics->AddPlayerBusinessEvent(ActiveUserId, GameCurrencyType, GameCurrencyAmount, ItemType, ItemId, CartType);
            }
            else
            {
                GameAnalytics->AddBusinessEvent(GameCurrencyType, GameCurrencyAmount, ItemType, ItemId, CartType);
            }
        }
        else
        {
            GA_USAGE_WARNING();
        }
    }
    else
    {
        GA_USAGE_WARNING();
    }
}

void FGameAnalyticsServerProvider::RecordCurrencyGiven(const FString& GameCurrencyType, int GameCurrencyAmount)
{
    UE_LOG(LogGameAnalytics, Display, TEXT("GameAnalytics::RecordCurrencyGiven - ignoring call"));
}

void FGameAnalyticsServerProvider::RecordCurrencyGiven(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes)
{
    UE_LOG(LogGameAnalytics, Display, TEXT("GameAnalytics::RecordCurrencyGiven - ignoring call"));
}
