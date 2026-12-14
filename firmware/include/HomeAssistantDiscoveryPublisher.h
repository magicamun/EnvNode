#pragma once

#include <Arduino.h>
#include <vector>
#include <array>

#include "IConfigurationService.h"
#include "IMqttService.h"
#include "ActuatorRuntime.h"
#include "SensorManager.h"
#include "Logger.h"
#include "IDiscoveryPublisher.h"
#include "IPropertyReader.h"

namespace EnvNode {

class HomeAssistantDiscoveryPublisher : public IDiscoveryPublisher {
public:
    HomeAssistantDiscoveryPublisher(
        ILogger& logger,
        IConfigurationService& configurationService,
        IMqttService& mqttService,
        SensorManager& sensorManager,
        ActuatorRuntime& actuatorRuntime,
        const IPropertyReader* system = nullptr);

    void loop() override;
    DiscoveryRepublishResult republish() override;
    size_t lastPayloadSize() const;
    size_t lastEntityCount() const;

private:
    using ControllerTypes = std::array<ControllerImplementation, MaxControllerSlotCount>;
    static constexpr uint32_t RetryIntervalMs = 10000;

    String stableDeviceId() const;
    String discoveryTopic() const;
    uint32_t discoverySignature(
        uint32_t* sensorComponentMasks,
        uint8_t* actuatorPlatforms,
        ControllerTypes& controllers) const;
    bool publishDiscovery(
        const uint32_t* sensorComponentMasks,
        const uint8_t* actuatorPlatforms,
        const ControllerTypes& controllers,
        bool logPublication = true);
    bool publishPayload(const String& payload);
    String buildPayload(
        const uint32_t* sensorComponentMasks,
        const uint32_t* sensorRemovalMasks,
        const uint8_t* actuatorPlatforms,
        const uint8_t* actuatorRemovalPlatforms,
        const ControllerTypes& controllers,
        const ControllerTypes& removedControllers,
        const std::vector<ValueId>& removedValues,
        size_t& entityCount) const;

    ILogger& logger_;
    IConfigurationService& configurationService_;
    IMqttService& mqttService_;
    SensorManager& sensorManager_;
    ActuatorRuntime& actuatorRuntime_;
    const IPropertyReader* system_;
    void publishSystemStatus(bool force);
    uint32_t lastSystemMs_ = 0;
    String lastSystemPayload_;
    bool wasConnected_ = false;
    bool clearedAfterBoot_ = false;
    uint32_t publishedSignature_ = 0;
    uint32_t lastAttemptMs_ = 0;
    uint32_t publishedComponentMasks_[MaxSensorCount] = {};
    uint8_t publishedActuatorPlatforms_[MaxActuatorSlotCount] = {};
    ControllerTypes publishedControllers_{};
    std::vector<ValueId> publishedValues_;
    size_t lastPayloadSize_ = 0;
    size_t lastEntityCount_ = 0;
    bool publicationFailureReported_ = false;
};

} // namespace EnvNode
