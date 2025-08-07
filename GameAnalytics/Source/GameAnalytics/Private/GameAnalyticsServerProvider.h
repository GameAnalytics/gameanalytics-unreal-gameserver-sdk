// Copyright 1998-2015 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

#include "GameAnalyticsServer.h"
#include "GameAnalyticsModule.h"

class FGameAnalyticsServerProvider :
    public IAnalyticsProvider
{
    /** active user id for subsequent events on this thread */
    static thread_local FString ActiveUserId;

    /** Unique Id representing the session the analytics are recording for */
    FString SessionId;

    /** true if the SDK has been initialized */
    bool bWasInitialized {false};

    /** Path where analytics files are saved out */
    FString AnalyticsFilePath;

    /** Settings for GameAnalytics, loaded from project configuration files */
    FGameAnalyticsModule::FGameAnalyticsProjectSettings ProjectSettings;

    FString GetAnalyticsPath() const;

public:

    /** handles GA */
    UGameAnalyticsServer* GameAnalytics{nullptr};

    FGameAnalyticsServerProvider(UGameAnalyticsServer* GameAnalytics);
    virtual ~FGameAnalyticsServerProvider();

    virtual bool StartSession(const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void EndSession() override;
    virtual void FlushEvents() override;
    
    void OnQuit();

    virtual void SetDefaultEventAttributes(TArray<FAnalyticsEventAttribute>&& Attributes) override;
    virtual TArray<FAnalyticsEventAttribute> GetDefaultEventAttributesSafe() const override;
    virtual int32 GetDefaultEventAttributeCount() const override;
    virtual FAnalyticsEventAttribute GetDefaultEventAttribute(int AttributeIndex) const override;

    virtual void SetUserID(const FString& InUserID) override;
    virtual FString GetUserID() const override;

    virtual FString GetSessionID() const override;
    virtual bool SetSessionID(const FString& InSessionID) override;

    virtual void RecordEvent(const FString& EventName, const TArray<FAnalyticsEventAttribute>& Attributes) override;

    virtual void SetGender(const FString& InGender);
    virtual void SetAge(const int32 InAge);

    virtual void RecordItemPurchase(const FString& ItemId, const FString& Currency, int PerItemCost, int ItemQuantity) override;
    virtual void RecordItemPurchase(const FString& ItemId, int ItemQuantity, const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const FString& RealCurrencyType, float RealMoneyCost, const FString& PaymentProvider) override;
    virtual void RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount) override;
    virtual void RecordCurrencyPurchase(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void RecordCurrencyGiven(const FString& GameCurrencyType, int GameCurrencyAmount) override;
    virtual void RecordCurrencyGiven(const FString& GameCurrencyType, int GameCurrencyAmount, const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void RecordError(const FString& Error) override;
    virtual void RecordError(const FString& Error, const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void RecordProgress(const FString& ProgressType, const FString& ProgressHierarchy) override;
    virtual void RecordProgress(const FString& ProgressType, const FString& ProgressHierarchy, const TArray<FAnalyticsEventAttribute>& Attributes) override;
    virtual void RecordProgress(const FString& ProgressType, const TArray<FString>& ProgressHierarchy, const TArray<FAnalyticsEventAttribute>& Attributes) override;
};
