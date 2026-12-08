# Streamer plugin fork

Fork of the SA-MP/open.mp streamer plugin used by the PMS server. C++17, built with CMake (`build/`, Release). Source in `src/`, Pawn include `streamer.inc`.

## Rules

- Pawn-visible behaviour (return values, logged errors, what players see) changes only as a deliberate, agreed bug fix. Refactors must give identical results in the equivalence tests below.
- No code comments unless something is genuinely unclear from the code. No em dashes.
- Source files use LF line endings; keep them when editing from scripts (write in binary mode).
- Commit subjects: plain English, no emoji, no AI attribution.

## Shared helpers (reuse before adding code)

Item lookup and lifecycle, `src/utility/item-lookup.h`:
- `ItemContainer<STREAMER_TYPE_*>`: per type container, id field, grid insertion and destroy function. Add new per type knowledge here instead of a new `switch (type)`.
- `forEachViewer(&Player::internalObjects, id, callback(Player &, int internalId))` for every "players who see this item" loop; `forEachPlayerWithLanguage` adds a language filter.
- Actors are global per world, not per player: `forEachInternalActor(actor, callback(int &internalId, int worldId))` walks their internal actors, `findActorByInternalId` maps an internal ID back, `setActorPosition(actor, position, recreate)` moves one and reassigns its cell. Actors never stream to NPCs, so the bench cannot reach their internal paths.
- `findPlayer(id)` returns `Player *` or `nullptr`; `findItem<Type>(id)` returns a reference to the `Shared*` in the container or an empty one. Start with `if (!item) return ...;` instead of nesting the whole function under `if (it != end())`.
- `withItem<Types...>`, `withAnyItem`, `withStreamedItem`, `withCallbackItem` dispatch a runtime type to a generic lambda; `finishItemLookup` logs an invalid type.
- `isValidItem<Type>`, `destroyItem<Type>`, `canCreateItem<Type>`, `newItem<Type>(amx)`, `registerItem<Type>(item)` cover `IsValid*`, `Destroy*` and the start and end of every `Create*` native.

Item fields, `src/utility/misc.h` and `amx.h`:
- `setItemFilters` (single world, interior, player and area values) and `convertArraysToItemFilters` (the `*Ex` arrays); areas have no area filter, so their overloads take three.
- `isItemStatic`/`setItemStatic` for the static stream distance toggle; `setItemStreamDistance` (keeps static and attach boosted distances), `ensureAnyWorld` (pickups and actors fall back to world -1), `isItemInWorld`.
- Areas: `setAreaRadius`, `updateAreaSize` (rectangle, cuboid, polygon), `isPlanarArea`, `getAreaCentre`.
- Area natives (`natives/areas.cpp`): `getAreaComparableDistance` and `storeOrderedAreas` for every "areas sorted by distance" result, `forEachAreaAtPoint` for grid point lookups, `attachArea`/`detachArea` for the attach natives.
- Updates to viewers: `sendObjectPosition`, `sendObjectRotation`, `sendTextLabelText`, `sendInternalActorsPosition`, `sendInternalActorsHealth`, `recreateInternalActors`, `recreatePlayerPickups`, `Streaming::recreateForViewers<Traits>`. Prefer a direct send over recreating the item when the client supports it.
- Texts per language: `getTextLabelTextForLanguage`, `getMaterialTextForLanguage`, `sendTextLabelText` (all viewers), `sendTextLabelLanguageText` and `sendObjectMaterialLanguageText` (viewers of one language), `sendObjectMaterialText`, `sendPlayerMaterialText` (one `SetPlayerObjectMaterialText` call).
- Strings to and from Pawn: `convertNativeStringToString`, `convertStringToNativeString`; never call `amx_GetAddr`/`amx_SetString` directly.
- Per player settings with a global fallback (`get`/`setChunkTickRate`, `MaxVisibleItems`, `RadiusMultiplier` in `misc.cpp`): one `*Setting(Player &, int type)` accessor per setting, returning `nullptr` for types without a per player value; `findPlayerSetting`/`setPlayerSetting` do the rest. Setting a type without a per player value for one connected player returns 0 and never falls back to the global value.
- Native parameters: `readVector2(params, first)`/`readVector3(params, first)` for consecutive float coordinates; `isValidStreamerType(type)` (`common.h`) for any `STREAMER_TYPE_*` range check.
- Moving objects: `hasMoveRotation`, `restartObjectMove` (after the position or target changes), `restartObjectMoveRotation` (after the rotation changes).
- `setTextLabelAttachment`, `setObjectPosition`, `extendAttachedObjectStreamDistance`, `restoreObjectStreamDistance`, `createInternalActor`, `findPlayerInternalActor`.

Manipulation natives (`src/manipulation/`):
- `reportError(native, error)` logs `InvalidData`, `InvalidId`, `InvalidType`.
- Fields shared by several item types go through `getCommon*Data`/`setCommon*Data`; per type blocks keep only their own fields.
- `E_STREAMER_*` axis triples are consecutive enum values, so `X`/`Y`/`Z` style fields share one `case` and index with `data - FirstAxis`.
- Array data: `withArrayData` picks the container (`areas`, `extras`, `interiors`, `players`, `worlds`, custom keys); `ArrayDataAccess` says whether a custom key is created and whether the world -1 fallback runs.

## Testing

Equivalence tests live in `C:\Users\krzys\Desktop\Różne\streamer-bench` (outside the repo).

- Build: copy `src` into the scratch build tree and run `cmake --build build --config Release`; warnings `C4*` must stay at zero.
- `run-win.ps1 -Amx <script>.amx -Streamer <dll> -Label <label>` runs a local open.mp server with NPCs and copies the results next to the dlls.
- `verify-manip.amx` (`gamemode/verify-manip.pwn`) calls every manipulation, create, `*Ex`, `IsValid` and `Destroy` native for every item kind and writes `manip-<label>.txt` plus the server log (`out-<label>.txt`). Compare two runs with the scratch `manip_diff.py`; a refactor must give 0 differing lines and no log differences. The visibility of objects attached to vehicles varies between identical runs and is ignored.
- `verify-mut.amx` / `verify-mut-nochunk.amx` compare what 110 NPCs see under random mutations (`compare.py`). Pickups and labels must not differ; objects (about 35 to 60 rows) and area enters (up to about 56) differ by noise.
- When comparing against an older commit, extract it with `tar -m`, otherwise the old file dates stop MSBuild from rebuilding.
