// EnvNode-owned: see repository LICENSE.
#include "Dac7571Actuator.h"
#include "IDiagnosticRecorder.h"
namespace EnvNode {
Dac7571Actuator::Dac7571Actuator(const HardwareResourceAssignment& h,
    II2CBusProvider& buses, ILogger& logger, ActuatorId id)
    :hardware_(h),buses_(buses),logger_(logger),id_(id) {}
ActuatorOperationResult Dac7571Actuator::begin() {
    initialized_=false;
    if(!dac7571ResourceSupported(hardware_) || BoardCapabilities::current().validate(
        HardwareInterfaceKind::I2C,hardware_,GpioCapability::None)!=HardwareResourceValidationResult::Valid)
        return ActuatorOperationResult::InvalidHardwareResource;
    // Always write zero, even when the DAC remained powered across an ESP reset.
    const auto result=write(ActuatorLevel::off(),"begin");
    initialized_=result==ActuatorOperationResult::Completed;
    return result;
}
ActuatorOperationResult Dac7571Actuator::setLevel(ActuatorLevel level) {
    if(!initialized_)return ActuatorOperationResult::NotInitialized;
    // Skip only acknowledged unchanged values. After any failed write the
    // output is uncertain, even if the next request equals the old setpoint.
    if(level==level_ && lastWriteSucceeded_)return ActuatorOperationResult::Completed;
    return write(level,"set");
}
ActuatorOperationResult Dac7571Actuator::setState(OnOffState state) {
    return setLevel(state==OnOffState::On?ActuatorLevel::full():ActuatorLevel::off());
}
OnOffState Dac7571Actuator::state() const {
    return level_.percent()?OnOffState::On:OnOffState::Off;
}
ActuatorOperationResult Dac7571Actuator::shutdown() {
    if(!initialized_)return ActuatorOperationResult::Completed;
    const auto result=write(ActuatorLevel::off(),"shutdown");
    if(result==ActuatorOperationResult::Completed)initialized_=false;
    return result; // A failed zero write must never claim that heating is off.
}
ActuatorOperationResult Dac7571Actuator::write(ActuatorLevel requested,const char* action) {
    const uint16_t code=dac7571CodeForLevel(requested);
    auto* wire=buses_.wire(hardware_.i2c.bus);
    uint8_t error=255;
    if(wire) {
        const uint8_t bytes[]={static_cast<uint8_t>((code>>8)&0x0f),static_cast<uint8_t>(code&0xff)};
        wire->beginTransmission(hardware_.i2c.address);
        const bool complete=wire->write(bytes,sizeof(bytes))==sizeof(bytes);
        error=wire->endTransmission();
        if(!complete && !error)error=254;
    }
    lastWriteSucceeded_=error==0;
    if(!error)level_=requested;
    else logger_.errorf("DAC7571 I2C write failed: bus=%u address=0x%02X code=%u error=%u; physical output unconfirmed",
        static_cast<unsigned>(hardware_.i2c.bus),hardware_.i2c.address,code,error);
    auto& recorder=diagnosticRecorder();
    const DiagnosticSource source(DiagnosticSourceKind::Actuator,id_);
    if(recorder.enabled(source)) {
        DiagnosticEvent event("actuator_output");
        event.integer("requested_percent",requested.percent());
        event.integer("output_percent",level_.percent()); // last acknowledged setpoint
        event.integer("requested_code",code);
        event.integer("i2c_result",error);
        event.text("action",action);
        event.integer("i2c_address",hardware_.i2c.address);
        (void)recorder.record(source,event);
    }
    return error?ActuatorOperationResult::HardwareFailure:ActuatorOperationResult::Completed;
}
}
