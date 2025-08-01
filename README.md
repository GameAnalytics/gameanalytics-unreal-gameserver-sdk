# GameAnalytics Unreal SDK - Server

GameAnalytics Unreal SDK with support for server authoritative games.

### Supported Platforms
- Windows 64
- MacOS
- Linux

### Installation
Add the `GameAnalytics` folder to your `Plugins` directort.

For the underlying implementation see branch: [GameAnalytics C++ SDK](https://github.com/GameAnalytics/gameanalytics-sdk-cpp/tree/server-side-support)

## Usage

### Using the GameAnalytics Object

#### Initialization

Include the GameAnalytics header

```c++
#include "GameAnalyticsServer.h"
```

Create a `UGameAnalyticsServer` instance, this object will provide all GameAnalytics related functionality.

```c++
UGameAnalyticsServer* GAServer = NewObject<UGameAnalyticsServer>();
```

Configure your GameAnalytics SDK before initialization, this is done in the same manner as the default GameAnalytics SDK.

```c++
GAServer->SetEnabledInfoLog(true);
GAServer->SetEnabledVerboseLog(true);
GAServer->ConfigureAvailableResourceCurrencies({TEXT("gold"), TEXT("diamonds"), TEXT("enriched_uranium")});
```

After configuration you will have to initialize the server SDK before being able to send events.

```
GAServer->InitializeServer(GAME_KEY, SECRET_KEY, TEXT("my_server_id"), TEXT("1.0.0"), TEXT("my_external_server_id"));
```

#### Managing Players

GameAnalytics will maintain an internal table of registered players and their information. You are required to register players before being able to send events.

```c++
gameanalytics::Player p("my_player_id", "secondary_player_id");

p.countryCode = "US";
p.platform = "windows";
p.osVersion = "windows 11";
p.cpuModel = "intel i9 9900k";
p.gpuModel = "nvidia rtx 3090";
p.connectionType = "lan";

p.SetCustomDimension1("human");

// you can setup up to 50 custom values
p.customFields.setValue<std::string>("class", "wizard");
p.customFields.setValue<bool>("is_premium_user", true);

// register the player
GAServer->addPlayer(std::move(p));

```

Players can be added or removed at any time, including before and after SDK initializations.

The SDK **will not cache players in local storage**, you are required to manage and setup the players. However SDK does provide a way to serialize and deserialze players:

```c++
gameanalytics::Player& MyPlayer = GAServer->getPlayer(TEXT("my_player_id"));

// serialize a player to json
TSharedPtr<FJsonObject> Json = GAServer->serializePlayer(myPlayer);

// and to deserialize
gameanalytics::Player NewPlayer = GAServer->deserializePlayer(Json);

```

#### Sending Events

GameAnalytics provides functions for sending both server events and player based events. 

##### Server Events

Events for the server are sent just like events from the default GameAnalytics SDK.

```c++
GAServer->AddServerDesignEvent("my:design:event", 100.0);
```

##### Player Events

Player events will require the user id to be passed as an argument. Events for a particular user can only be sent if the player has an active session.

```c++
FString const UserId = TEXT("my_player_id");

// start session for this player
GAServer->StartPlayerSession(UserId);

// events for a particular user can only be send while the user has a session active
GAServer->AddPlayerDesignEvent(UserId, TEXT("victory"), 100.0);

// end the session for the player
GAServer->EndPlayerSession(UserId);
```

### Using IAnalyticsProvider

Alternatively, the SDK provides an implementation for [IAnalyticsProvider](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Analytics/Interfaces/IAnalyticsProvider).

#### Initialization

```c++
FGameAnalyticsModule& module = FGameAnalyticsModule::Get();

FAnalyticsProviderConfigurationDelegate delegate;
IAnalyticsProvider* AnalyticsProvider = module.CreateAnalyticsProvider(delegate);

// retrieve the underlying object -> required for registering users
UGameAnalyticsServer* GaServer = module.GetGameAnalytics();
```

For managing players use `FGameAnalyticsModule::GetGameAnalytics()` and use the same method as described above for the GameAnalytics object. `IAnalyticsProvider` interface does not provide any appropiate functions to handle players.

Initialize the GameAnalytics SDK with the required parameters

```c++
// initialize game analytics
AnalyticsProvider->StartSession(
	MakeAnalyticsEventAttributeArray(
		TEXT("game_key"), GAME_KEY,
		TEXT("secret_key"), SECRET_KEY,
		TEXT("server_id"), TEXT("SERVER_ID"),
		TEXT("build"), TEXT("1.0.0"),
		TEXT("ext_server_id"), TEXT("SERVER_ID_EXT")
      )
);
```

#### Player Events

To set the active player for all subsequent events sent use:

```c++
AnalyticsProvider->SetUserID(TEXT("my_player_id"));
```

This will set a thread local user state with the given user id.

```c++
// start session for the current player
AnalyticsProvider->RecordEvent(TEXT("session_start"));

// register events
AnalyticsProvider->RecordEvent(TEXT("kill:headshot"), MakeAnalyticsEventAttributeArray(TEXT("value"), 100.0));

// end session for the current user
AnalyticsProvider->RecordEvent(TEXT("session_end"));
```

#### Server Events

To bypass the active player contex you can simply pass `"server_event"` as an attribute to the function.

```c++
AnalyticsProvider->RecordError(TEXT("server error message"),
        MakeAnalyticsEventAttributeArray(TEXT("server_event"), true)
);
```

Alternatively you can just call `SetUserID` with an empty string and the player context will be set to send server event instead. All subsequent events will be sent as server events instead.

```c++
AnalyticsProvider->SetUserID(TEXT(""));
AnalyticsProvider->RecordError(TEXT("server error message"));
```
