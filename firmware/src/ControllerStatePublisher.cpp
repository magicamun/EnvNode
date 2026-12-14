#include "ControllerStatePublisher.h"

#include <cstdio>
#include "ControllerPropertyReader.h"

#include "MqttTopic.h"

namespace EnvNode {
namespace {

time_t eventTime(const ControllerEventTimestamp& event) {
    return event.occurred && event.hasTimestamp ? event.timestamp : 0;
}

String timestampJson(time_t value) {
    tm utc{};
    char text[24];
    if (!value || !gmtime_r(&value, &utc)
        || !strftime(text, sizeof(text), "\"%Y-%m-%dT%H:%M:%SZ\"", &utc)) return "null";
    return text;
}

const char* phaseName(BlinkPhase phase) {
    switch (phase) {
        case BlinkPhase::WaitingForTarget: return "waiting_for_target";
        case BlinkPhase::On: return "on";
        case BlinkPhase::Off: return "off";
        case BlinkPhase::Stopped: return "stopped";
        default: return "stopped";
    }
}

const char* resultName(ControllerOperationResult result) {
    switch (result) {
        case ControllerOperationResult::Completed: return "completed";
        case ControllerOperationResult::NoAction: return "no_action";
        case ControllerOperationResult::TargetUnavailable: return "target_unavailable";
        case ControllerOperationResult::ActuatorOperationFailed: return "actuator_operation_failed";
        case ControllerOperationResult::InvalidConfiguration: return "invalid_configuration";
        case ControllerOperationResult::NotRunning: return "not_running";
        case ControllerOperationResult::ControllerNotFound: return "controller_not_found";
        default: return "unknown";
    }
}

const char* decisionName(ThresholdDecision decision) {
    switch (decision) {
        case ThresholdDecision::On: return "on";
        case ThresholdDecision::Off: return "off";
        case ThresholdDecision::Unknown:
        default: return "unknown";
    }
}

String compactFloat(float value) {
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%.9g", static_cast<double>(value));
    return String(buffer);
}

} // namespace

ControllerStatePublisher::ControllerStatePublisher(
    ILogger& logger,
    IConfigurationService& configurationService,
    IMqttService& mqttService,
    ControllerRuntime& controllerRuntime)
    : logger_(logger)
    , configurationService_(configurationService)
    , mqttService_(mqttService)
    , controllerRuntime_(controllerRuntime) {
}

void ControllerStatePublisher::loop() {
    if (!mqttService_.connected()) {
        wasConnected_ = false;
        return;
    }
    const uint32_t compositionRevision = controllerRuntime_.compositionRevision();
    const bool forcePublish = !wasConnected_
        || observedCompositionRevision_ != compositionRevision;
    wasConnected_ = true;
    observedCompositionRevision_ = compositionRevision;
    const Configuration& configuration = configurationService_.getConfiguration();

    bool active[MaxControllerSlotCount] = {};
    for (size_t index = 0; index < controllerRuntime_.runtimeCount(); ++index) {
        ControllerRuntimeInfo info;
        if (!controllerRuntime_.runtimeInfo(index, info)
            || !isValidControllerId(info.id)
            || info.id > MaxControllerSlotCount) continue;
        const size_t slotIndex = info.id - 1;
        active[slotIndex] = true;
        StatusSnapshot current;
        current.implementation = info.implementation;
        current.running = info.running;
        current.targetAvailable = info.targetAvailable;
        current.phase = info.blinkPhase;
        current.rain = info.rainDetector.rain;
        current.heating = info.rainDetector.heating;
        current.dry = info.rainDetector.dry;
        current.wettingCount = info.rainWettingCount;
        current.sourceAvailable = info.sourceAvailable;
        current.measurementValid = info.implementation == ControllerImplementation::RainDetector
            ? info.rainDetector.valid : info.latestMeasurementValid;
        current.stale = info.latestSnapshotStale;
        current.decision = info.thresholdDecision;
        if (info.implementation == ControllerImplementation::Threshold) {
            if (const auto* provider = controllerRuntime_.reasonProvider(info.id)) {
                current.reason = provider->reason();
            }
        }
        current.start = eventTime(info.rainStart);
        current.end = eventTime(info.rainEnd);
        current.detected = eventTime(info.rainEndDetected);
        current.outputPending = info.outputApplicationPending;
        current.lastResult = info.lastOperationResult;
        if (!forcePublish && statusKnown_[slotIndex]
            && sameStatus(statuses_[slotIndex], current)) continue;
        const String topic = mqttControllerStatusTopic(configuration.device.name, info.id);
        const String payload = statusPayload(info, current);
        if (mqttService_.publish(topic.c_str(), payload.c_str(), true)) {
            statusKnown_[slotIndex] = true;
            statuses_[slotIndex] = current;
            if (statusPublicationFailureReported_[slotIndex]) {
                logger_.infof("MQTT Controller %u status publication recovered",
                    static_cast<unsigned int>(info.id));
                statusPublicationFailureReported_[slotIndex] = false;
            }
        } else {
            if (!statusPublicationFailureReported_[slotIndex]) {
                logger_.warnf("MQTT Controller %u status publish failed; retry pending",
                    static_cast<unsigned int>(info.id));
                statusPublicationFailureReported_[slotIndex] = true;
            }
        }
    }
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        const ControllerId id = static_cast<ControllerId>(index + 1);
        if (!active[index]) statusPublicationFailureReported_[index] = false;
        if (statusKnown_[index] && !active[index]) {
            const String topic = mqttControllerStatusTopic(configuration.device.name, id);
            if (mqttService_.publish(topic.c_str(), "", true)) statusKnown_[index] = false;
        }

        const ControllerSlotConfiguration& slot = configuration.controllerSlots[index];
        for (uint8_t parameterValueIndex = 0;
             parameterValueIndex < static_cast<uint8_t>(ControllerParameter::Count);
             ++parameterValueIndex) {
            const ControllerParameter parameter =
                static_cast<ControllerParameter>(parameterValueIndex);
            String value;
            const bool supported = parameterValue(slot, parameter, value);
            if (supported
                && (forcePublish
                    || !parameterKnown_[index][parameterValueIndex]
                    || parameterValues_[index][parameterValueIndex] != value)) {
                const String topic = mqttControllerParameterTopic(
                    configuration.device.name, id, parameter);
                if (mqttService_.publish(topic.c_str(), value.c_str(), true)) {
                    parameterValues_[index][parameterValueIndex] = value;
                    parameterKnown_[index][parameterValueIndex] = true;
                }
            } else if (!supported && parameterKnown_[index][parameterValueIndex]) {
                const String topic = mqttControllerParameterTopic(
                    configuration.device.name, id, parameter);
                if (mqttService_.publish(topic.c_str(), "", true)) {
                    parameterKnown_[index][parameterValueIndex] = false;
                    parameterValues_[index][parameterValueIndex] = String();
                }
            }
        }
    }
}

bool ControllerStatePublisher::sameStatus(
    const StatusSnapshot& left,
    const StatusSnapshot& right) {
    return left.reason == right.reason && left.start == right.start
        && left.end == right.end && left.detected == right.detected
        && left.wettingCount == right.wettingCount && left.rain == right.rain && left.heating == right.heating && left.dry == right.dry
        && left.implementation == right.implementation
        && left.running == right.running
        && left.targetAvailable == right.targetAvailable
        && left.phase == right.phase
        && left.sourceAvailable == right.sourceAvailable
        && left.measurementValid == right.measurementValid
        && left.stale == right.stale
        && left.decision == right.decision
        && left.outputPending == right.outputPending
        && left.lastResult == right.lastResult;
}

String ControllerStatePublisher::statusPayload(const ControllerRuntimeInfo& info, const StatusSnapshot& snapshot) {
    if (info.implementation == ControllerImplementation::RainDetector) {
        return String("{\"running\":") + (info.running?"true":"false")
            + ",\"rain_start\":" + timestampJson(snapshot.start)
            + ",\"rain_end\":" + timestampJson(snapshot.end)
            + ",\"rain_end_detected\":" + timestampJson(snapshot.detected)
            + ",\"heater_percent\":" + (info.rainDetector.heating ? "100" : "0")
            + ",\"wetting_count\":" + String(info.rainWettingCount)
            + ",\"rain\":\"" + rainDetectorRainStateName(info.rainDetector.rain)
            + "\",\"valid\":" + (info.rainDetector.valid?"true":"false")
            + ",\"heating\":" + (info.rainDetector.heating?"true":"false")
            + ",\"dry\":" + (info.rainDetector.dry?"true":"false")
            + ",\"target_available\":" + (info.targetAvailable?"true":"false")
            + ",\"last_result\":\"" + resultName(info.lastOperationResult) + "\"}";
    }
    if (info.implementation == ControllerImplementation::Selector) {
        return String("{\"running\":") + (info.running ? "true" : "false")
            + ",\"decision\":\"" + decisionName(snapshot.decision)
            + "\",\"holding\":" + (info.thresholdDecision == ThresholdDecision::Unknown ? "true" : "false")
            + ",\"target_available\":" + (info.targetAvailable ? "true" : "false")
            + ",\"output_pending\":" + (info.outputApplicationPending ? "true" : "false")
            + ",\"last_result\":\"" + resultName(info.lastOperationResult) + "\"}";
    }
    if (info.implementation == ControllerImplementation::Threshold) {
        return String("{\"running\":") + (info.running ? "true" : "false")
            + ",\"reason\":\"" + ControllerPropertyReader::reasonCode(snapshot.reason) + "\""
            + ",\"source_available\":" + (info.sourceAvailable ? "true" : "false")
            + ",\"measurement_valid\":" + (info.latestMeasurementValid ? "true" : "false")
            + ",\"stale\":" + (info.latestSnapshotStale ? "true" : "false")
            + ",\"decision\":\"" + decisionName(snapshot.decision)
            + "\",\"target_available\":" + (info.targetAvailable ? "true" : "false")
            + ",\"output_pending\":" + (info.outputApplicationPending ? "true" : "false")
            + ",\"last_result\":\"" + resultName(info.lastOperationResult) + "\"}";
    }
    return String("{\"running\":") + (info.running ? "true" : "false")
        + ",\"phase\":\"" + phaseName(info.blinkPhase)
        + "\",\"target_available\":" + (info.targetAvailable ? "true" : "false")
        + ",\"last_result\":\"" + resultName(info.lastOperationResult) + "\"}";
}

bool ControllerStatePublisher::parameterValue(
    const ControllerSlotConfiguration& slot,
    ControllerParameter parameter,
    String& value) {
    if (slot.implementation == ControllerImplementation::RainDetector) {
        const auto& config=slot.implementationConfiguration.rainDetector.policy;
        switch(parameter) {
            case ControllerParameter::RainEdgeMs: value=String(config.edgeMs); return true;
            case ControllerParameter::RainDropHz: value=String(config.dropHz); return true;
            case ControllerParameter::RainDropPermille: value=String(config.dropPermille); return true;
            case ControllerParameter::RainEndSeconds: value=String(config.endSeconds); return true;
            case ControllerParameter::RainDryHz: value=String(config.dryHz); return true;
            case ControllerParameter::RainHysteresisHz: value=String(config.hysteresisHz); return true;
            case ControllerParameter::RainDrySeconds: value=String(config.drySeconds); return true;
            default: return false;
        }
    }
    if (slot.implementation == ControllerImplementation::Blink) {
        if (parameter == ControllerParameter::OnDurationMs) {
            value = String(slot.implementationConfiguration.blink.onDurationMs);
            return true;
        }
        if (parameter == ControllerParameter::OffDurationMs) {
            value = String(slot.implementationConfiguration.blink.offDurationMs);
            return true;
        }
        return false;
    }
    if (slot.implementation == ControllerImplementation::Threshold) {
        const ThresholdControllerConfiguration& threshold =
            slot.implementationConfiguration.threshold;
        if (parameter == ControllerParameter::OnThreshold) {
            value = compactFloat(threshold.onThreshold);
            return true;
        }
        if (parameter == ControllerParameter::OffThreshold) {
            value = compactFloat(threshold.offThreshold);
            return true;
        }
        if (parameter == ControllerParameter::MaxMeasurementAgeMs) {
            value = String(threshold.maxMeasurementAgeMs);
            return true;
        }
        if (parameter == ControllerParameter::ThresholdDirection) {
            value = thresholdDirectionStableName(threshold.direction);
            return true;
        }
    }
    return false;
}

} // namespace EnvNode
