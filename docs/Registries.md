# Registries and dependencies

A [manifest](GameManifests.md) defines one launch scope. Its registry contains games owned by the root and every manifest it imports, including transitive dependencies. The same local name can mean different games in different packs. The caller names the owner explicitly, so directory order and import order cannot decide which game wins.

[Scenario entries](Scenarios.md) contribute the resolved mission signature and catalog data to the game registry. Changes to starting positions, seat roles or resolved types can change the registry required of peers.

## Try the examples

Use a built editor or set `RTS_ARCHIVE` to a fresh [package](Packaging.md). Run one command at a time.

| Command | Result |
| --- | --- |
| `bash play.sh manifest AllianceKit NorthPack.Arena Ridge` | PolarField on Ridge |
| `bash play.sh manifest AllianceKit SouthPack.Arena Ridge` | CinderField on Ridge |
| `bash play.sh manifest AllianceKit NorthPack.PolarField` | PolarField's default Patrol entry |
| `bash play.sh manifest AllianceKit` | IronFront's default Defense entry |
| `bash play.sh host-manifest AllianceKit AllianceKit.Battle Duel` | Listen server running CrownCrossing |

The first URL is `/Engine/Maps/Entry?RTSManifest=AllianceKit?RTSGame=NorthPack.Arena?RTSEntry=Ridge`. The authority logs the root, registry ID and resolved game. Presentation and campaign travel use the canonical game ID. Existing unqualified game IDs such as `PolarField` still work. A local alias such as `Arena` always needs its owner prefix.

## Author a pack

1. Create a manifest in `/Game/Manifests` and list the games it owns under **Game Ids**. Choose a locally owned canonical ID for **Default Game**.
2. Under **Bindings** add a **Local Id** and **Game Id**. NorthPack binds Arena to PolarField. SouthPack binds Arena to CinderField. Each pair of names uses the usual [ID rules](GameManifests.md#author-a-manifest). The dot is reserved for the separator.
3. Add both packs as dependencies of the root. AllianceKit owns IronFront, binds Battle to it and requires revision 1 or higher of both packs. Give the root its own revision.
4. Save all assets and run content validation. Look for unknown imports, insufficient revisions, dependency cycles and collisions. Check the host and client logs after a fresh cook.

Each manifest can add up to 64 bindings. A binding must point directly to one of its owner's games. It cannot shadow an existing local name or canonical ID in that owner, even with different letter case. Every owned game also registers as `Owner.GameId`. Shared transitive imports are visited once. Two owners in the same graph cannot claim the same backing game. The underlying game, strategy and mission assets still use their existing catalog IDs.

## Multiplayer compatibility

Start the host above. From a second instance use `bash play.sh join` or `bash play.sh join-manifest AllianceKit 127.0.0.1`. Use the host's address for a separate machine. For a negative check, use `bash play.sh join-manifest NorthPack 127.0.0.1`. The server should report `RTS registry rejected incompatible peer` before allocating a seat.

A normal client advertises fingerprints for valid roots with at least one hostable entry, including imported games. Standalone-only roots such as `TIFCore` do not count toward the login URL limit. With more than 20 eligible roots, select one explicitly with `join-manifest` or append `?RTSJoinManifest=AllianceKit` to the host address. The explicit mode offers only that registry. An unrelated installed pack does not change a root fingerprint. A manifest host rejects a missing, malformed or mismatched offer during PreLogin. Older clients need updating for manifest hosts. Direct game hosts retain the previous login behavior.

The registry fingerprint uses sorted lowercase UTF-8 records and a format marker. It covers root identity, manifest schema and revisions, runtime versions, import edges and minimum revisions, defaults, bindings, [non-default system settings](Systems.md), game IDs, game schema, theme IDs and entry targets, maps and access. [Catalog rules](Rules.md) contribute normalized conditions, production requirements, study definitions and the victory binding. [Order bindings](Orders.md) add catalog ID, order ID, verb and building key. [Composed entities](EntityComposition.md) contribute capability IDs, kinds, keys, effective statistics and production settings. Composed catalogs and explicit resource catalogs contribute labels, opening balances, limits and effective prices. [Conversion extensions](Extensions.md) contribute provider IDs, revisions, command IDs and compiled rates. Campaigns contribute additional resource definitions and carry limits. An import minimum controls local resolution. Peers must agree on the actual resolved revisions too. Bump the owning manifest revision when changing gameplay data behind an unchanged target ID. Display labels, asset paths and referenced file bytes are outside this comparison. This is a compatibility checksum. It cannot authenticate clients or prove installation integrity.

## Regression evidence

Run `bash regression.sh architecture` with a current Development archive. `RTS.Foundation.Registries` checks swapped imports, case, collisions, unknown scopes, ownership, revisions and peer offers. [The network stage](../Tests/Regression/full/registries.sh) checks rejection followed by normal admission and snapshot agreement. [The comparison stage](PresentationIntegration.md) checks both scoped Ridge launches in the editor and package against the original state hashes. The example assets are tracked. To regenerate missing examples only, run the Registries editor automation test with `-RTSCreateRegistries`.
