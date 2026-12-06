// EnvNode-owned: see repository LICENSE.
#pragma once
#include "Dac7571Protocol.h"
#include "ILevelActuator.h"
#include "II2CBusProvider.h"
#include "Logger.h"
#include "ActuatorId.h"
namespace EnvNode {
// Level is DAC voltage/current-setpoint percentage, NOT heater power percentage.
class Dac7571Actuator : public ILevelActuator {
public:
    Dac7571Actuator(const HardwareResourceAssignment&, II2CBusProvider&, ILogger&,
        ActuatorId = InvalidActuatorId);
    ActuatorOperationResult begin() override;
    ActuatorOperationResult shutdown() override;
    ActuatorOperationResult setState(OnOffState) override;
    OnOffState state() const override;
    ActuatorOperationResult setLevel(ActuatorLevel) override;
    ActuatorLevel level() const override { return level_; }
    bool initialized() const override { return initialized_; }
private:
    ActuatorOperationResult write(ActuatorLevel, const char* action);
    HardwareResourceAssignment hardware_;
    II2CBusProvider& buses_;
    ILogger& logger_;
    ActuatorId id_;
    ActuatorLevel level_=ActuatorLevel::off(); // last acknowledged command, not feedback
    bool initialized_=false;
    bool lastWriteSucceeded_=false;
};
}
