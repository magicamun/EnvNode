<!-- EnvNode – see repository LICENSE. -->
# Tester profile v2

The tester requests `https://docs.envnode.de/assets/testboard/v2/catalog.cbor`.
Keep the v1 directory available for older clients. Both catalogs currently
contain eight boards, the maximum per catalog. Adding a ninth requires a
catalog selection or capacity change. Never truncate the list silently.

Run `python3 scripts/generate_hardware_profiles.py --check` from firmware.
The generator combines the hardware record with exactly one assignment in
`testboard/measurement-policies.json`. The built-in definitions and v2 CBOR
use the same plan. Preserve existing published IDs and content hashes.

The catalog is [2, entries] with the v1 entry layout. A v2 profile has the
same first 13 fields as v1 except for version 2, then one array

    [1, boardId, identityRevision, pcbRevision, policyId, sourceAlias,
     [[from, to, reverseSource], ...]]

Algorithm 1 accepts one to three directed paths. The optional alias is an
empty string or a net tied to the common forward source. Each forward drive
must conduct to the target. Each reverse drive must block to the original
source. Both contacts must pass all direct connections in their expected
masks. Only completed connectors supply reverse evidence. Reverse conduction
overrides blocking. Missing coverage or evidence prevents an overall pass.

HTTPS authenticates the catalog. The transport checks the downloaded profile
against the catalog SHA-256 before decoding. Known revisions must also match
the local wiring and plan. A v1 file has no independent rules and can only
reuse an electrically matching local plan. Online refresh requires v2.

Only the newest revision per boardProfileId is embedded, including its
rules and compressed image. Numeric identity and PCB revision order selects
Sense Uno 0.5 for the Weather family and Flex Duo 0.11 for the Mini family.
The tester lists these first and always uses their local definitions.

All six earlier revisions need the v2 catalog and a full profile download.
The browser loads the matching SVG from the same directory. Active and
prepared downloads live only in RAM. A failed download leaves the existing
selection intact. Never substitute another revision. After restart only the
two current boards are available until the network and catalog are ready.

Run `pio test -e testboard_native` and `pio run -e testboard` before release.
Simulation does not replace physical acceptance of the directed paths.
