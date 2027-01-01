// EnvNode: see repository LICENSE.
#include "EnvNodeFirmware.h"
#include "AcquisitionModeSelection.h"
#include "ResetReason.h"
#include "FirmwareBuildInfo.h"
#include "Application.h"
#include "DisplayService.h"
#include "U8g2TextDisplay.h"
#include "PropertyResolver.h"
#include "PropertyPresentationReader.h"
#include "SystemPropertyReader.h"
#include "ValuePropertyReader.h"
#include "ConfigurationService.h"
#include "SerialLogger.h"
#include "WiFiService.h"
#include "WebService.h"
#include "MqttService.h"
#include "TimeService.h"
#include "ArduinoMonotonicClock.h"
#include "MeasurementPublisher.h"
#include "SensorManager.h"
#include "SimulatedTemperatureSensor.h"
#include "SimulatedHumiditySensor.h"
#include "SimulatedPressureSensor.h"
#include "AM2302Sensor.h"
#include "LocaleFormatter.h"
#include "RuntimeManager.h"
#include "OTAService.h"
#include "Sct013Sensor.h"
#include "HardwareResources.h"
#include "SensorImplementationRegistry.h"
#include "SensorSlotConfiguration.h"
#include "SensorFactory.h"
#include "SensorRuntime.h"
#include "HomeAssistantDiscoveryPublisher.h"
#include "MeasurementSnapshotCache.h"
#include "I2CBusManager.h"
#include "ActuatorFactory.h"
#include "ActuatorRuntime.h"
#include "ActuatorMqttAdapter.h"
#include "ActuatorStatePublisher.h"
#include "ControllerFactory.h"
#include "ControllerRuntime.h"
#include "ControllerMqttAdapter.h"
#include "ControllerStatePublisher.h"
#include "MqttMessageRouter.h"
#include "MqttDescriptionPublisher.h"
#include "StructuredLogger.h"
#include "RecentLogStore.h"
#include "NetworkLoggingService.h"
#include "SystemDiagnostics.h"
#include "SystemLogTimeProvider.h"
#include "IdentityEeprom24LC32.h"
#include "BoardIdentityResolver.h"
#include "TargetGpio.h"
#include "ModuleDiscoveryService.h"
#include "HardwareDescriptorStore.h"
#include "ModuleDescriptorProvisioningService.h"
#include "ModuleSafeOutputs.h"
#include "BoostTestController.h"
#include <esp_timer.h>
#include "ModuleActuatorComposer.h"

namespace EnvNode {
namespace {

static ArduinoMonotonicClock monotonicClock;
static SystemLogTimeProvider logTimeProvider(monotonicClock);
static RecentLogStore recentLogStore;
static SerialLogger serialLogSink;
class SystemLogOutputs : public ILogEntrySink {
public:
    void begin(unsigned long baud) override {serialLogSink.begin(baud);}
    void write(const LogEntry& entry) override {serialLogSink.write(entry);enqueueNetworkSystemLog(entry);}
};
static SystemLogOutputs systemLogOutputs;
static StructuredLogger logger(recentLogStore, logTimeProvider, systemLogOutputs);
static ActuatorFactory actuatorFactory(logger);
static ActuatorRuntime actuatorRuntime(actuatorFactory, logger);
static I2CBusManager i2cBusManager(logger, EnvNodeIdentityI2C);
static IdentityEeprom24LC32 boardIdentityEeprom(i2cBusManager, 0x50, EnvNodeIdentityI2C.bus);
static BoardIdentityStore boardIdentityStore(boardIdentityEeprom);
static BoardPortMapStore boardPortMapStore(boardIdentityEeprom);
static BoardIdentityResolver boardIdentityResolver(
    boardIdentityStore, buildFallbackBoardProfileId(), &boardPortMapStore);
static BoardProvisioningService boardProvisioningService(boardIdentityStore, &boardPortMapStore, TargetGpio::HardwareTargetId);
static IdentityEeprom24LC32 slotAModuleEeprom(
    i2cBusManager, ModuleDiscoveryService::SlotAEepromAddress, EnvNodeIdentityI2C.bus);
static IdentityEeprom24LC32 slotBModuleEeprom(
    i2cBusManager, ModuleDiscoveryService::SlotBEepromAddress, EnvNodeIdentityI2C.bus);
static HardwareDescriptorStore slotAHardwareDescriptorStore(slotAModuleEeprom);
static HardwareDescriptorStore slotBHardwareDescriptorStore(slotBModuleEeprom);
static ModuleDiscoveryService moduleDiscoveryService(
    slotAHardwareDescriptorStore, slotBHardwareDescriptorStore);
static BoostTestController boostTestController(moduleDiscoveryService,monotonicClock,logger,
    [](GpioResource gpio,bool enabled) -> bool {
        // Independent one-shot task timer also switches LOW if the app loop is busy.
        static esp_timer_handle_t timeout = nullptr;
        static uint8_t timeoutPin = 0;
        if (timeout) esp_timer_stop(timeout);
        if (!enabled) {digitalWrite(gpio.number,LOW);pinMode(gpio.number,OUTPUT);return true;}
        timeoutPin = gpio.number;
        if (!timeout) {
            esp_timer_create_args_t args = {};
            args.callback = [](void* pin) {digitalWrite(*static_cast<uint8_t*>(pin),LOW);};
            args.arg = &timeoutPin;
            args.dispatch_method = ESP_TIMER_TASK;
            args.name = "boost_test_off";
            if (esp_timer_create(&args,&timeout) != ESP_OK) return false;
        }
        if (esp_timer_start_once(timeout,static_cast<uint64_t>(BoostTestController::DurationMs)*1000) != ESP_OK) return false;
        digitalWrite(gpio.number,HIGH);pinMode(gpio.number,OUTPUT);return true;
    },
    [](GpioResource gpio, bool enabled) -> bool {
        digitalWrite(gpio.number, enabled ? HIGH : LOW);
        pinMode(gpio.number, OUTPUT);
        return true;
    });
static void applySafeModuleOutputs(const ModuleDiscoveryService& discovery) {
    boostTestController.stop();
    boostTestController.updateContinuousSupply(nullptr);
    applyModuleSafeOutputs(discovery, currentBoardProfile(), [](GpioResource gpio) {
        digitalWrite(gpio.number, LOW); // Set latch before enabling output.
        pinMode(gpio.number, OUTPUT);
    });
}
static ModuleDescriptorProvisioningService moduleDescriptorProvisioningService(
    slotAHardwareDescriptorStore, slotBHardwareDescriptorStore,
    moduleDiscoveryService, applySafeModuleOutputs);
static ModuleActuatorComposer moduleActuatorComposer;
static ConfigurationService configurationService(&logger);
static ValueRuntime valueRuntime(configurationService);
static WiFiService wifiService(logger, configurationService);
static TimeService timeService(logger, configurationService, wifiService);
static MqttService mqttService(logger, configurationService, wifiService);
static ActuatorMqttAdapter actuatorMqttAdapter(
    logger, configurationService, mqttService, actuatorRuntime);
static ActuatorStatePublisher actuatorStatePublisher(
    logger, configurationService, mqttService, actuatorRuntime);
static MeasurementSnapshotCache measurementSnapshotCache;
static MeasurementPublisher measurementPublisher(configurationService, timeService, mqttService);
static SensorManager sensorManager(
    timeService,
    monotonicClock,
    measurementPublisher,
    measurementSnapshotCache);
static ControllerFactory controllerFactory(
    measurementSnapshotCache, actuatorRuntime, monotonicClock, logger, &valueRuntime, &sensorManager);
static ControllerRuntime controllerRuntime(controllerFactory, logger, &timeService);
static SensorFactory firstSensorFactory(monotonicClock, i2cBusManager, logger, &configurationService, &timeService, &measurementSnapshotCache, &moduleDiscoveryService);
static SensorFactory secondSensorFactory(monotonicClock, i2cBusManager, logger, &configurationService, &timeService, &measurementSnapshotCache, &moduleDiscoveryService);
static SensorRuntime sensorRuntime(
    configurationService,
    firstSensorFactory,
    secondSensorFactory,
    sensorManager, measurementSnapshotCache, monotonicClock);
static LocaleFormatter localeFormatter(configurationService);
static RuntimeManager runtimeManager(
    logger, &sensorRuntime, &actuatorRuntime, &controllerRuntime);
static ControllerMqttAdapter controllerMqttAdapter(
    logger, configurationService, mqttService, controllerRuntime, runtimeManager);
static ValueMqttAdapter valueMqttAdapter(logger, configurationService, mqttService, valueRuntime);
static ValueStatePublisher valueStatePublisher(logger, configurationService, mqttService, valueRuntime);
static MqttMessageRouter mqttMessageRouter(
    mqttService, actuatorMqttAdapter, controllerMqttAdapter, &valueMqttAdapter);
static ControllerStatePublisher controllerStatePublisher(
    logger, configurationService, mqttService, controllerRuntime);
static MqttDescriptionPublisher mqttDescriptionPublisher(
    logger, configurationService, mqttService, monotonicClock);
static SystemPropertyReader timeProperties(timeService, localeFormatter, FirmwareBuildInfo::SemanticVersion, FirmwareBuildInfo::BuildNumber, FirmwareBuildInfo::GitCommit, FirmwareBuildInfo::GitBranch, FirmwareBuildInfo::CompactIdentity, &configurationService, &wifiService);
static HomeAssistantDiscoveryPublisher homeAssistantDiscoveryPublisher(
    logger,
    configurationService,
    mqttService,
    sensorManager,
    actuatorRuntime, &timeProperties);
static ValuePropertyReader valueProperties(valueRuntime);
static PropertyResolver displayProperties(sensorManager, measurementSnapshotCache, actuatorRuntime, controllerRuntime, &timeProperties, &valueProperties, &localeFormatter);
static PropertyPresentationReader presentedDisplayProperties(displayProperties, configurationService.getConfiguration().presentation, &configurationService.getConfiguration().locale);
static U8g2TextDisplay oled(i2cBusManager, logger);
static U8g2TextDisplay secondOled(i2cBusManager, logger);
static DisplayService displayService(configurationService.getConfiguration().display,
    presentedDisplayProperties, oled, monotonicClock, logger, &secondOled);
#if ENVNODE_SCT_MODE == ENVNODE_SCT_DMA_MODE
class SctUploadGuard final : public IOTAUploadGuard {
public:
    bool pauseForUpload() override { return EspSctInput::pauseForUpload(); }
    void resumeAfterUploadFailure() override { EspSctInput::resumeAfterUploadFailure(); }
};
static SctUploadGuard sctUploadGuard;
static OTAService otaService(logger, runtimeManager, &sctUploadGuard);
#else
static OTAService otaService(logger, runtimeManager);
#endif
static WebService webService(logger, configurationService, valueRuntime, wifiService, mqttService, timeService, localeFormatter, sensorManager, actuatorRuntime, controllerRuntime, measurementSnapshotCache, recentLogStore, homeAssistantDiscoveryPublisher, runtimeManager, otaService, i2cBusManager, boardIdentityResolver.resolution(), boardProvisioningService, moduleDiscoveryService, moduleDescriptorProvisioningService, &boostTestController);
static Application app(logger, configurationService, wifiService, webService, mqttService, timeService, sensorManager, actuatorRuntime, controllerRuntime, runtimeManager, homeAssistantDiscoveryPublisher, mqttMessageRouter, actuatorMqttAdapter, actuatorStatePublisher, controllerMqttAdapter, controllerStatePublisher, mqttDescriptionPublisher, displayService, valueMqttAdapter, valueStatePublisher);
static bool provisioningStarted = false;
static bool normalRuntimeStarted = false;

} // namespace

void setupEnvNodeFirmware() {
    measurementPublisher.setPressureReductionStatusResolver(&sensorManager);
    configurationService.setActuatorResolver(&actuatorRuntime);
    logger.begin(115200);
    delay(500);
    i2cBusManager.beginIdentityBus();
    const BoardIdentityResolution& identityResolution = boardIdentityResolver.resolve();
    logger.infof(
        "Board identity source=%s status=%s profile=%u revision=%u.%u serial=%s",
        boardIdentitySourceName(identityResolution.source),
        boardIdentityStatusName(identityResolution.recordStatus),
        static_cast<unsigned int>(identityResolution.identity.profileId),
        identityResolution.identity.revision.major,
        identityResolution.identity.revision.minor,
        identityResolution.identity.serialNumber.value);
    logger.infof("Board port map status=%s",boardPortMapStatusName(identityResolution.portMapStatus));
    if (boardIdentityResolver.portMap() && identityResolution.portMapStatus == BoardPortMapStatus::Valid) {
        const auto& minimum = boardIdentityResolver.portMap()->minimumFirmware;
        logger.infof("Board port map minimum firmware=%u.%u.%u runtime=%s",
            minimum.major, minimum.minor, minimum.patch,
            identityResolution.normalRuntimeAllowed ? "allowed" : "blocked");
    }
    if (identityResolution.source == BoardIdentitySource::Provisioning) {
        logger.warn("Board provisioning required at /hardware. Normal runtime disabled until restart.");
        configurationService.loadConfiguration();
        logTimeProvider.setTimezoneReady(timeService.applyTimezone());
        wifiService.begin();
        webService.begin();
        provisioningStarted = true;
        return;
    }
    if (!identityResolution.normalRuntimeAllowed
        || !(boardIdentityResolver.portMap() ? selectCurrentBoardPortMap(*boardIdentityResolver.portMap())
            : selectCurrentBoardProfile(identityResolution.identity.profileId, identityResolution.identity.revision))) {
        logger.error("Board identity unsupported; normal runtime initialization stopped");
        return;
    }

    i2cBusManager.begin();
    moduleDiscoveryService.scan();
    applySafeModuleOutputs(moduleDiscoveryService);
    i2cBusManager.scanAll();
    for (size_t index = 0; index < ModuleDiscoveryService::SlotCount; ++index) {
        const ModuleSlot slot = static_cast<ModuleSlot>(index);
        const ModuleDiscoveryResult* module = moduleDiscoveryService.result(slot);
        if (module == nullptr) {
            logger.errorf("Module discovery returned no result for slot=%s",
                moduleSlotName(slot));
            continue;
        }
        if (module->source == ModuleDiscoverySource::Descriptor) {
            logger.infof(
                "Module slot=%s address=0x%02X source=%s store=%s descriptor=%s type=%.*s name=%.*s compatibility=%s",
                moduleSlotName(slot), module->eepromAddress,
                moduleDiscoverySourceName(module->source),
                hardwareDescriptorStoreStatusName(module->descriptorStoreStatus),
                hardwareDescriptorDecodeStatusName(module->descriptorStatus),
                static_cast<int>(module->descriptorTypeId.size),
                module->descriptorTypeId.data == nullptr ? "" : module->descriptorTypeId.data,
                static_cast<int>(module->descriptorName.size),
                module->descriptorName.data == nullptr ? "" : module->descriptorName.data,
                hardwareDescriptorCompatibilityStatusName(module->descriptorCompatibility));
        } else {
            logger.infof(
                "Module slot=%s address=0x%02X source=%s store=%s",
                moduleSlotName(slot), module->eepromAddress,
                moduleDiscoverySourceName(module->source),
                hardwareDescriptorStoreStatusName(module->descriptorStoreStatus));
        }
    }
    auto moduleOccupancy = [](const HardwareResourceAssignment& hardware) {
        return moduleDiscoveryService.ownsHardware(hardware);
    };
    configurationService.setModuleHardwareResolver(moduleOccupancy);
    actuatorRuntime.setModuleHardwareResolver(moduleOccupancy);
    configurationService.loadConfiguration();
    logTimeProvider.setTimezoneReady(timeService.applyTimezone());
    valueRuntime.begin();
    const Configuration& configuration = configurationService.getConfiguration();
    moduleActuatorComposer.compose(
        moduleDiscoveryService, currentBoardProfile(), configuration.sensorSlots);
    if (!actuatorRuntime.configureAutomaticActuators(
            moduleActuatorComposer.definitions(), moduleActuatorComposer.count())) {
        logger.error("Automatic module actuator configuration failed");
    }
    size_t activeSensorCount = 0;
    const char* sensorFailureReason = nullptr;
    const bool sensorsInitialized = sensorRuntime.initialize(
        activeSensorCount, sensorFailureReason);
    app.setup(true);
    beginNetworkLogging(configuration,logTimeProvider,recentLogStore);
    if (!sensorsInitialized) {
        logger.errorf("Sensor runtime initialization failed: %s",
            sensorFailureReason == nullptr ? "unknown failure" : sensorFailureReason);
    }

    if (wasBrownoutReset()) {
        logger.warn("Automatic probe supply inhibited after brownout");
    }
    normalRuntimeStarted = true;
}

void loopEnvNodeFirmware() {
    if (provisioningStarted) {
        wifiService.loop();
        webService.loop();
        return;
    }
    if (normalRuntimeStarted) {
        const uint32_t applicationStartUs=micros();
        static const bool allowProbeSupply = !wasBrownoutReset();
        boostTestController.updateContinuousSupply(allowProbeSupply && !otaService.busy() && !otaService.firmwareStaged()
            ? configurationService.getConfiguration().sensorSlots : nullptr);
        boostTestController.service();
        app.loop();
        boostTestController.service();
        serviceNetworkLogging(configurationService.getConfiguration(),micros()-applicationStartUs);
        serviceSystemDiagnostics();
    }
}

} // namespace EnvNode
