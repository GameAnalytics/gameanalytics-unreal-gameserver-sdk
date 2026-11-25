# Changelog

## 5.6.0

Synced with the `server-side-support` branch of the C++ SDK (1b27818).

### Added

- Players are persisted in the SDK's sqlite database and restored by `InitializeServer`; `SavePlayer` / `SaveAllPlayers` write direct field changes.
- `SetPlayerRetention(MaxInactiveDays, MaxStoredPlayers)` and `EvictPlayersInactiveSince(Days)`.
- `RemovePlayer(UserId, bEndSession)` ends a running session before removing the player instead of refusing.
- Per-player remote configs and A/B testing: `IsPlayerRemoteConfigsReady`, `GetPlayerRemoteConfigsContentAsString`, `GetPlayerRemoteConfigsValueAsString/Int/Bool/Float`, `getPlayerRemoteConfigsValueAsJSON`, `GetPlayerABTestingId`, `GetPlayerABTestingVariantId`.
- Blueprint access to player data: `SetPlayerCountryCode`, `SetPlayerPlatform`, `SetPlayerDevice`, `SetPlayerHardware`, `SetPlayerConnectionType`, `SetPlayerCustomDimension01..03`, `SetPlayerCustomFields`, `GetPlayerSessionCount`, `GetPlayerTotalPlaytime`, `GetPlayerLastSeen`, `IsPlayerActive`, `GetPlayerCount`.
- `AddPlayer(UserId, ExtUserId)` takes the external id; `AddServerProgressionEvent` takes `SendScore`.
- `setNumPlayersHint` and `setPlayerCallbacks` may be called before `InitializeServer`.
- `Build SDK libraries` workflow that rebuilds the embedded static libraries from a C++ SDK ref.
- `Sample/GAServerSample`: dedicated-server style sample project with console commands for every server call.

### Changed

- Players are handed out as `gameanalytics::PlayerPtr` (shared pointer); `getPlayer` / `findPlayer` return `nullptr` for unknown ids and never throw. The player event overloads take a `PlayerPtr`.
- `InitializeServer` initializes through the server instance so the stored players are loaded.
- Server events go through the server instance (`AddServerProgressionEvent` honors `SendScore`).
- macOS library is a universal (x86_64 + arm64) build with a macOS 13 deployment target; the module links the Metal frameworks the SDK's GPU detection needs.

### Fixed

- `AddPlayer(UserId)` from Blueprints registered a player with an empty id (the id was parsed as player json).
- `IAnalyticsProvider::SetUserID` never kept the active player, so every event was sent as a server event.
- `IAnalyticsProvider::RecordProgress` dropped the score; it is sent when a `value` attribute is present.
