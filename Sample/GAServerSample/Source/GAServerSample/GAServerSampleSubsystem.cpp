#include "GAServerSampleSubsystem.h"

#include "GameAnalyticsModule.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"

DEFINE_LOG_CATEGORY_STATIC(LogGAServerSample, Log, All);

#define GA_SAMPLE_INI_SECTION TEXT("GameAnalyticsServerSample")

namespace
{
	FString ConfigString(const TCHAR* Key, const FString& Default = TEXT(""))
	{
		FString Value;
		return GConfig->GetString(GA_SAMPLE_INI_SECTION, Key, Value, GGameIni) ? Value : Default;
	}

	int32 ConfigInt(const TCHAR* Key, int32 Default)
	{
		int32 Value = 0;
		return GConfig->GetInt(GA_SAMPLE_INI_SECTION, Key, Value, GGameIni) ? Value : Default;
	}

	bool ConfigBool(const TCHAR* Key, bool Default)
	{
		bool Value = false;
		return GConfig->GetBool(GA_SAMPLE_INI_SECTION, Key, Value, GGameIni) ? Value : Default;
	}
}

// ---------------------------------------------------------------------------
// lifetime
// ---------------------------------------------------------------------------

void UGAServerSampleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// the analytics server only makes sense where the authoritative game runs
	if (IsRunningClientOnly())
	{
		return;
	}

	GAServer = FGameAnalyticsModule::Get().GetInstance();
	if (!GAServer)
	{
		UE_LOG(LogGAServerSample, Error, TEXT("GameAnalytics module did not provide a server instance"));
		return;
	}

	// 1. configuration: everything here has to happen before InitializeServer
	GAServer->SetEnabledInfoLog(ConfigBool(TEXT("InfoLog"), true));
	GAServer->SetEnabledVerboseLog(ConfigBool(TEXT("VerboseLog"), false));
	GAServer->ConfigureAvailableResourceCurrencies({ TEXT("gold"), TEXT("gems") });
	GAServer->ConfigureAvailableResourceItemTypes({ TEXT("weapon"), TEXT("skin"), TEXT("bonus") });
	GAServer->ConfigureAvailableCustomDimensions01({ TEXT("human"), TEXT("bot") });

	// keep the stored player table bounded; players not seen for a month are dropped
	GAServer->SetPlayerRetention(ConfigInt(TEXT("MaxInactiveDays"), 30), ConfigInt(TEXT("MaxStoredPlayers"), 100000));

	Callbacks = std::make_shared<FCallbacks>();
	GAServer->setPlayerCallbacks(Callbacks);

	// 2. initialize: starts the server's own session and restores players stored by earlier runs
	const FString GameKey   = ConfigString(TEXT("GameKey"));
	const FString SecretKey = ConfigString(TEXT("SecretKey"));
	if (GameKey.IsEmpty() || SecretKey.IsEmpty())
	{
		UE_LOG(LogGAServerSample, Error, TEXT("Set GameKey and SecretKey under [%s] in DefaultGame.ini"), GA_SAMPLE_INI_SECTION);
		return;
	}

	const bool bOk = GAServer->InitializeServer(
		GameKey,
		SecretKey,
		ConfigString(TEXT("ServerId"), FPlatformProcess::ComputerName()),
		ConfigString(TEXT("Build"), TEXT("0.1.0")),
		FPlatformProcess::ComputerName());

	// stored players are restored on the SDK thread once its database is open, so the
	// count is not meaningful yet; the SDK logs "Player database: restored N players"
	UE_LOG(LogGAServerSample, Log, TEXT("GameAnalytics server initialized=%d"), bOk);
}

void UGAServerSampleSubsystem::Deinitialize()
{
	// the game mode has already ended the sessions of connected players through Logout;
	// OnQuit flushes the event queue before the process goes away
	if (GAServer)
	{
		GAServer->OnQuit();
		GAServer = nullptr;
	}

	Super::Deinitialize();
}

// ---------------------------------------------------------------------------
// player lifecycle
// ---------------------------------------------------------------------------

FString UGAServerSampleSubsystem::UserIdFor(const APlayerController* Player)
{
	if (!Player || !Player->PlayerState)
	{
		return TEXT("");
	}

	// the online id is stable across sessions; the name is the fallback for PIE / null OSS
	const FUniqueNetIdRepl& NetId = Player->PlayerState->GetUniqueId();
	if (NetId.IsValid())
	{
		return NetId->ToString();
	}

	return Player->PlayerState->GetPlayerName();
}

void UGAServerSampleSubsystem::OnPlayerLoggedIn(const FString& UserId, const FString& PlayerName, const FString& Platform, const FString& OsVersion)
{
	if (!GAServer || UserId.IsEmpty())
	{
		return;
	}

	// register once; later logins find the stored player (with its session count, configs, ...)
	if (!GAServer->IsExistingPlayer(UserId))
	{
		gameanalytics::Player NewPlayer(TCHAR_TO_UTF8(*UserId), TCHAR_TO_UTF8(*PlayerName));
		NewPlayer.platform  = TCHAR_TO_UTF8(*Platform);
		NewPlayer.osVersion = TCHAR_TO_UTF8(*OsVersion);
		NewPlayer.setCustomDimension1("human");
		NewPlayer.customFields.setValue<std::string>("display_name", TCHAR_TO_UTF8(*PlayerName));

		GAServer->addPlayer(MoveTemp(NewPlayer));
	}

	// Starts the session on the SDK thread: the init call for this player (remote configs,
	// A/B assignment) and the session start event. The player's session count, configs and
	// A/B ids are up to date once onPlayerJoin has fired, not when this call returns.
	GAServer->StartPlayerSession(UserId);

	// Events queued after StartPlayerSession run after it on the SDK thread, so this one
	// already sees the configs the init call returned.
	if (GAServer->GetPlayerRemoteConfigsValueAsBool(UserId, TEXT("welcome_bonus"), false))
	{
		const int64 Amount = GAServer->GetPlayerRemoteConfigsValueAsInt(UserId, TEXT("welcome_bonus_gold"), 100);
		GAServer->AddPlayerResourceEvent(UserId, EGAResourceFlowType::source, TEXT("gold"), static_cast<float>(Amount), TEXT("bonus"), TEXT("welcome"));
	}

	UE_LOG(LogGAServerSample, Log, TEXT("%s logged in, session start queued"), *UserId);
}

void UGAServerSampleSubsystem::OnPlayerLoggedOut(const FString& UserId)
{
	if (GAServer && !UserId.IsEmpty())
	{
		GAServer->EndPlayerSession(UserId);
	}
}

// ---------------------------------------------------------------------------
// gameplay hooks
// ---------------------------------------------------------------------------

void UGAServerSampleSubsystem::OnMatchStarted(const FString& MapName)
{
	if (GAServer)
	{
		// server events describe the server itself, no player involved
		GAServer->AddServerProgressionEvent(EGAProgressionStatus::start, TEXT("match"), MapName, TEXT(""));
	}
}

void UGAServerSampleSubsystem::OnMatchEnded(const FString& MapName, int32 DurationSeconds)
{
	if (GAServer)
	{
		FGACustomFields Fields;
		Fields.Set(TEXT("players"), static_cast<double>(GAServer->GetPlayerCount()));
		GAServer->AddServerProgressionEvent(EGAProgressionStatus::complete, TEXT("match"), MapName, TEXT(""), DurationSeconds, true, Fields);
	}
}

void UGAServerSampleSubsystem::OnPlayerScored(const FString& UserId, int32 Points)
{
	if (GAServer)
	{
		GAServer->AddPlayerDesignEvent(UserId, TEXT("match:score"), Points);
	}
}

void UGAServerSampleSubsystem::OnPlayerBoughtItem(const FString& UserId, const FString& ItemType, const FString& ItemId, int32 PriceCents)
{
	if (GAServer)
	{
		GAServer->AddPlayerBusinessEvent(UserId, TEXT("USD"), PriceCents, ItemType, ItemId, TEXT("shop"));
	}
}

// ---------------------------------------------------------------------------
// callbacks (SDK thread)
// ---------------------------------------------------------------------------

void UGAServerSampleSubsystem::FCallbacks::onNewPlayer(gameanalytics::Player& Player)
{
	UE_LOG(LogGAServerSample, Log, TEXT("new player %hs"), Player.getUserId().c_str());
	Player.customFields.setValue<std::string>("first_seen_build", "0.1.0");
}

void UGAServerSampleSubsystem::FCallbacks::onPlayerJoin(gameanalytics::Player& Player)
{
	// runs before the session start event is built, so this reaches that event
	Player.customFields.setValue<int64_t>("sessions_before", Player.getSessionCount());

	UE_LOG(LogGAServerSample, Log, TEXT("%hs joined: session #%d, ab=%hs/%hs, configs=%hs"),
		Player.getUserId().c_str(), Player.getSessionCount() + 1, Player.getABId().c_str(), Player.getABVariantId().c_str(), Player.getRemoteConfigs().c_str());
}

void UGAServerSampleSubsystem::FCallbacks::onPlayerExit(gameanalytics::Player& Player)
{
	UE_LOG(LogGAServerSample, Log, TEXT("%hs left after %lld s (total %lld s over %d sessions)"),
		Player.getUserId().c_str(), (long long)Player.getLastSessionLength(), (long long)Player.totalPlaytime(), Player.getSessionCount());
}

// ---------------------------------------------------------------------------
// console commands: ga.server.*  (type "ga.server" in the console to list them)
// ---------------------------------------------------------------------------

namespace
{
	UGAServerSampleSubsystem* SampleFromWorld(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UGAServerSampleSubsystem>() : nullptr;
	}

	UGameAnalyticsServer* ServerFromWorld(UWorld* World)
	{
		UGAServerSampleSubsystem* Sample = SampleFromWorld(World);
		UGameAnalyticsServer* Server = Sample ? Sample->Server() : nullptr;
		if (!Server)
		{
			UE_LOG(LogGAServerSample, Warning, TEXT("GameAnalytics server not initialized"));
		}
		return Server;
	}

	FString Arg(const TArray<FString>& Args, int32 Index, const FString& Default = TEXT(""))
	{
		return Args.IsValidIndex(Index) ? Args[Index] : Default;
	}

	FAutoConsoleCommandWithWorldAndArgs GCmdAddPlayer(
		TEXT("ga.server.AddPlayer"), TEXT("<userId> [platform] - register a player"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				const FString UserId = Arg(Args, 0, TEXT("player_1"));
				UE_LOG(LogGAServerSample, Log, TEXT("AddPlayer(%s) -> %d"), *UserId, Server->AddPlayer(UserId));
				Server->SetPlayerPlatform(UserId, Arg(Args, 1, TEXT("windows")), TEXT("windows 11"));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdLogin(
		TEXT("ga.server.Login"), TEXT("<userId> [name] - what the game mode does on PostLogin: register if needed and start the session"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGAServerSampleSubsystem* Sample = SampleFromWorld(World))
			{
				const FString UserId = Arg(Args, 0, TEXT("player_1"));
				Sample->OnPlayerLoggedIn(UserId, Arg(Args, 1, UserId), TEXT("windows"), TEXT("windows 11"));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdLogout(
		TEXT("ga.server.Logout"), TEXT("<userId> - end the player's session"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGAServerSampleSubsystem* Sample = SampleFromWorld(World))
			{
				Sample->OnPlayerLoggedOut(Arg(Args, 0, TEXT("player_1")));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdRemove(
		TEXT("ga.server.RemovePlayer"), TEXT("<userId> [endSession:0|1] - remove a player; refused while in session unless endSession"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				const FString UserId = Arg(Args, 0, TEXT("player_1"));
				const bool bEnd = Arg(Args, 1, TEXT("0")) == TEXT("1");
				UE_LOG(LogGAServerSample, Log, TEXT("RemovePlayer(%s, %d) -> %d"), *UserId, bEnd, Server->RemovePlayer(UserId, bEnd));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdDesign(
		TEXT("ga.server.Design"), TEXT("<userId|server> <eventId> [value] - design event for a player, or a server event"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				const FString Target  = Arg(Args, 0, TEXT("server"));
				const FString EventId = Arg(Args, 1, TEXT("sample:design"));
				const double  Value   = FCString::Atod(*Arg(Args, 2, TEXT("0")));
				if (Target == TEXT("server"))
				{
					Server->AddServerDesignEvent(EventId, Value);
				}
				else
				{
					Server->AddPlayerDesignEvent(Target, EventId, Value);
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdBuy(
		TEXT("ga.server.Buy"), TEXT("<userId> <itemType> <itemId> <cents> - business event"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGAServerSampleSubsystem* Sample = SampleFromWorld(World))
			{
				Sample->OnPlayerBoughtItem(Arg(Args, 0, TEXT("player_1")), Arg(Args, 1, TEXT("skin")), Arg(Args, 2, TEXT("gold_helmet")), FCString::Atoi(*Arg(Args, 3, TEXT("499"))));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdMatch(
		TEXT("ga.server.Match"), TEXT("<start|end> [map] [seconds] - server progression events"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGAServerSampleSubsystem* Sample = SampleFromWorld(World))
			{
				const FString Map = Arg(Args, 1, TEXT("arena"));
				if (Arg(Args, 0, TEXT("start")) == TEXT("start"))
				{
					Sample->OnMatchStarted(Map);
				}
				else
				{
					Sample->OnMatchEnded(Map, FCString::Atoi(*Arg(Args, 2, TEXT("600"))));
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdConfigs(
		TEXT("ga.server.Configs"), TEXT("<userId> [key] - print the player's active remote configs, or one value"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				const FString UserId = Arg(Args, 0, TEXT("player_1"));
				if (Args.Num() > 1)
				{
					UE_LOG(LogGAServerSample, Log, TEXT("%s[%s] = '%s'"), *UserId, *Args[1], *Server->GetPlayerRemoteConfigsValueAsString(UserId, Args[1]));
				}
				else
				{
					UE_LOG(LogGAServerSample, Log, TEXT("%s ready=%d configs=%s ab=%s/%s"), *UserId,
						Server->IsPlayerRemoteConfigsReady(UserId), *Server->GetPlayerRemoteConfigsContentAsString(UserId),
						*Server->GetPlayerABTestingId(UserId), *Server->GetPlayerABTestingVariantId(UserId));
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdInfo(
		TEXT("ga.server.Info"), TEXT("[userId] - player count, or one player's state"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				if (Args.Num() == 0)
				{
					UE_LOG(LogGAServerSample, Log, TEXT("%lld players registered"), Server->GetPlayerCount());
					return;
				}

				const FString UserId = Args[0];
				if (gameanalytics::PlayerPtr Player = Server->findPlayer(UserId))
				{
					UE_LOG(LogGAServerSample, Log, TEXT("%s: active=%d sessions=%d playtime=%llds lastSeen=%lld country=%hs"),
						*UserId, Player->isActive(), Player->getSessionCount(), (long long)Player->totalPlaytime(), (long long)Player->getLastSeen(), Player->countryCode.c_str());
					UE_LOG(LogGAServerSample, Log, TEXT("%hs"), Player->serialize().c_str());
				}
				else
				{
					UE_LOG(LogGAServerSample, Log, TEXT("%s is not registered"), *UserId);
				}
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GCmdEvict(
		TEXT("ga.server.Evict"), TEXT("<days> - evict players without a session not seen for <days>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGameAnalyticsServer* Server = ServerFromWorld(World))
			{
				UE_LOG(LogGAServerSample, Log, TEXT("evicted %lld players"), Server->EvictPlayersInactiveSince(FCString::Atoi(*Arg(Args, 0, TEXT("30")))));
			}
		}));
}
