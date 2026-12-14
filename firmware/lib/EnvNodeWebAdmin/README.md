# EnvNodeWebAdmin

Shared administration route modules used by EnvNode and the testboard application.

NetworkWebRoutes registers GET /network and POST /network/save. It requires only INetworkSettings, IWiFiService, IWebPagePresenter, INetworkSaveObserver and WebHost. The settings service owns validation/persistence. The observer reports the outcome to the application, which retains its existing RuntimeManager action and result-page wording. Existing password-checkbox semantics and form fields are preserved.

LogWebRoutes registers GET /logs and GET /logs/data. It uses the same page presenter, WebHost and IRecentLogReader. LogWebView retains its HTML/JSON output and refresh script. Offline JSON requests retain their 503 response; setup-AP requests remain available.

Page providers and referenced services must outlive the HTTP server. Locale is read from the presenter for each request. The modules have no SensorManager, ActuatorRuntime, ControllerRuntime, RuntimeManager or complete Configuration dependency.

The unchanged translation catalog/rendering lives in EnvNodeWeb, including existing EnvNode text IDs. JsonWriter lives in EnvNodeBaseConfiguration so configuration backup and MQTT consumers do not acquire an HTTP dependency. Existing include names remain available.

EnvNode-owned files follow the repository LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).

FirmwareWebRoutes owns `/firmware`, `/firmware/upload`, `/restart` and
`/factory-reset`. The application supplies build metadata, a configuration-reset
callback and localized number formatting. It does not expose its full
configuration or runtime manager to this library. Explicit restart flushes the
HTTP response before execution; successful OTA upload only stages the image.

HardwareProvisioningWebRoutes owns GET `/hardware` plus the existing hardware/
device aliases for board-identity and module-descriptor writes. It uses
IProvisioningAdministration for profile metadata and writes; a separate callback
renders the application-owned read-only hardware inventory. The shared identity
library generates and verifies instance UUIDs during provisioning.

EnvNode keeps active-board/profile policy, module discovery and compatibility
checks. Its small provisioning route object is created on the heap at web startup
to avoid overflowing the ESP32 static DRAM segment; allocation failure is logged
and leaves the remaining web routes running. `sendWebResult` in EnvNodeWeb keeps
the common escaped success/error response identical across application, firmware
and provisioning routes.

CommonSettingsWebRoutes owns `/time`, `/time/save`, `/device` and `/device/save`.
It depends on IBaseSettings, ITimeService, LocaleFormatter, page/header presenters
and callbacks for save outcomes and application-specific device-page sections.
The application retains restart decisions, persistence and extra device fields.
The timezone catalog is streamed in bounded chunks as before, with identical
options/custom-value handling. Offline/header-render failures keep their 503
responses. The original setter order and short-circuit failure behavior remain.

`ProvisioningWebOptions` preserves the EnvNode defaults (local target, module
forms/routes enabled). The tester selects an external target and disables module
provisioning routes/forms. External success returns without a restart form or
active-runtime-profile wording. An optional availability callback guards the
hardware page and board-write aliases before any overview or write callback;
the tester uses it to reject provisioning during an active connector test.

Revision-aware forms post `boardProfileKey` (for example `2:0.9`). Exact revision
lookup uses the compatible interface extension. Legacy `boardProfileId` requests
retain their original revision; ambiguous keys and unsupported revisions are
rejected before storage. External targets without a valid identity start with a
required empty selection instead of assuming a manufacturing revision.

## OTA device compatibility

Starting with EnvNode 0.9.1 and Tester 0.19.1, the first multipart file block
must contain a recognized 16-byte target descriptor at offset 288 in the ESP32
image. The export step checks the linker placement. Reject unknown and truncated
identifiers before Update.write. To switch between EnvNode and Tester, the
user must confirm the selected target. The form sends switchTo before the
file in the same multipart request. The device checks the target against
the uploaded bytes. Confirmation is never persisted. This prevents accidental swaps
and does not authenticate the publisher. The running firmware enforces the
check, so verify the target manually on the first upgrade. Use USB to install
older unmarked firmware.

The firmware page uses XMLHttpRequest upload progress on the existing multipart
route. The browser estimates file bytes from the fraction of the full request
sent. Only a successful device response marked `data-ota-result="staged"`
confirms verification. A lost response leaves the outcome unknown. Check the
firmware status before retrying. Run `node test/browser/firmware_upload_test.cjs`
from firmware to exercise the client logic with simulated transport events.
