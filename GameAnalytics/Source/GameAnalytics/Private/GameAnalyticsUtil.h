#pragma once

#include "GAEnums.h"
#include "CoreMinimal.h"

#if PLATFORM_WINDOWS
    #include "Windows/AllowWindowsPlatformTypes.h"
#endif

static const TMap<FString, EGAProgressionStatus> kProgressionStrings =
{
    {TEXT("start"),    EGAProgressionStatus::start},
    {TEXT("complete"), EGAProgressionStatus::complete},
    {TEXT("fail"),     EGAProgressionStatus::fail}
};

static const TMap<FString, EGAErrorSeverity> kSeverityStrings =
{
    {TEXT("debug"),    EGAErrorSeverity::debug},
    {TEXT("info"),     EGAErrorSeverity::info},
    {TEXT("warning"),  EGAErrorSeverity::warning},
    {TEXT("error"),    EGAErrorSeverity::error},
    {TEXT("critical"), EGAErrorSeverity::critical}
};

static const TMap<FString, EGAResourceFlowType> kFlowTypes =
{
    {TEXT("sink"),   EGAResourceFlowType::sink},
    {TEXT("source"), EGAResourceFlowType::source},
};

static inline void GAPrintUsageWarning(const char* func)
{
    auto constexpr DOCS_LINK = TEXT("https://docs.gameanalytics.com/integrations/sdk/unreal");
    UE_LOG(LogGameAnalytics, Warning, TEXT("%hs(): wrong usage, for correct usage see: %s/event-tracking"), func, DOCS_LINK);
}

#ifndef GA_USAGE_WARNING
    #define GA_USAGE_WARNING() GAPrintUsageWarning(__FUNCTION__)
#endif

#if !UE_BUILD_SHIPPING
    /**
    * Verifies that the event name matches GameAnalytics's 32 char limit and warns if it doesn't
    */
    inline void CheckEventNameLen(const FString& EventName)
    {
        constexpr int32 kMaxLength = 32;
        
        const int32 Length = EventName.Len();
        if (Length > kMaxLength)
        {
            UE_LOG(LogGameAnalytics, Warning, TEXT("GameAnalytics event name is too long: %s and will be truncated by GameAnalytics. %i characters max limit."), *EventName, kMaxLength);
        }
        else if (Length == 0)
        {
            UE_LOG(LogGameAnalytics, Warning, TEXT("GameAnalytics event name is empty!"));
        }
    }

    #define WarnIfEventNameIsWrongLength(x) CheckEventNameLen(x)

#else
    // Have these compile out
    #define WarnIfEventNameIsWrongLength(x)
#endif