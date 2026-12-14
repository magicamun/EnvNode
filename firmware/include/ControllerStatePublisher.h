#pragma once

#include "ControllerRuntime.h"
#include "IConfigurationService.h"
#include "IMqttService.h"
#include "Logger.h"
#include "MqttTopic.h"

namespace EnvNode {

class ControllerStatePublisher {
public:
    ControllerStatePublisher(
        ILogger& logger,
        IConfigurationService& configurationService,
        IMqttService& mqttService,
        ControllerRuntime& controllerRuntime);

    void loop();

private:
    struct StatusSnapshot {
        RainDetectorRainState rain = RainDetectorRainState::Unknown;
        bool heating = false, dry = false;
        ThresholdReason reason = ThresholdReason::NotStarted;
        time_t start = 0, end = 0, detected = 0;
        uint32_t wettingCount = 0;
        ControllerImplementation implementation = ControllerImplementation::None;
        bool running = false;
        bool targetAvailable = false;
        BlinkPhase phase = BlinkPhase::Stopped;
        bool sourceAvailable = false;
        bool measurementValid = false;
        bool stale = false;
        ThresholdDecision decision = ThresholdDecision::Unknown;
        bool outputPending = false;
        ControllerOperationResult lastResult = ControllerOperationResult::NotRunning;
    };

    static bool sameStatus(const StatusSnapshot& left, const StatusSnapshot& right);
    static String statusPayload(const ControllerRuntimeInfo& info, const StatusSnapshot& snapshot);
    static bool parameterValue(
        const ControllerSlotConfiguration& slot,
        ControllerParameter parameter,
        String& value);

    ILogger& logger_;
    IConfigurationService& configurationService_;
    IMqttService& mqttService_;
    ControllerRuntime& controllerRuntime_;
    bool wasConnected_ = false;
    uint32_t observedCompositionRevision_ = 0;
    bool statusKnown_[MaxControllerSlotCount] = {};
    StatusSnapshot statuses_[MaxControllerSlotCount];
    bool statusPublicationFailureReported_[MaxControllerSlotCount] = {};
    bool parameterKnown_[MaxControllerSlotCount]
        [static_cast<size_t>(ControllerParameter::Count)] = {};
    String parameterValues_[MaxControllerSlotCount]
        [static_cast<size_t>(ControllerParameter::Count)];
};

} // namespace EnvNode
