# GameAnalytics server sample

A minimal Unreal project that shows how a dedicated server uses the GameAnalytics server plugin. There is no gameplay; the point is the wiring in two files:

- [GAServerSampleSubsystem](GAServerSample/Source/GAServerSample/GAServerSampleSubsystem.cpp): a game instance subsystem that configures and initializes the server once, registers players and runs their sessions, sends player and server events, reads per-player remote configs and reacts to the SDK's player callbacks.
- [GAServerSampleGameMode](GAServerSample/Source/GAServerSample/GAServerSampleGameMode.cpp): forwards `PostLogin` / `Logout` to the subsystem, so a player's analytics session matches their connection, and reports the match as a server progression event.

## Setup

1. Copy the plugin into the project (it lives at the repository root; rerun after changing it):

   ```sh
   ./Sample/link_plugin.sh        # macOS / Linux
   Sample\link_plugin.bat         # Windows
   ```

2. Put your keys in `GAServerSample/Config/DefaultGame.ini` under `[GameAnalyticsServerSample]`. The file ships with the SDK's public test keys, so it runs as is.

3. Open `GAServerSample.uproject` with Unreal 5.8 (generate project files first if you prefer an IDE) and build the editor target. The non-editor `GAServerSample` target builds with launcher engines; the `GAServerSampleServer` target needs an engine built from source.

## Trying it out

Start a PIE session with *Play As Dedicated Server* (or run a packaged build with `-server -log`). The subsystem initializes the SDK when the game instance starts and logs how many players were restored from the previous run. Each client that connects is registered and gets a session from `PostLogin` to `Logout`.

Without clients, drive the same code from the console. Type `ga.server` to list the commands:

| Command | What it exercises |
|---|---|
| `ga.server.Login player_1 Alice` | register if unknown, start the session, read the `welcome_bonus` remote config |
| `ga.server.Design player_1 kill:headshot 1` | player design event (use `server` as the id for a server event) |
| `ga.server.Buy player_1 skin gold_helmet 499` | player business event |
| `ga.server.Match start arena` / `ga.server.Match end arena 600` | server progression events with score |
| `ga.server.Configs player_1` | the player's active remote configs and A/B assignment |
| `ga.server.Info player_1` | session count, playtime, last seen, serialized player |
| `ga.server.Logout player_1` | end the session (the exit callback logs the session length) |
| `ga.server.RemovePlayer player_1 1` | remove the player, ending a running session first |
| `ga.server.Evict 30` | drop players without a session not seen for 30 days |

Restart the PIE session and run `ga.server.Info player_1`: the player comes back from the SDK's database with its session count and cached remote configs.

Info and verbose logging of the SDK itself are toggled in the same ini section; the SDK logs under `LogGameAnalytics`, the sample under `LogGAServerSample`.
