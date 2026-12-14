#include "MqttService.h"
#include <WiFiClient.h>
#include <PubSubClient.h>
#include <Arduino.h>

namespace EnvNode {

static WiFiClient espClient;
static PubSubClient client(espClient);
MqttService* MqttService::instance_ = nullptr;

MqttService::MqttService(ILogger& logger, IConfigurationService& configurationService, IWiFiService& wifiService)
    : logger_(logger)
    , configurationService_(configurationService)
    , wifiService_(wifiService) {
    instance_ = this;
}

void MqttService::begin() {
    if (state_ != State::Uninitialized) return;
    state_ = State::WaitingForWiFi;
    client.setKeepAlive(60);
    client.setCallback(receiveMessage);
    if (!client.setBufferSize(16384)) {
        logger_.error("MQTT packet buffer allocation failed");
    }
}

void MqttService::loop() {
    // If not connected to WiFi, wait
    if (!wifiService_.connected()) {
        if (state_ != State::WaitingForWiFi) {
            logStateTransition(State::WaitingForWiFi);
        }
        return;
    }

    // Ensure MQTT server configured
    const Configuration& cfg = configurationService_.getConfiguration();
    if (cfg.mqtt.server.isEmpty()) {
        // nothing to do until configured
        return;
    }

    if (client.connected()) {
        if (state_ != State::Connected) {
            logStateTransition(State::Connected);
        }
        client.loop();
        return;
    }

    // Not connected: try to connect based on state and timing
    if (state_ == State::WaitingForWiFi || state_ == State::Reconnecting || state_ == State::Uninitialized) {
        attemptConnect();
        return;
    }

    if (state_ == State::Connecting) {
        if (client.connect("")) {
            logStateTransition(State::Connected);
            return;
        }
        // fall through to schedule reconnect
        logStateTransition(State::Reconnecting);
        lastAttemptMs_ = millis();
        return;
    }
}

void MqttService::attemptConnect() {
    unsigned long now = millis();
    if (now - lastAttemptMs_ < ReconnectIntervalMs) return;

    const Configuration& cfg = configurationService_.getConfiguration();
    String clientId = String("EnvNode-") + (cfg.device.name.isEmpty() ? "Device" : cfg.device.name);
    clientId.replace(' ', '-');

    client.setServer(cfg.mqtt.server.c_str(), cfg.mqtt.port);
    logStateTransition(State::Connecting);
    logger_.debugf("Connecting to MQTT broker %s:%u user=%s client_id=%s password_length=%u",
                    cfg.mqtt.server.c_str(), cfg.mqtt.port,
                    cfg.mqtt.username.c_str(), clientId.c_str(),
                    static_cast<unsigned int>(cfg.mqtt.password.length()));
    // PubSubClient::connect is synchronous; keep it bounded and infrequent
    if (client.connect(clientId.c_str(), cfg.mqtt.username.c_str(), cfg.mqtt.password.c_str())) {
        logStateTransition(State::Connected);
    } else {
        int mqttState = client.state();
        if (!connectionFailureReported_) {
            logger_.warnf("MQTT connect failed: state=%d broker=%s port=%u user=%s client_id=%s password_length=%u; retry pending",
                            mqttState, cfg.mqtt.server.c_str(), cfg.mqtt.port,
                            cfg.mqtt.username.c_str(), clientId.c_str(),
                            static_cast<unsigned int>(cfg.mqtt.password.length()));
            connectionFailureReported_ = true;
        }
        logStateTransition(State::Reconnecting);
        lastAttemptMs_ = now;
    }
}

void MqttService::logStateTransition(State next) {
    if (next == state_) return;
    switch (next) {
        case State::WaitingForWiFi:
            logger_.warn("MQTT waiting for WiFi");
            break;
        case State::Connecting:
            if (connectionFailureReported_) {
                logger_.debug("MQTT connection retry started");
            } else {
                logger_.info("MQTT connecting to broker");
            }
            break;
        case State::Connected:
            logger_.info("MQTT connected");
            connectionFailureReported_ = false;
            break;
        case State::Reconnecting:
            if (!connectionFailureReported_) logger_.warn("MQTT reconnecting");
            break;
        case State::Uninitialized:
            break;
    }
    state_ = next;
}

bool MqttService::connected() const {
    return client.connected();
}

bool MqttService::publish(const char* topic, const char* payload, bool retained) {
    if (!client.connected()) {
        return false;
    }

    // Device discovery with multiple controllers can exceed the receive buffer.
    // PubSubClient encodes the remaining length with a 16-bit intermediate.
    const size_t length = strlen(payload);
    const size_t variableHeader = 2 + strlen(topic);
    if (variableHeader + MQTT_MAX_HEADER_SIZE > client.getBufferSize()
            || length + variableHeader > UINT16_MAX) return false;
    if (length + variableHeader + MQTT_MAX_HEADER_SIZE <= client.getBufferSize())
        return client.publish(topic, payload, retained);
    if (!client.beginPublish(topic, length, retained)
            || client.write(reinterpret_cast<const uint8_t*>(payload), length) != length
            || !client.endPublish()) {
        // A truncated publish must not be followed by another packet on this stream.
        espClient.stop();
        return false;
    }
    return true;
}

bool MqttService::subscribe(const char* topic) {
    return client.connected() && topic != nullptr && client.subscribe(topic);
}

void MqttService::setMessageHandler(IMqttMessageHandler* handler) {
    messageHandler_ = handler;
}

void MqttService::receiveMessage(
    char* topic,
    uint8_t* payload,
    unsigned int length) {
    if (instance_ == nullptr || instance_->messageHandler_ == nullptr) return;
    instance_->messageHandler_->handleMqttMessage(topic, payload, length);
}

} // namespace EnvNode
