// EnvNode: see repository LICENSE.
#include <unity.h>
#include <zlib.h>
#include <string>

static std::string inflateDefinition(const std::string& body) {
    z_stream stream{};
    std::string output(65536, 0);
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(body.data()));
    stream.avail_in = body.size();
    stream.next_out = reinterpret_cast<Bytef*>(&output[0]);
    stream.avail_out = output.size();
    if (inflateInit2(&stream, 16 + MAX_WBITS) != Z_OK) return {};
    const int result = inflate(&stream, Z_FINISH);
    inflateEnd(&stream);
    if (result != Z_STREAM_END) return {};
    output.resize(stream.total_out);
    return output;
}
#include <cstring>
#include "HistoricalBoards.h"
using Historical::reference;
static const EnvNode::Testing::BoardDefinition& weatherBoard() { return Historical::WeatherBoard; }
static const EnvNode::Testing::BoardDefinition& miniBoard() { return Historical::MiniBoard; }
#include "TestBoardSettings.h"
#include "TestBoardRestart.h"
#include "TestBoardWeb.h"
#include "RecentLogStore.h"
#include "Update.h"
#include "testing/TestWebRoutes.h"
#include "testing/FixtureRouting.h"
#include <vector>
#include <algorithm>
using namespace EnvNode::Testing;
using namespace EnvNode;
UpdateClass Update;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t n) { return n; }
struct Logger : ILogger {
    void begin(unsigned long) override {}
    void println(const char*) override {}
    void printf(const char*, ...) override {}
};
struct Wifi : IWiFiService {
    void begin() override {} void loop() override {}
    bool connected() const override { return false; }
    bool inSetupAccessPointMode() const override { return true; }
    String ipAddress() const override { return "192.168.4.1"; }
    String hostname() const override { return "EnvNode-Testboard"; }
    int32_t rssi() const override { return 0; }
};
struct Time : ITimeService {
    void begin() override {} void loop() override {}
    bool synchronized() const override { return false; }
    time_t now() const override { return 0; }
    bool localCivilTime(tm&) const override { return false; }
    String iso8601Utc() const override { return {}; }
    String iso8601Local() const override { return {}; }
    String iso8601Local(time_t) const override { return {}; }
    uint32_t epoch() const override { return 0; }
};
struct RestartDriver : IDeviceRestartDriver {
    int calls = 0;
    void restart() override { ++calls; }
};
struct Fixture {
    Logger logger; TestBoardSettings settings; Wifi wifi; Time time;
    LocaleFormatter formatter{settings.base()}; RecentLogStore logs;
    RestartDriver driver; TestBoardRestart restart{logger, &driver}; OTAService ota{logger, restart};
    WebHost host{logger, wifi};
    TestBoardWeb web{host, settings, wifi, time, formatter, ota, restart, logs,
        {"0.3.1", "0.3.1+test", "1", "abc", "testboard", "now", "clean", false}};
    SimulatedFixture fixture;
    struct Real : ITestFixture {
        unsigned selects=0,releases=0;
        bool select(Pigtail,uint8_t,uint8_t) override {++selects;return true;}
        Sample read(bool& connected) override {connected=false;return Sample::Ready;}
        void release() override {++releases;}
    } real;
    SelectableFixture measurement{fixture,&real};
    TestRunner runner{measurement};
    TestWebRoutes routes{host, web, runner, fixture};
    Fixture() { settings.load(); routes.attachMeasurement(measurement); web.attachTestRoutes(routes); web.begin(); }
    WebServer& server() { return host.server(); }
    bool request(const char* path,HTTPMethod method) {
        const bool found=server().request(path,method);
        // Model the application loop until the deferred response/action completes.
        for(unsigned i=0;i<12000 && host.responsePending();++i) {host.loop();delay(1);}
        TEST_ASSERT_FALSE(host.responsePending());
        const auto& wire=server().clientState.state->sent;
        if(!wire.empty()) {
            const auto end=wire.find("\r\n\r\n");TEST_ASSERT_TRUE(end!=std::string::npos);
            server().responseBody=wire.substr(end+4);
        }
        return found;
    }
};
void setUp() {
    Preferences::failBeginNamespace() = String(); Preferences::failClearNamespace() = String();
    Preferences::failStringWrites() = false; Preferences::failUIntKey() = String();
    Update = UpdateClass();
    arduinoTestMillis() = 0;
    for (const char* name : {"testboard", "testboard0", "testboard1", "test_meta", "weather", "weather_meta"}) {
        Preferences p; p.begin(name); p.clear();
    }
}
void tearDown() {}
void finish(TestRunner& runner, uint32_t& now) {
    for (size_t i = 0; runner.phase() == Phase::Running && i < 600; ++i) {
        now += 20; runner.tick(now);
    }
    TEST_ASSERT_EQUAL(Phase::Review, runner.phase());
}
struct IndependentProbe : ITestFixture {
    std::vector<std::pair<unsigned, unsigned>> paths;
    bool selected = false, busy = false, selectOk = true;
    uint8_t contact = 0, socket = 0; unsigned releases = 0;
    bool select(Pigtail type, uint8_t c, uint8_t s) override {
        TEST_ASSERT_EQUAL(Pigtail::Gpio, type);
        contact = c; socket = s; paths.push_back({c,s}); selected = selectOk; return selectOk;
    }
    Sample read(bool& connected) override {
        if (busy) return Sample::Busy;
        connected = contact == 1 ? socket == 14 || socket == 32 || socket == 38 || socket == 33 || socket == 36
            : contact == 2 ? socket == 19 : contact == 3 && socket == 12;
        return Sample::Ready;
    }
    void release() override { selected = false; ++releases; }
};
void test_weather_profile_matches_direct_nets_and_marks_sys_rail_uncovered() {
    const auto& board = weatherBoard();
    TEST_ASSERT_EQUAL(19, board.count);
    const auto& gpio = board.connectors[0];
    TEST_ASSERT_EQUAL_STRING("GPIO14", gpio.id);
    TEST_ASSERT_EQUAL_UINT64((1ULL << 13) | (1ULL << 31) | (1ULL << 37), gpio.contacts[0].expected);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 11, gpio.contacts[2].expected);
    TEST_ASSERT_EQUAL_UINT64(0, gpio.contacts[3].expected);
    TEST_ASSERT_EQUAL_STRING("+3V3_DEVKIT", board.socket[0].net);
    TEST_ASSERT_EQUAL_STRING("+3V3_SYS", gpio.contacts[3].net);
}
void test_all_152_pairs_use_logical_pin_numbers_and_wait_for_operator() {
    IndependentProbe probe; TestRunner runner(probe); uint32_t now = 0;
    TEST_ASSERT_FALSE(runner.start(now)); TEST_ASSERT_FALSE(runner.next());
    TEST_ASSERT_TRUE(runner.load(weatherBoard())); TEST_ASSERT_TRUE(runner.start(now));
    TEST_ASSERT_FALSE(runner.start(now)); TEST_ASSERT_FALSE(runner.next());
    finish(runner, now);
    TEST_ASSERT_EQUAL(152, runner.completed()); TEST_ASSERT_EQUAL(152, probe.paths.size());
    for (size_t i = 0; i < 152; ++i) {
        TEST_ASSERT_EQUAL(i / 38 + 1, probe.paths[i].first);
        TEST_ASSERT_EQUAL(i % 38 + 1, probe.paths[i].second);
    }
    TEST_ASSERT_FALSE(probe.selected);
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(13));
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(31));
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(37));
    TEST_ASSERT_EQUAL(Result::Isolated, runner.result(0));
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.verdict(0));
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.contactVerdict(0, 0));
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.contactVerdict(0, 3));
    runner.tick(now + 10000); TEST_ASSERT_EQUAL(0, runner.step());
    TEST_ASSERT_TRUE(runner.next()); TEST_ASSERT_EQUAL(Phase::AwaitingConnection, runner.phase());
}
void test_open_and_unexpected_connections_are_failures() {
    for (auto fault : {SimulatedFault::OpenContact, SimulatedFault::ExtraConnection}) {
        SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now = 0;
        runner.load(weatherBoard()); fixture.connect(weatherBoard(), 0, fault); runner.start(now); finish(runner, now);
        TEST_ASSERT_EQUAL(Verdict::Failed, runner.verdict(0));
        TEST_ASSERT_EQUAL(Verdict::Failed, runner.contactVerdict(0, 0));
        TEST_ASSERT_EQUAL(fault == SimulatedFault::OpenContact ? Result::Open : Result::Connected, runner.result(13));
        if (fault == SimulatedFault::ExtraConnection) TEST_ASSERT_EQUAL(Result::Unexpected, runner.result(0));
    }
}
void test_complete_plan_includes_module_532_pairs_without_false_full_pass() {
    SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now = 0; size_t total = 0;
    runner.load(weatherBoard());
    for (size_t step = 0; step < weatherBoard().count; ++step) {
        TEST_ASSERT_EQUAL(Phase::AwaitingConnection, runner.phase());
        fixture.connect(weatherBoard(), step, SimulatedFault::None); runner.start(now); finish(runner, now);
        total += runner.completed();
        if (step == 18) TEST_ASSERT_EQUAL(532, runner.completed());
        TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.verdict(step)); runner.next();
    }
    TEST_ASSERT_EQUAL(3268, total); TEST_ASSERT_EQUAL(Phase::Complete, runner.phase());
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.overall()); TEST_ASSERT_FALSE(runner.next());
}
void test_abort_releases_fixture_and_reload_clears_previous_results() {
    IndependentProbe fixture; TestRunner runner(fixture); runner.load(weatherBoard()); runner.start(0); runner.tick(20);
    runner.abort(); TEST_ASSERT_FALSE(fixture.selected); TEST_ASSERT_EQUAL(Phase::Aborted, runner.phase());
    const auto paths = fixture.paths.size(); runner.tick(5000); TEST_ASSERT_EQUAL(paths, fixture.paths.size());
    TEST_ASSERT_FALSE(runner.start(5000)); runner.load(weatherBoard());
    TEST_ASSERT_EQUAL(0, runner.completed()); TEST_ASSERT_EQUAL(Verdict::Untested, runner.verdict(0));
}
void test_busy_backend_times_out_and_select_error_never_reads_a_stale_path() {
    IndependentProbe fixture; fixture.busy = true; TestRunner runner(fixture); runner.load(weatherBoard()); runner.start(0);
    runner.tick(20); TEST_ASSERT_EQUAL(0, runner.completed());
    runner.tick(2000); TEST_ASSERT_EQUAL(1, runner.completed()); TEST_ASSERT_EQUAL(Result::Error, runner.result(0));
    runner.abort(); fixture.busy = false; fixture.selectOk = false; runner.load(weatherBoard()); runner.start(0);
    runner.tick(20); TEST_ASSERT_EQUAL(Result::Error, runner.result(0));
}
void test_stale_and_invalid_web_actions_do_not_advance_the_session() {
    Fixture f;
    f.server().arguments = {{"action", "load"}, {"generation", "0"}, {"board", boardAt(0)->id}};
    TEST_ASSERT_TRUE(f.request("/test/action", HTTP_POST)); TEST_ASSERT_EQUAL(200, f.server().responseStatus);
    f.server().arguments = {{"action", "start"}, {"generation", "0"}, {"fault", "none"}};
    f.request("/test/action", HTTP_POST); TEST_ASSERT_EQUAL(409, f.server().responseStatus);
    TEST_ASSERT_EQUAL(Phase::AwaitingConnection, f.runner.phase());
    f.request("/test/state", HTTP_GET);
    TEST_ASSERT_EQUAL('}', f.server().responseBody.back());
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"verdicts\":[0,0"));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"contacts\":\"000"));
    f.server().arguments["generation"] = String(f.runner.generation()); f.server().arguments["fault"] = "invalid";
    f.request("/test/action", HTTP_POST); TEST_ASSERT_EQUAL(400, f.server().responseStatus);
    f.server().arguments["fault"] = "none";
    f.request("/test/action", HTTP_POST); TEST_ASSERT_EQUAL(200, f.server().responseStatus);
    TEST_ASSERT_EQUAL(Phase::Running, f.runner.phase());
    f.request("/test/action", HTTP_POST); TEST_ASSERT_EQUAL(409, f.server().responseStatus);
    TEST_ASSERT_EQUAL(0, f.runner.completed());
}
void test_actual_test_page_and_definition_apis_are_simulation_only() {
    Fixture f; f.request("/test", HTTP_GET);
    TEST_ASSERT_EQUAL(200, f.server().responseStatus);
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "SIMULATION"));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "/test/ui.js"));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "test-matrix"));
    f.request("/test/definition", HTTP_GET);
    f.server().responseBody=inflateDefinition(f.server().responseBody);
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "sense-uno-0.5-pcb0.5"));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"covered\":true"));
    f.request("/test/state", HTTP_GET);
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"simulation\":true"));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"phase\":0"));
}
void test_idle_tester_sends_same_html_and_css_via_arduino() {
    Fixture deferred;
    TEST_ASSERT_TRUE(deferred.request("/test", HTTP_GET));
    Fixture arduino;
    bool measuring = false;
    arduino.host.useArduinoResponsesWhen([&measuring]() { return !measuring; });
    TEST_ASSERT_TRUE(arduino.server().request("/test", HTTP_GET));
    TEST_ASSERT_FALSE(arduino.host.responsePending());
    const auto& wire = arduino.server().responseBody;
    const auto headerEnd = wire.find("\r\n\r\n");
    TEST_ASSERT_TRUE(headerEnd != std::string::npos);
    TEST_ASSERT_EQUAL_STRING(deferred.server().responseBody.c_str(), wire.c_str() + headerEnd + 4);

    TEST_ASSERT_TRUE(deferred.request("/style.css", HTTP_GET));
    arduino.server().responseBody.clear();
    TEST_ASSERT_TRUE(arduino.server().request("/style.css", HTTP_GET));
    TEST_ASSERT_FALSE(arduino.host.responsePending());
    const auto cssHeaderEnd = wire.find("\r\n\r\n");
    TEST_ASSERT_TRUE(cssHeaderEnd != std::string::npos);
    TEST_ASSERT_EQUAL_STRING(deferred.server().responseBody.c_str(), wire.c_str() + cssHeaderEnd + 4);

    bool callbackRan = false;
    arduino.host.afterResponse([&callbackRan]() { callbackRan = true; });
    arduino.host.loop();
    TEST_ASSERT_FALSE(callbackRan);
    delay(200);
    arduino.host.loop();
    TEST_ASSERT_TRUE(callbackRan);

    measuring = true;
    TEST_ASSERT_TRUE(arduino.server().request("/test", HTTP_GET));
    TEST_ASSERT_TRUE(arduino.host.responsePending());
}
void test_free_selection_preserves_matrices_and_retest_replaces_only_selected_result() {
    SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now = 0;
    TEST_ASSERT_FALSE(runner.selectConnector(0));
    runner.load(weatherBoard()); fixture.connect(weatherBoard(), 0, SimulatedFault::OpenContact);
    runner.start(now); finish(runner, now);
    TEST_ASSERT_EQUAL(Verdict::Failed, runner.verdict(0));
    TEST_ASSERT_EQUAL(Result::Open, runner.result(13));
    TEST_ASSERT_TRUE(runner.selectConnector(1));
    fixture.connect(weatherBoard(), 1, SimulatedFault::None); runner.start(now); finish(runner, now);
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.verdict(1));
    TEST_ASSERT_TRUE(runner.selectConnector(0));
    TEST_ASSERT_EQUAL(Phase::Review, runner.phase());
    TEST_ASSERT_EQUAL(152, runner.completed());
    TEST_ASSERT_EQUAL(Result::Open, runner.result(13));
    fixture.connect(weatherBoard(), 0, SimulatedFault::None);
    TEST_ASSERT_TRUE(runner.start(now));
    TEST_ASSERT_EQUAL(Verdict::Untested, runner.verdict(0));
    TEST_ASSERT_EQUAL(Result::Pending, runner.result(13));
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.verdict(1));
    finish(runner, now);
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.verdict(0));
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(13));
    runner.selectConnector(1);
    TEST_ASSERT_EQUAL(152, runner.completed());
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(13));
    TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.contactVerdict(1, 0));
}
void test_out_of_order_completion_next_untested_and_selection_after_completion() {
    SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now = 0;
    runner.load(weatherBoard()); runner.selectConnector(18);
    fixture.connect(weatherBoard(), 18, SimulatedFault::None); runner.start(now); finish(runner, now);
    TEST_ASSERT_TRUE(runner.next()); TEST_ASSERT_EQUAL(0, runner.step());
    TEST_ASSERT_EQUAL(Phase::AwaitingConnection, runner.phase());
    for (size_t i = 18; i-- > 0;) {
        TEST_ASSERT_TRUE(runner.selectConnector(i));
        fixture.connect(weatherBoard(), i, SimulatedFault::None); runner.start(now); finish(runner, now);
    }
    TEST_ASSERT_EQUAL(0, runner.step());
    TEST_ASSERT_TRUE(runner.next()); TEST_ASSERT_EQUAL(Phase::Complete, runner.phase());
    TEST_ASSERT_TRUE(runner.selectConnector(18));
    TEST_ASSERT_EQUAL(Phase::Review, runner.phase()); TEST_ASSERT_EQUAL(532, runner.completed());
    const auto generation = runner.generation();
    TEST_ASSERT_FALSE(runner.selectConnector(weatherBoard().count));
    TEST_ASSERT_EQUAL(generation, runner.generation());
    runner.abort(); TEST_ASSERT_TRUE(runner.selectConnector(0));
    TEST_ASSERT_EQUAL(Result::Connected, runner.result(13));
}
void test_web_selection_and_retest_are_strict_and_locked_while_running() {
    Fixture f;
    f.runner.load(weatherBoard());
    auto select = [&](const char* index, uint32_t generation) {
        f.server().arguments = {{"action", "select"}, {"connector", index}, {"generation", String(generation)}};
        f.request("/test/action", HTTP_POST);
    };
    select("18", f.runner.generation());
    TEST_ASSERT_EQUAL(200, f.server().responseStatus); TEST_ASSERT_EQUAL(18, f.runner.step());
    const auto generation = f.runner.generation();
    for (const char* index : {"-1", "19", "xyz", "42949672960"}) {
        select(index, generation); TEST_ASSERT_EQUAL(409, f.server().responseStatus);
        TEST_ASSERT_EQUAL(18, f.runner.step());
    }
    select("0", generation - 1); TEST_ASSERT_EQUAL(409, f.server().responseStatus);
    f.fixture.connect(weatherBoard(), 18, SimulatedFault::None); f.runner.start(0);
    uint32_t now = 0; finish(f.runner, now);
    f.server().arguments = {{"action", "start"}, {"generation", String(f.runner.generation())}, {"fault", "none"}};
    f.request("/test/action", HTTP_POST);
    TEST_ASSERT_EQUAL(200, f.server().responseStatus);
    TEST_ASSERT_EQUAL(Verdict::Untested, f.runner.verdict(18));
    select("0", f.runner.generation()); TEST_ASSERT_EQUAL(409, f.server().responseStatus);
    TEST_ASSERT_EQUAL(18, f.runner.step()); TEST_ASSERT_EQUAL(Phase::Running, f.runner.phase());
}
void test_mini_profile_has_independent_slot_wiring_and_explicit_address_ties() {
    const auto& board = miniBoard();
    TEST_ASSERT_EQUAL(2, boardCount()); TEST_ASSERT_EQUAL(8, board.count);
    TEST_ASSERT_NULL(findBoard("mini-0.8-pcb0.8.1"));
    TEST_ASSERT_NULL(findBoard("unknown")); TEST_ASSERT_NULL(boardAt(boardCount()));
    TEST_ASSERT_EQUAL_UINT64(1ULL << 5, board.connectors[0].contacts[2].expected);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 4, board.connectors[1].contacts[2].expected);
    const auto& a = board.connectors[7]; const auto& b = board.connectors[6];
    TEST_ASSERT_EQUAL_STRING("J1", a.id); TEST_ASSERT_EQUAL_STRING("J2", b.id);
    TEST_ASSERT_EQUAL_UINT64((1ULL << 13) | (1ULL << 31) | (1ULL << 37), a.contacts[2].expected);
    TEST_ASSERT_EQUAL_UINT64(0, b.contacts[2].expected);
    TEST_ASSERT_EQUAL_STRING("EEPROM_A0_B", b.contacts[2].net);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 7, a.contacts[8].expected);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 6, b.contacts[8].expected);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 28, a.contacts[13].expected);
    TEST_ASSERT_EQUAL_UINT64(1ULL << 10, b.contacts[13].expected);
}
void test_mini_plan_has_1976_comparisons_and_nine_uncovered_contacts() {
    SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now = 0; size_t total = 0, uncovered = 0;
    runner.load(miniBoard());
    for (size_t i = 0; i < miniBoard().count; ++i) {
        fixture.connect(miniBoard(), i, SimulatedFault::None); runner.start(now); finish(runner, now);
        total += runner.completed();
        for (size_t p = 0; p < miniBoard().connectors[i].count; ++p)
            uncovered += miniBoard().connectors[i].contacts[p].expected == 0;
        runner.next();
    }
    TEST_ASSERT_EQUAL(1976, total); TEST_ASSERT_EQUAL(9, uncovered);
    TEST_ASSERT_EQUAL(Phase::Complete, runner.phase()); TEST_ASSERT_EQUAL(Verdict::Incomplete, runner.overall());
}
void test_catalog_profile_assets_and_board_switch_never_mix_results() {
    Fixture f; f.request("/test/catalog", HTTP_GET);
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), boardAt(0)->id));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), boardAt(1)->id));
    f.runner.load(weatherBoard()); f.fixture.connect(weatherBoard(), 0, SimulatedFault::None);
    f.runner.start(0); uint32_t now = 0; finish(f.runner, now);
    f.server().arguments = {{"action", "load"}, {"board", boardAt(1)->id}, {"generation", String(f.runner.generation())}};
    f.request("/test/action", HTTP_POST);
    TEST_ASSERT_EQUAL(200, f.server().responseStatus); TEST_ASSERT_EQUAL_PTR(boardAt(1), f.runner.board());
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "\"board\":\"flex-duo-0.11-pcb0.11.0\""));
    TEST_ASSERT_EQUAL(0, f.runner.completed()); TEST_ASSERT_EQUAL(Verdict::Untested, f.runner.verdict(0));
    f.server().arguments.clear(); f.request("/test/definition", HTTP_GET);
    f.server().responseBody=inflateDefinition(f.server().responseBody);
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(), "Slot B"));
    f.server().arguments["board"] = "unknown";
    f.request("/test/definition", HTTP_GET); TEST_ASSERT_EQUAL(404, f.server().responseStatus);
    f.server().arguments["board"] = boardAt(1)->id;
    f.request("/test/board.svg", HTTP_GET); TEST_ASSERT_EQUAL(200, f.server().responseStatus);
    TEST_ASSERT_EQUAL_HEX8(0x1f, static_cast<uint8_t>(f.server().responseBody[0]));
    TEST_ASSERT_EQUAL_HEX8(0x8b, static_cast<uint8_t>(f.server().responseBody[1]));
}
void test_whole_board_action_is_removed_and_cannot_start_measurement() {
    Fixture f; f.runner.load(miniBoard());
    f.server().arguments["generation"] = String(f.runner.generation());
    f.server().arguments["action"] = "all";
    f.server().arguments["fault"] = "none";
    f.request("/test/action", HTTP_POST);
    TEST_ASSERT_EQUAL(409, f.server().responseStatus);
    TEST_ASSERT_EQUAL(Phase::AwaitingConnection, f.runner.phase());
    f.request("/test", HTTP_GET);
    TEST_ASSERT_NULL(strstr(f.server().responseBody.c_str(), "test-all"));
    f.request("/test/ui.js", HTTP_GET);
    TEST_ASSERT_NULL(strstr(f.server().responseBody.c_str(), "test-all"));
}

void test_fixture_revision01_resolves_all_physical_channels_and_gpio_controls() {
    const auto& f = fixtureRevision01();
    const uint8_t select[] = {32,25,27,13}, enables[] = {14,26,33};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(select, f.inputSelect, 4);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(enables, f.inputEnable, 3);
    const uint8_t outSelect[] = {18,19,21,22}, outEnable[] = {23,4};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(outSelect, f.outputSelect, 4);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(outEnable, f.outputEnable, 2);
    TEST_ASSERT_EQUAL(34, f.sense); TEST_ASSERT_EQUAL(17, f.drive);
    TEST_ASSERT_EQUAL(16, f.provisioningSda); TEST_ASSERT_EQUAL(5, f.provisioningScl);
    const uint8_t device[] = {0,0,0,0,0,0,0,0,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,0,0,0,0,0,0,0,0,2,2};
    const uint8_t channel[] = {7,6,5,4,3,2,1,0,7,6,5,4,3,2,7,6,5,4,3,12,11,10,9,8,13,12,11,10,9,8,15,14,13,12,11,10,9,8,13,14};
    bool used[3][16] = {};
    for (size_t i = 0; i < MaxInputs; ++i) {
        MuxAddress source{}, destination{};
        TEST_ASSERT_TRUE(resolveFixturePath(Pigtail::Gpio, 1, i+1, source, destination));
        TEST_ASSERT_EQUAL(0, source.device); TEST_ASSERT_EQUAL(8, source.channel);
        TEST_ASSERT_EQUAL(device[i], destination.device); TEST_ASSERT_EQUAL(channel[i], destination.channel);
        TEST_ASSERT_FALSE(used[destination.device][destination.channel]);
        used[destination.device][destination.channel] = true;
    }
    for (uint8_t p = 1; p <= 4; ++p) {
        MuxAddress source{}, destination{};
        TEST_ASSERT_TRUE(resolveFixturePath(Pigtail::I2c, p, 39, source, destination));
        TEST_ASSERT_EQUAL(0, source.device); TEST_ASSERT_EQUAL(8-p, source.channel);
    }
    for (uint8_t p = 1; p <= 14; ++p) {
        MuxAddress source{}, destination{};
        TEST_ASSERT_TRUE(resolveFixturePath(Pigtail::Module, p, 40, source, destination));
        TEST_ASSERT_EQUAL(1, source.device); TEST_ASSERT_EQUAL(p <= 7 ? 8-p : 22-p, source.channel);
    }
    MuxAddress source{9,9}, destination{9,9};
    TEST_ASSERT_FALSE(resolveFixturePath(Pigtail::Gpio, 5, 1, source, destination));
    TEST_ASSERT_FALSE(resolveFixturePath(Pigtail::Module, 0, 1, source, destination));
    TEST_ASSERT_FALSE(resolveFixturePath(Pigtail::Module, 15, 1, source, destination));
    TEST_ASSERT_FALSE(resolveFixturePath(Pigtail::Gpio, 1, 0, source, destination));
    TEST_ASSERT_FALSE(resolveFixturePath(Pigtail::Gpio, 1, 41, source, destination));
    TEST_ASSERT_FALSE(resolveFixturePath(static_cast<Pigtail>(255), 1, 1, source, destination));
    TEST_ASSERT_EQUAL(9, source.device); TEST_ASSERT_EQUAL(9, destination.device);
}
void test_40_input_profile_checks_references_without_reading_past_old_socket_tables() {
    SocketContact inputs[MaxInputs];
    for (size_t i=0; i<SocketPins; ++i) inputs[i]=weatherBoard().socket[i];
    inputs[38] = {39, "MB_3V3_SYS", 0, 0}; inputs[39] = {40, "MB_GND", 0, 0};
    Contact contacts[4];
    for (size_t i=0; i<4; ++i) contacts[i]=weatherBoard().connectors[0].contacts[i];
    contacts[0].expected |= 1ULL << 39;
    contacts[3].expected = 1ULL << 38;
    const Connector connector{"GPIO14",Pigtail::Gpio,4,contacts};
    BoardDefinition board = weatherBoard(); board.socket=inputs; board.connectors=&connector;
    board.count=1; board.inputCount=40;
    SimulatedFixture fixture; TestRunner runner(fixture); uint32_t now=0;
    TEST_ASSERT_TRUE(runner.load(board)); fixture.connect(board,0,SimulatedFault::None);
    TEST_ASSERT_TRUE(runner.start(now)); finish(runner,now);
    TEST_ASSERT_EQUAL(160,runner.completed()); TEST_ASSERT_EQUAL(Verdict::Incomplete,runner.overall());
    TEST_ASSERT_EQUAL(Result::Connected,runner.result(39));
    TEST_ASSERT_EQUAL(Result::Connected,runner.result(3*40+38));
    BoardDefinition invalid = board; invalid.inputCount=39;
    TEST_ASSERT_FALSE(runner.load(invalid)); invalid.inputCount=41;
    TEST_ASSERT_FALSE(runner.load(invalid)); invalid=board; contacts[3].expected=1ULL<<40;
    TEST_ASSERT_FALSE(runner.load(invalid));
    TEST_ASSERT_TRUE(runner.load(weatherBoard()));
    fixture.connect(weatherBoard(),0,SimulatedFault::None); runner.start(now); finish(runner,now);
    TEST_ASSERT_EQUAL(152,runner.completed()); TEST_ASSERT_EQUAL(Verdict::Incomplete,runner.overall());
}

void test_real_mode_requires_confirmation_and_resets_previous_simulated_results() {
    Fixture f;TEST_ASSERT_TRUE(f.runner.load(weatherBoard()));
    f.fixture.connect(weatherBoard(),0,SimulatedFault::None);uint32_t now=0;f.runner.start(now);finish(f.runner,now);
    TEST_ASSERT_NOT_EQUAL(Verdict::Untested,f.runner.verdict(0));
    f.server().arguments={{"action","mode"},{"mode","physical"},{"generation",String(f.runner.generation())}};
    f.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(200,f.server().responseStatus);
    TEST_ASSERT_FALSE(f.measurement.simulated());TEST_ASSERT_EQUAL(Verdict::Untested,f.runner.verdict(0));
    TEST_ASSERT_NOT_NULL(strstr(f.server().responseBody.c_str(),"\"simulation\":false"));
    f.server().arguments={{"action","start"},{"generation",String(f.runner.generation())},{"fault","none"}};
    f.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(400,f.server().responseStatus);TEST_ASSERT_EQUAL(0,f.real.selects);
    f.server().arguments["confirm"]="yes";f.request("/test/action",HTTP_POST);
    TEST_ASSERT_EQUAL(200,f.server().responseStatus);TEST_ASSERT_EQUAL(1,f.real.selects);
    f.server().arguments={{"action","mode"},{"mode","simulation"},{"generation",String(f.runner.generation())}};
    f.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(409,f.server().responseStatus);TEST_ASSERT_FALSE(f.measurement.simulated());
    f.runner.abort();f.server().arguments={{"action","mode"},{"mode","simulation"},{"generation",String(f.runner.generation())}};
    f.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(200,f.server().responseStatus);TEST_ASSERT_TRUE(f.measurement.simulated());
    TEST_ASSERT_EQUAL(0,f.runner.completed());TEST_ASSERT_EQUAL(Verdict::Untested,f.runner.verdict(0));
}
void test_hardware_diagnostics_lock_real_test_actions() {
    Fixture f;f.runner.load(weatherBoard());f.routes.setHardwareBusy([](){return true;});
    f.server().arguments={{"action","start"},{"generation",String(f.runner.generation())},{"confirm","yes"},{"fault","none"}};
    f.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(409,f.server().responseStatus);TEST_ASSERT_EQUAL(0,f.real.selects);
}

#include "directed_checks.inc"
#include "report_checks.inc"
#include "fixture_profile_checks.inc"

int main() {
    // Directed-path regressions are independent of the physical ADC driver.

    UNITY_BEGIN();
    RUN_TEST(test_s3_fixture_selection_and_classic_interlock);
    RUN_TEST(test_fixture_profiles_are_independent_and_resolve_all_40_inputs);
    RUN_TEST(test_fixture_selection_changes_physical_routing_without_boot_gpio_effects);
    RUN_TEST(test_fixture_web_change_requires_confirmation_clears_results_and_handles_persistence_failure);
    RUN_TEST(test_fixture_profile_settings_survive_reload_and_factory_reset);
    RUN_TEST(test_fault_history_retains_raw_samples_across_successful_retest_and_is_bounded);
    RUN_TEST(test_report_pages_are_read_only_guarded_and_include_unselected_connectors);
    RUN_TEST(test_report_history_pagination_is_bounded_and_keeps_previous_attempts);
    RUN_TEST(test_board_binding_requires_confirmation_and_stays_with_run);
    RUN_TEST(test_rail_path_uses_pigtail_drive_and_requires_reference_anchor);
    RUN_TEST(test_mini010_net_tie_requires_ground_continuity_and_valid_reverse_checks);
    RUN_TEST(test_directed_paths_wait_for_valid_countercheck_and_recompute_history);
    RUN_TEST(test_directed_short_overrides_good_counterchecks_and_retest_removes_proof);
    RUN_TEST(test_missing_positive_paths_never_certify_reverse_isolation);
    RUN_TEST(test_aborted_countercheck_does_not_leave_stale_evidence);
    RUN_TEST(test_policy_is_bound_to_exact_known_electrical_revision);
    RUN_TEST(test_directed_rules_do_not_hide_other_shorts_or_measurement_errors);
    RUN_TEST(test_direction_policy_and_evidence_are_exposed_by_web_api);

    RUN_TEST(test_real_mode_requires_confirmation_and_resets_previous_simulated_results);
    RUN_TEST(test_hardware_diagnostics_lock_real_test_actions);
    RUN_TEST(test_fixture_revision01_resolves_all_physical_channels_and_gpio_controls);
    RUN_TEST(test_40_input_profile_checks_references_without_reading_past_old_socket_tables);
    RUN_TEST(test_weather_profile_matches_direct_nets_and_marks_sys_rail_uncovered);
    RUN_TEST(test_all_152_pairs_use_logical_pin_numbers_and_wait_for_operator);
    RUN_TEST(test_open_and_unexpected_connections_are_failures);
    RUN_TEST(test_complete_plan_includes_module_532_pairs_without_false_full_pass);
    RUN_TEST(test_abort_releases_fixture_and_reload_clears_previous_results);
    RUN_TEST(test_busy_backend_times_out_and_select_error_never_reads_a_stale_path);
    RUN_TEST(test_stale_and_invalid_web_actions_do_not_advance_the_session);
    RUN_TEST(test_actual_test_page_and_definition_apis_are_simulation_only);
    RUN_TEST(test_idle_tester_sends_same_html_and_css_via_arduino);
    RUN_TEST(test_free_selection_preserves_matrices_and_retest_replaces_only_selected_result);
    RUN_TEST(test_out_of_order_completion_next_untested_and_selection_after_completion);
    RUN_TEST(test_web_selection_and_retest_are_strict_and_locked_while_running);
    RUN_TEST(test_mini_profile_has_independent_slot_wiring_and_explicit_address_ties);
    RUN_TEST(test_mini_plan_has_1976_comparisons_and_nine_uncovered_contacts);
    RUN_TEST(test_catalog_profile_assets_and_board_switch_never_mix_results);
    RUN_TEST(test_whole_board_action_is_removed_and_cannot_start_measurement);
    return UNITY_END();
}
