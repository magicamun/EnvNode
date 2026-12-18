// EnvNode: see repository LICENSE.
#include "testing/PhysicalFixture.h"
#include "testing/TestRunner.h"
struct MeasurementIo : IDiagnosticIo {
    DiagnosticPath p{{0,0},-1,0,false};int low=0,high=2273,reads=0,releases=0;bool active=false;
    void selectDiagnostic(const DiagnosticPath& path) override {p=path;active=true;}
    void releaseDiagnostic() override {active=false;++releases;}
    uint16_t sampleDiagnostic() override {++reads;return p.high?high:low;}
};
void test_physical_measurement_classifies_only_observed_levels() {
    for(int high : {0,150,400,799,800,1500,2273,3800,4095}) {
        uint32_t now=0;MeasurementIo io;io.high=high;PhysicalFixture fixture(io,[&](){return now;});
        TEST_ASSERT_TRUE(fixture.select(Pigtail::Module,2,1));
        TEST_ASSERT_EQUAL(1,io.p.output.device);TEST_ASSERT_EQUAL(6,io.p.output.channel);
        TEST_ASSERT_EQUAL(0,io.p.inputDevice);TEST_ASSERT_EQUAL(7,io.p.inputChannel);
        bool connected=false;auto sample=ITestFixture::Sample::Busy;
        for(now=0;now<500&&sample==ITestFixture::Sample::Busy;now+=2)sample=fixture.read(connected);
        const bool valid=high<=200||(high>=800&&high<=3800);
        TEST_ASSERT_EQUAL(unsigned(valid?ITestFixture::Sample::Ready:ITestFixture::Sample::Error),unsigned(sample));
        TEST_ASSERT_EQUAL(high>=800&&high<=3800,connected);
        TEST_ASSERT_EQUAL(high,fixture.readings().high);TEST_ASSERT_FALSE(io.active);
        MeasurementTrace trace;TEST_ASSERT_TRUE(fixture.trace(trace));
        TEST_ASSERT_EQUAL(8,trace.lowCount);TEST_ASSERT_EQUAL(8,trace.highCount);
        TEST_ASSERT_EQUAL(high,trace.high[7]);
        TEST_ASSERT_EQUAL(unsigned(valid?MeasurementReason::None:MeasurementReason::HighAmbiguous),unsigned(trace.reason));
    }
}
void test_physical_low_fault_timeout_invalid_and_release() {
    uint32_t now=0;MeasurementIo io;PhysicalFixture fixture(io,[&](){return now;});
    TEST_ASSERT_FALSE(fixture.select(Pigtail::Gpio,5,1));TEST_ASSERT_EQUAL(0,io.reads);
    TEST_ASSERT_TRUE(fixture.select(Pigtail::I2c,1,40));
    TEST_ASSERT_EQUAL(0,io.p.output.device);TEST_ASSERT_EQUAL(7,io.p.output.channel);
    TEST_ASSERT_EQUAL(2,io.p.inputDevice);TEST_ASSERT_EQUAL(14,io.p.inputChannel);
    bool connected=false;fixture.read(connected);TEST_ASSERT_EQUAL(0,io.reads);
    io.low=300;auto sample=ITestFixture::Sample::Busy;
    for(now=0;now<500&&sample==ITestFixture::Sample::Busy;now+=2)sample=fixture.read(connected);
    TEST_ASSERT_EQUAL(unsigned(ITestFixture::Sample::Error),unsigned(sample));TEST_ASSERT_FALSE(io.active);
    MeasurementTrace trace;fixture.trace(trace);TEST_ASSERT_EQUAL(8,trace.lowCount);TEST_ASSERT_EQUAL(0,trace.highCount);
    TEST_ASSERT_EQUAL(300,trace.low[0]);TEST_ASSERT_EQUAL(unsigned(MeasurementReason::LowNotLow),unsigned(trace.reason));
    io.low=0;now=1000;fixture.select(Pigtail::Gpio,1,1);now=1500;
    TEST_ASSERT_EQUAL(unsigned(ITestFixture::Sample::Error),unsigned(fixture.read(connected)));TEST_ASSERT_FALSE(io.active);
    fixture.trace(trace);TEST_ASSERT_EQUAL(unsigned(MeasurementReason::Timeout),unsigned(trace.reason));
    TEST_ASSERT_EQUAL(0,trace.lowCount);TEST_ASSERT_EQUAL(0,trace.highCount);
    fixture.select(Pigtail::Gpio,1,1);fixture.release();TEST_ASSERT_FALSE(io.active);
    TEST_ASSERT_EQUAL(unsigned(ITestFixture::Sample::Error),unsigned(fixture.read(connected)));
}
void test_selectable_fixture_does_not_drive_at_boot_or_keep_old_outputs() {
    uint32_t now=0;MeasurementIo io;PhysicalFixture real(io,[&](){return now;});
    class Sim : public ITestFixture {public:unsigned releases=0;bool select(Pigtail,uint8_t,uint8_t)override{return true;}
        Sample read(bool& c)override{c=true;return Sample::Ready;}void release()override{++releases;}} sim;
    SelectableFixture choice(sim,&real,false);TEST_ASSERT_EQUAL(0,io.releases);TEST_ASSERT_FALSE(choice.simulated());
    choice.select(Pigtail::Gpio,1,1);TEST_ASSERT_TRUE(io.active);
    choice.setSimulation(true);TEST_ASSERT_FALSE(io.active);TEST_ASSERT_TRUE(choice.simulated());
    TEST_ASSERT_EQUAL(1,io.releases);choice.setSimulation(false);TEST_ASSERT_EQUAL(1,sim.releases);
    SelectableFixture unavailable(sim);TEST_ASSERT_FALSE(unavailable.setSimulation(false));
}
void test_real_driver_runs_a_complete_40_input_matrix_without_using_expectations() {
    struct BoardIo : IDiagnosticIo {
        DiagnosticPath path{{0,0},-1,0,false};bool active=false,broken=false;
        void selectDiagnostic(const DiagnosticPath& p)override{path=p;active=true;}
        void releaseDiagnostic()override{active=false;}
        uint16_t sampleDiagnostic()override{
            if(!active||!path.high||path.output.device!=0)return 0;
            // Independently specified synthetic wiring, including two diode-level paths.
            const int devices[]={2,2,0,0},channels[]={14,13,7,6};
            const int contact=int(path.output.channel)-8;
            if(contact<0||contact>3||(broken&&contact==0))return 0;
            return path.inputDevice==devices[contact]&&path.inputChannel==channels[contact]?(contact<2?1500:2273):0;
        }
    } io;
    SocketContact socket[MaxInputs];for(size_t i=0;i<MaxInputs;++i)socket[i]={uint8_t(i+1),"synthetic",0,0};
    Contact contacts[]={{1,"gnd",0,0,1ULL<<39},{2,"rail",0,0,1ULL<<38},{3,"a",0,0,1ULL},{4,"b",0,0,2ULL}};
    Connector connector{"J",Pigtail::Gpio,4,contacts};
    BoardDefinition board{"synthetic","Synthetic","0.1","0.1",socket,&connector,1,40};
    uint32_t now=0;PhysicalFixture fixture(io,[&](){return now;});TestRunner runner(fixture);
    TEST_ASSERT_TRUE(runner.load(board));TEST_ASSERT_TRUE(runner.start(now));
    for(;now<90000&&runner.phase()==Phase::Running;now+=2)runner.tick(now);
    TEST_ASSERT_EQUAL(160,runner.completed());TEST_ASSERT_EQUAL(Verdict::Incomplete,runner.verdict(0));TEST_ASSERT_FALSE(io.active);
    io.broken=true;TEST_ASSERT_TRUE(runner.start(now));
    for(uint32_t end=now+90000;now<end&&runner.phase()==Phase::Running;now+=2)runner.tick(now);
    TEST_ASSERT_EQUAL(Verdict::Failed,runner.verdict(0));TEST_ASSERT_EQUAL(Result::Open,runner.result(39));
    TEST_ASSERT_FALSE(io.active);
}
void test_real_driver_rejects_boundary_crossing_samples_and_survives_clock_wrap() {
    struct Noisy : MeasurementIo {
        uint16_t sampleDiagnostic()override{++reads;return p.high?(reads%2?400:2200):0;}
    } io;
    uint32_t now=0xffffff00;PhysicalFixture fixture(io,[&](){return now;});
    TEST_ASSERT_TRUE(fixture.select(Pigtail::Gpio,1,1));bool connected=false;auto sample=ITestFixture::Sample::Busy;
    for(unsigned i=0;i<250&&sample==ITestFixture::Sample::Busy;++i){now+=2;sample=fixture.read(connected);}
    TEST_ASSERT_EQUAL(unsigned(ITestFixture::Sample::Error),unsigned(sample));TEST_ASSERT_FALSE(connected);TEST_ASSERT_FALSE(io.active);
}
void test_controller02_input_selftest_drives_tp2_with_output_muxes_disabled() {
    struct DirectIo : IDiagnosticIo {
        DiagnosticPath path{{0,0},-1,0,false};bool active=false;unsigned switches=0;
        void selectDiagnostic(const DiagnosticPath& p)override {path=p;active=true;++switches;TEST_ASSERT_EQUAL(255,p.output.device);}
        uint16_t sampleDiagnostic()override{return path.high&&path.inputDevice==1&&path.inputChannel==1?2370:0;}
        void releaseDiagnostic()override{active=false;}
    } io;
    FixtureSelection selection;selection.selectCode(3);GuidedSelfTest test(io,&selection);
    TEST_ASSERT_EQUAL(0,io.switches);TEST_ASSERT_TRUE(test.start(22+14,0,100));
    for(unsigned now=0;now<10000&&test.running();now+=2)test.tick(now);
    TEST_ASSERT_FALSE(test.running());TEST_ASSERT_FALSE(io.active);
    TEST_ASSERT_EQUAL(unsigned(SelfTestVerdict::Passed),unsigned(test.result(22+14).verdict));
    TEST_ASSERT_EQUAL(2370,test.result(22+14).high);
}

void test_s3_all_70_bridges_and_isolation_paths() {
    FixtureSelection selection;
    TEST_ASSERT_TRUE(selection.selectCode(4));
    TEST_ASSERT_EQUAL_STRING("controller-0.2",selection.controller().id);
    TEST_ASSERT_EQUAL_STRING("esp32-s3-devkitc-0.1",selection.adapter().id);
    const auto& fixture=selection.definition();
    TEST_ASSERT_EQUAL(46,fixture.inputCount);
    struct Bridge : IDiagnosticIo {
        DiagnosticPath path{{0,0},-1,0,false};
        bool input=false,active=false;
        MuxAddress expected{};
        unsigned visits[3][16]={};
        void selectDiagnostic(const DiagnosticPath& p) override {
            active=true; path=p;
            if(input) TEST_ASSERT_EQUAL(255,p.output.device);
            if(p.inputDevice>=0 && p.high) {
                TEST_ASSERT_TRUE(p.inputDevice<3 && p.inputChannel<16);
                ++visits[p.inputDevice][p.inputChannel];
            }
        }
        void releaseDiagnostic() override { active=false; }
        uint16_t sampleDiagnostic() override {
            if(!path.high)return 0;
            const bool hit=input ? path.inputDevice==expected.device && path.inputChannel==expected.channel
                                 : path.output.device==expected.device && path.output.channel==expected.channel;
            return hit ? 2100 : 0;
        }
    };
    for(size_t i=0;i<70;++i) {
        Bridge io;
        GuidedSelfTest test(io,&selection);
        TEST_ASSERT_EQUAL(70,test.count());
        TEST_ASSERT_FALSE(test.start(70,0));
        io.input=i>=22 && i<68;
        if(i>=66 && i<68) io.expected={2,uint8_t(i==66?0:15)};
        else if(io.input) {
            // J3 runs down the left side, then up the right side.
            const unsigned row=i<44?i-22:65-i;
            io.expected={uint8_t(row/8),uint8_t(i<44?7-row%8:8+row%8)};
        } else if(i>=68) io.expected={0,uint8_t(i==68?0:15)};
        else io.expected=GuidedSelfTest::output(i,fixture);
        TEST_ASSERT_TRUE(test.start(i,0,100));
        finish(test);
        TEST_ASSERT_FALSE(io.active);
        TEST_ASSERT_EQUAL(unsigned(SelfTestVerdict::Passed),unsigned(test.result(i).verdict));
        TEST_ASSERT_EQUAL((io.input?46:24)*8,test.result(i).isolationTotalSamples);
        if(io.input) for(unsigned d=0;d<3;++d)for(unsigned ch=0;ch<16;++ch)
            TEST_ASSERT_EQUAL(d==2 && (ch==1 || ch==14)?0:1,io.visits[d][ch]);
    }
}
