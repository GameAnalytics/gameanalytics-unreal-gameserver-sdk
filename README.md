# GameAnalytics Unreal SDK - Server

GameAnalytics Unreal SDK with support for server authoritative games. A dedicated server registers its players once, runs a GameAnalytics session per player from login to logout, sends events on their behalf and reads each player's remote configs and A/B test assignment.

Current version: 5.6.0 (see [CHANGELOG.md](CHANGELOG.md)).

### Supported Platforms
- Windows 64
- MacOS (universal x86_64 + arm64, macOS 13 or later)
- Linux

The plugin descriptor also lists Android and iOS for the client code it shares with the regular GameAnalytics plugin, but `GameAnalyticsServer.h` only compiles on the three desktop platforms above.

### Requirements
- Unreal Engine 5 (the sample project uses 5.8).
- The prebuilt C++ SDK libraries link against the engine's own OpenSSL, libcurl, nghttp2 and zlib modules; nothing else has to be installed.
- Windows libraries are built with the MSVC 2022 toolset and the dynamic runtime, Linux with clang and libc++, matching what Unreal links against.

### Installation
1. Add the `GameAnalytics` folder to your project's `Plugins` directory.
2. Enable the plugin in your `.uproject` (or from the Plugins window):

   ```json
   "Plugins": [ { "Name": "GameAnalytics", "Enabled": true } ]
   ```

3. Add `GameAnalytics` to your module's dependencies in `*.Build.cs`:

   ```csharp
   PrivateDependencyModuleNames.AddRange(new string[] { "GameAnalytics", "Analytics" });
   ```

Game keys can be passed to `InitializeServer` directly, as shown below, or entered under *Project Settings > Plugins > GameAnalytics* where the `IAnalyticsProvider` path picks them up for the current platform together with the configured custom dimensions and resource currencies.

For the underlying implementation see branch: [GameAnalytics C++ SDK](https://github.com/GameAnalytics/gameanalytics-sdk-cpp/tree/server-side-support)

## Usage

### Using the GameAnalytics Object

#### Initialization

Include the GameAnalytics header

```c++
#include "GameAnalyticsModule.h"
#include "GameAnalyticsServer.h"
```

Retrieve the `UGameAnalyticsServer` instance, this object will provide all GameAnalytics related functionality. You can configure your GameAnalytics SDK instance before initialization, this is done in the same manner as the default GameAnalytics SDK.

```c++
// get the GameAnalytics object instance
FGameAnalyticsModule& Module = FGameAnalyticsModule::Get();
UGameAnalyticsServer* GAServer = Module.GetInstance();

// configure the SDK
GAServer->SetEnabledInfoLog(true);
GAServer->SetEnabledVerboseLog(true);
GAServer->ConfigureAvailableResourceCurrencies({TEXT("gold"), TEXT("diamonds"), TEXT("enriched_uranium")});

// optional: keep at most 100k players and drop players not seen for 30 days (0 = unlimited)
GAServer->SetPlayerRetention(30, 100000);

// optional: reserve room for the expected number of players (only honored before InitializeServer)
GAServer->setNumPlayersHint(5000);

// initialize the SDK; this also restores the players stored by previous runs
GAServer->InitializeServer(GAME_KEY, SECRET_KEY, TEXT("my_server_id"), TEXT("1.0.0"), TEXT("my_external_server_id"));
```

`InitializeServer` must be used instead of `Initialize`: it creates the server instance and loads the stored players once the SDK's database is open. It returns `false` if the server was already initialized. The instance is owned by the module and lives until the module shuts down.

#### Managing Players

GameAnalytics maintains a table of registered players and their information. Players are stored in the SDK's sqlite database and restored by `InitializeServer`, so a player only has to be registered once; sessions and progression updates are saved automatically.

```c++
gameanalytics::Player p("my_player_id", "secondary_player_id");

p.countryCode = "US";
p.platform = "windows";
p.osVersion = "windows 11";
p.cpuModel = "intel i9 9900k";
p.gpuModel = "nvidia rtx 3090";
p.connectionType = "lan";

p.setCustomDimension1("human");

// you can setup up to 50 custom values
p.customFields.setValue<std::string>("class", "wizard");
p.customFields.setValue<bool>("is_premium_user", true);

// register the player
GAServer->addPlayer(std::move(p));
```

`addPlayer` / `AddPlayer` return `false` when the id is already registered or the server is not initialized. `IsExistingPlayer` tells you whether an id is known.

Players are handed out as `gameanalytics::PlayerPtr` (a `std::shared_ptr`). `getPlayer` and `findPlayer` return `nullptr` for unknown ids and never throw; the pointer stays valid after the player was removed or evicted, and `isRemoved()` tells you it is no longer registered.

```c++
gameanalytics::PlayerPtr Player = GAServer->getPlayer(TEXT("my_player_id"));
if(Player)
{
    Player->customFields.setValue<int64_t>("level", 12);

    // fields changed directly are written to the store by savePlayer
    GAServer->savePlayer(TEXT("my_player_id"));
}

// or write every registered player at once, e.g. before a controlled shutdown
GAServer->SaveAllPlayers();
```

From Blueprints use `AddPlayer`, `SetPlayerCountryCode`, `SetPlayerPlatform`, `SetPlayerDevice`, `SetPlayerHardware`, `SetPlayerConnectionType`, `SetPlayerCustomDimension01..03` and `SetPlayerCustomFields` (merges into the player's existing fields); these save the player for you.

Player information is available from both C++ and Blueprints:

| Function | Returns |
|---|---|
| `IsPlayerActive(UserId)` | `true` while the player has a running session |
| `GetPlayerSessionCount(UserId)` | number of sessions the player has had |
| `GetPlayerTotalPlaytime(UserId)` | total playtime in seconds, excluding the running session |
| `GetPlayerLastSeen(UserId)` | unix time (seconds) the player last started or ended a session |
| `GetPlayerCount()` | number of players registered on this server |

Players can be added or removed at any time, including before and after SDK initialization. A player with a running session is refused by `RemovePlayer` unless you ask for the session to be ended first:

```c++
GAServer->RemovePlayer(TEXT("my_player_id"));          // false while the player has a session
GAServer->RemovePlayer(TEXT("my_player_id"), true);    // ends the session, then removes the player
```

Retention: `SetPlayerRetention(MaxInactiveDays, MaxStoredPlayers)` evicts players without a running session that were last seen too long ago or that exceed the cap (least recently seen first). It is applied on initialization and when players are added; `EvictPlayersInactiveSince(Days)` runs an eviction on demand and returns how many players were removed. Call `SetPlayerRetention` before `InitializeServer` so the stored table is trimmed before it is loaded.

The SDK can also serialize and deserialize players if you keep them elsewhere:

```c++
gameanalytics::PlayerPtr MyPlayer = GAServer->getPlayer(TEXT("my_player_id"));

// serialize a player to json
TSharedPtr<FJsonObject> Json = GAServer->serializePlayer(*MyPlayer);

// and to deserialize
gameanalytics::Player NewPlayer = GAServer->deserializePlayer(Json);
```

#### Player Callbacks

Implement `gameanalytics::PlayerCallbacks` to be told when a player joins for the first time, starts a session or ends one. The callbacks run on the GameAnalytics thread, before the session start event is built, so changes made in `onPlayerJoin` reach that event. They can be set before `InitializeServer`.

```c++
struct FMyCallbacks : public gameanalytics::PlayerCallbacks
{
    void onNewPlayer(gameanalytics::Player& player) override  { /* first session ever */ }
    void onPlayerJoin(gameanalytics::Player& player) override { player.countryCode = "US"; }
    void onPlayerExit(gameanalytics::Player& player) override { UE_LOG(LogTemp, Display, TEXT("played %lld s"), player.getLastSessionLength()); }
};

GAServer->setPlayerCallbacks(std::make_shared<FMyCallbacks>());
```

#### Sending Events

GameAnalytics provides functions for sending both server events and player based events. Design, business, resource, error and progression events exist in both flavours.

##### Server Events

Events for the server are sent just like events from the default GameAnalytics SDK.

```c++
GAServer->AddServerDesignEvent("my:design:event", 100.0);
GAServer->AddServerProgressionEvent(EGAProgressionStatus::complete, TEXT("world1"), TEXT("level3"), TEXT(""), 1500, true);
```

##### Player Events

Player events require the user id (or the `PlayerPtr`) to be passed as an argument. Events for a particular user can only be sent while the player has an active session.

```c++
FString const UserId = TEXT("my_player_id");

// start session for this player; an unknown id is registered on the fly
GAServer->StartPlayerSession(UserId);

// events for a particular user can only be sent while the user has a session active
GAServer->AddPlayerDesignEvent(UserId, TEXT("victory"), 100.0);

// the native overloads take the player pointer and skip the lookup
gameanalytics::PlayerPtr Player = GAServer->getPlayer(UserId);
GAServer->addPlayerBusinessEvent(Player, TEXT("USD"), 499, TEXT("skin"), TEXT("gold_helmet"), TEXT("shop"));

// end the session for the player
GAServer->EndPlayerSession(UserId);
```

#### Per-player Remote Configs and A/B Testing

Every player session start makes an init call for that player, so each player has its own remote configs and A/B test assignment. The configs are cached with the player and restored across restarts; configs with a time window switch on and off at the right moment without another init call.

```c++
if(GAServer->IsPlayerRemoteConfigsReady(UserId))
{
    FString Mode    = GAServer->GetPlayerRemoteConfigsValueAsString(UserId, TEXT("game_mode"), TEXT("classic"));
    int64   Limit   = GAServer->GetPlayerRemoteConfigsValueAsInt(UserId, TEXT("daily_limit"), 10);
    float   Rate    = GAServer->GetPlayerRemoteConfigsValueAsFloat(UserId, TEXT("drop_rate"), 0.1f);
    bool    Flag    = GAServer->GetPlayerRemoteConfigsValueAsBool(UserId, TEXT("new_shop"));
    FString AbId    = GAServer->GetPlayerABTestingId(UserId);
    FString Variant = GAServer->GetPlayerABTestingVariantId(UserId);

    // structured values: nullptr unless the config holds valid json
    TSharedPtr<FJsonValue> Loot = GAServer->getPlayerRemoteConfigsValueAsJSON(UserId, TEXT("loot_table"));
}
```

`GetPlayerRemoteConfigsContentAsString` returns the active configs as a json array of `{"key", "value"}` objects, in the same format as the client SDK.

### Using IAnalyticsProvider

Alternatively, the SDK provides an implementation for [IAnalyticsProvider](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Analytics/Interfaces/IAnalyticsProvider).

#### Initialization

```c++
FGameAnalyticsModule& module = FGameAnalyticsModule::Get();

FAnalyticsProviderConfigurationDelegate delegate;
IAnalyticsProvider* AnalyticsProvider = module.CreateAnalyticsProvider(delegate);
```

For managing players use `FGameAnalyticsModule::Get().GetInstance()` and the same methods as described above for the GameAnalytics object. `IAnalyticsProvider` interface does not provide any appropriate functions to handle players.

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

Calling `StartSession` without attributes uses the game key and secret key from the project settings for the current platform. `EndSession` and `FlushEvents` are no-ops for the server provider.

#### Player Events

To set the active player for all subsequent events sent use:

```c++
AnalyticsProvider->SetUserID(TEXT("my_player_id"));
```

The id must belong to a registered player; an unknown id logs a warning and leaves the provider in server mode.

```c++
// start session for the current player
AnalyticsProvider->RecordEvent(TEXT("session_start"));

// register events
AnalyticsProvider->RecordEvent(TEXT("kill:headshot"), MakeAnalyticsEventAttributeArray(TEXT("value"), 100.0));

// end session for the current user
AnalyticsProvider->RecordEvent(TEXT("session_end"));
```

The provider maps the `IAnalyticsProvider` calls to GameAnalytics events as follows; every call goes to the active player, or to the server when no player is active.

| IAnalyticsProvider call | GameAnalytics event | Attributes read |
|---|---|---|
| `RecordEvent(Name, ...)` | design event | `value` (number) |
| `RecordError(Message, ...)` | error event | `severity`: `debug`, `info`, `warning`, `error` (default) or `critical` |
| `RecordProgress(Type, Hierarchy, ...)` | progression event; `Type` is `start`, `complete` or `fail`, the hierarchy holds up to three levels | `value` (score, sent only when present) |
| `RecordItemPurchase(ItemId, Quantity, Attrs)` | resource event | `flowType` (`sink` or `source`), `currency`, `itemType` |
| `RecordCurrencyPurchase(Currency, Amount, Attrs)` | business event | `itemType`, `itemId`, `cartType` |

The overloads of `RecordItemPurchase` and `RecordCurrencyPurchase` without an attribute array are not supported and only log a message.

#### Server Events

To bypass the active player context you can simply pass `"server_event"` as an attribute to the function.

```c++
AnalyticsProvider->RecordError(TEXT("server error message"),
        MakeAnalyticsEventAttributeArray(TEXT("server_event"), true)
);
```

Alternatively you can just call `SetUserID` with an empty string and the player context will be set to send server events instead. All subsequent events will be sent as server events instead.

```c++
AnalyticsProvider->SetUserID(TEXT(""));
AnalyticsProvider->RecordError(TEXT("server error message"));
```

## Sample

[Sample/](Sample/) holds a small Unreal 5.8 project wired the way a dedicated server would use the plugin: a game instance subsystem that initializes the server and runs player sessions from `PostLogin` to `Logout`, plus `ga.server.*` console commands to exercise every call without clients. See [Sample/README.md](Sample/README.md).

## Logging

The SDK logs under the `LogGameAnalytics` category. `SetEnabledInfoLog` and `SetEnabledVerboseLog` control how much the underlying C++ SDK reports.

## Updating the C++ SDK

The plugin embeds the public headers of the C++ SDK under `GameAnalytics/Source/GameAnalytics/GA-SDK-CPP/GameAnalytics/` and prebuilt static libraries under `GameAnalytics/Source/ThirdParty/GA-SDK-CPP/lib/`. Both come from the `server-side-support` branch of the C++ SDK.

The `Build SDK libraries` GitHub workflow builds the three libraries and collects the headers from a given C++ SDK ref; download its `ga-sdk-cpp-for-unreal` artifact and copy the files over the plugin. To build the macOS library locally from a checkout of the C++ SDK:

```sh
cmake -S gameanalytics-sdk-cpp -B build-mac \
  -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_TARGET_TRIPLET=arm64-osx -DPLATFORM:STRING=osx \
  "-DCMAKE_OSX_ARCHITECTURES=x86_64;arm64" -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DCMAKE_BUILD_TYPE=Release -DGA_BUILD_SAMPLE=OFF
cmake --build build-mac --target GameAnalytics
cp build-mac/Release/libGameAnalytics.a GameAnalytics/Source/ThirdParty/GA-SDK-CPP/lib/Mac/
```

Linux uses clang with libc++ (`python setup.py --platform linux_x64 --compiler clang --cfg Release --build`) and Windows the MSVC 2022 toolset with the dynamic runtime (`python setup.py --platform win64 --cfg Release --build`), matching what Unreal links against.

## License

MIT, see [LICENSE](LICENSE).
