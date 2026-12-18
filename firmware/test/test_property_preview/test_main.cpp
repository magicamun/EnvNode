#include <Arduino.h>
#include <unity.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include "PropertyTextFormatter.h"
#include "PropertyPreviewWebView.h"
#include "WebNavigation.h"
#include "DisplayPageFormatter.h"
#include "PropertyPresentationReader.h"

using namespace EnvNode;

// Only the host fixtures need a contiguous copy for DOM assertions.
static String buildPropertyPagePreviewHtml(const IPropertyReader& reader, const String& options,
    const PropertyPreviewPage& page, bool submitted, size_t index = 0, int output = -1,
    Locale locale = Locale::EnglishUnitedKingdom) {
    WebBody inventory;
    if (!inventory.append(options.c_str(), options.length())) return {};
    auto body = buildDisplayEditorBody(reader, std::move(inventory), page.page(index),
        page, submitted, index, output, locale);
    String result;
    while (body.length()) {
        result.concat(body.data(), body.frontSize());
        body.pop();
    }
    return result;
}

HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t length) { return length; }
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}

const PropertyReference Source(PropertyComponentKind::Sensor, 3, "temperature");

class Reader : public IPropertyReader {
public:
    PropertyDescription description;
    PropertySnapshot snapshot;
    bool known = true;
    PropertyReadResult status = PropertyReadResult::Available;
    mutable unsigned reads = 0;
    Reader() {
        description.stableKey = "temperature";
        description.valueKind = PropertyValueKind::FloatingPoint;
        description.canonicalUnit = PresentationUnit::DegreeCelsius;
        snapshot.valid = true;
        snapshot.value = MeasurementValue::floatingPoint(21.25F);
    }
    bool describe(const PropertyReference&, PropertyDescription& result) const override {
        result = description;
        return known;
    }
    PropertyReadResult read(const PropertyReference&, PropertySnapshot& result) const override {
        ++reads;
        result = snapshot;
        return status;
    }
};

void expectText(Reader& reader, const char* format, const char* expected) {
    const auto result = formatPropertyText(reader, Source, format);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::Formatted), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING(expected, result.text);
}
void expectError(Reader& reader, const char* format, PropertyFormatStatus status) {
    const auto result = formatPropertyText(reader, Source, format);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(status), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("", result.text);
    TEST_ASSERT_TRUE(strlen(propertyFormatError(status)) > 0);
}

void test_float_width_precision_alignment_and_literal_percent() {
    Reader reader;
    expectText(reader, "Temperature: %.1f C", "Temperature: 21.2 C");
    expectText(reader, "[%8.2f]", "[   21.25]");
    expectText(reader, "[%5.2f]", "[21.25]");
    expectText(reader, "[%-8.2f]", "[21.25   ]");
    expectText(reader, "%08.2f %%", "00021.25 %");
    expectText(reader, "%%%f%%", "%21.250000%");
    reader.snapshot.value = MeasurementValue::floatingPoint(-3.5F);
    expectText(reader, "%07.1f", "-0003.5");
    expectText(reader, "%-07.1f", "-3.5   ");
}

void test_integer_and_boolean_text() {
    Reader reader;
    reader.description.valueKind = PropertyValueKind::UnsignedInteger;
    reader.snapshot.value = MeasurementValue::unsignedInteger(UINT32_MAX);
    expectText(reader, "%u", "4294967295");
    reader.snapshot.value = MeasurementValue::unsignedInteger(42);
    expectText(reader, "%05u", "00042");
    expectText(reader, "[%3u]", "[ 42]");
    reader.description.valueKind = PropertyValueKind::Boolean;
    reader.description.trueText = "On";
    reader.description.falseText = "Off";
    reader.snapshot.value = MeasurementValue::boolean(true);
    expectText(reader, "Valve: %-5s!", "Valve: On   !");
    reader.snapshot.value = MeasurementValue::boolean(false);
    expectText(reader, "Valve: %5s", "Valve:   Off");
}

void test_enum_uses_display_text_and_never_interprets_it_as_format() {
    static const PropertyEnumOption option{"on_threshold", "On threshold: 100% %n"};
    Reader reader;
    reader.description.valueKind = PropertyValueKind::Enumeration;
    reader.snapshot.value = PropertyValue::enumeration(option);
    expectText(reader, "Reason: %s", "Reason: On threshold: 100% %n");
}

void test_unsupported_formats_are_rejected_before_reading() {
    Reader reader;
    const char* invalid[] = {nullptr, "", "No placeholder", "%%", "%", "%n", "%p", "%d",
        "%lf", "%*f", "%.*f", "%1$f", "%+f", "%#f", "%65f", "%.7f", "%.f",
        "%.2s", "%0s", "%--f", "%00f", "%f %f", "%s %u", "%f\n", "%f\t", "%f\r"};
    for (const char* format : invalid) expectError(reader, format, PropertyFormatStatus::InvalidFormat);
    TEST_ASSERT_EQUAL_UINT32(0, reader.reads);
}

void test_type_mismatch_and_invalid_values() {
    Reader reader;
    expectError(reader, "%s", PropertyFormatStatus::TypeMismatch);
    expectError(reader, "%u", PropertyFormatStatus::TypeMismatch);
    TEST_ASSERT_EQUAL_UINT32(0, reader.reads);
    reader.snapshot.valid = false;
    expectError(reader, "%f", PropertyFormatStatus::InvalidValue);
    reader.snapshot.valid = true;
    reader.snapshot.value = MeasurementValue::boolean(true);
    expectError(reader, "%f", PropertyFormatStatus::InvalidValue);
    reader.snapshot.value = MeasurementValue::floatingPoint(std::numeric_limits<float>::quiet_NaN());
    expectError(reader, "%f", PropertyFormatStatus::InvalidValue);
    reader.snapshot.value = MeasurementValue::floatingPoint(std::numeric_limits<float>::infinity());
    expectError(reader, "%f", PropertyFormatStatus::InvalidValue);
}

void test_unknown_and_missing_sources_are_distinct() {
    Reader reader;
    reader.known = false;
    expectError(reader, "%f", PropertyFormatStatus::UnknownReference);
    reader.known = true;
    reader.status = PropertyReadResult::NoValue;
    expectError(reader, "%f", PropertyFormatStatus::NoValue);
    reader.status = PropertyReadResult::UnknownReference;
    expectError(reader, "%f", PropertyFormatStatus::UnknownReference);
}

void test_bounded_formats_and_output_never_return_partial_text() {
    Reader reader;
    const std::string longFormat = std::string(127, 'x') + "%f";
    expectError(reader, longFormat.c_str(), PropertyFormatStatus::FormatTooLong);
    reader.description.valueKind = PropertyValueKind::Boolean;
    reader.description.trueText = "123456";
    reader.snapshot.value = MeasurementValue::boolean(true);
    const std::string exact = std::string(122, 'x') + "%s";
    const auto result = formatPropertyText(reader, Source, exact.c_str());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::Formatted), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(128, strlen(result.text));
    const std::string overflow = std::string(123, 'x') + "%s";
    expectError(reader, overflow.c_str(), PropertyFormatStatus::OutputTooLong);
    reader.description.trueText = "bad\ntext";
    expectError(reader, "%s", PropertyFormatStatus::InvalidValue);
    const std::string longText(129, 'z');
    reader.description.trueText = longText.c_str();
    expectError(reader, "%s", PropertyFormatStatus::OutputTooLong);
}

void test_source_parser_requires_complete_bounded_reference() {
    PropertySourceInput parsed;
    TEST_ASSERT_TRUE(parsePropertySource("controller/2/reason", parsed));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyComponentKind::Controller), static_cast<int>(parsed.kind));
    TEST_ASSERT_EQUAL_UINT32(2, parsed.id);
    TEST_ASSERT_EQUAL_STRING("reason", parsed.key);
    TEST_ASSERT_TRUE(parsePropertySource("actuator/65535/state", parsed));
    TEST_ASSERT_TRUE(parsePropertySource("sensor/3/temperature", parsed));
    const char* invalid[] = {nullptr, "", "sensor", "sensor/", "sensor/1", "sensor/0/temperature",
        "sensor/-1/temperature", "sensor/65536/temperature", "sensor/9999999999999999/temperature",
        "sensor/1x/temperature", "sensor/1/", "sensor/1/a/b", "sensor/1/<script>", "Sensor/1/temperature"};
    for (const char* input : invalid) {
        TEST_ASSERT_FALSE(parsePropertySource(input, parsed));
        TEST_ASSERT_EQUAL_UINT32(0, parsed.id);
        TEST_ASSERT_EQUAL_STRING("", parsed.key);
    }
    const std::string tooLong = "sensor/1/" + std::string(100, 'x');
    TEST_ASSERT_FALSE(parsePropertySource(tooLong.c_str(), parsed));
}

void test_web_preview_keeps_selection_and_escapes_all_user_text() {
    Reader reader;
    const String source("sensor/3/temperature");
    const String options = buildPropertySourceOption(Source, reader.description, "<Tank>", source);
    TEST_ASSERT_NOT_NULL(strstr(options.c_str(), "selected"));
    TEST_ASSERT_NOT_NULL(strstr(options.c_str(), "&lt;Tank&gt;"));
    String html = buildPropertyPreviewHtml(reader, options, source, "<b title='x'>%.2f</b>", true, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&lt;b title=&#39;x&#39;&gt;21.25&lt;/b&gt;"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "<b title="));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "method='get'"));
    reader.snapshot.value = MeasurementValue::floatingPoint(22.5F);
    html = buildPropertyPreviewHtml(reader, options, source, "Value %.1f", true, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Value 22.5"));
    html = buildPropertyPreviewHtml(reader, options, source, "%s", true, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Format does not match"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "id='page-rendered'"));
    reader.known = false;
    html = buildPropertyPreviewHtml(reader, "", source, "%f", true, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Selected source unavailable"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Source is unknown"));
}

void test_web_does_not_read_before_submission_and_handles_empty_inventory() {
    Reader reader;
    const String html = buildPropertyPreviewHtml(reader, "", "", "", false, false);
    TEST_ASSERT_EQUAL_UINT32(0, reader.reads);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "No supported sources"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "id='page-rendered'"));
}

class OrderedReader : public Reader {
public:
    bool describe(const PropertyReference& ref, PropertyDescription& result) const override {
        if (ref.componentId == 99) return false;
        result = description;
        if (ref.componentId == 3) result.valueKind = PropertyValueKind::Boolean;
        if (ref.componentId == 4) result.valueKind = PropertyValueKind::Enumeration;
        return true;
    }
    PropertyReadResult read(const PropertyReference& ref, PropertySnapshot& result) const override {
        ++reads;
        result = snapshot;
        if (ref.componentId == 2) result.value = MeasurementValue::floatingPoint(52);
        if (ref.componentId == 3) result.value = MeasurementValue::boolean(true);
        if (ref.componentId == 4) {
            static const PropertyEnumOption option{"hold", "Hold"};
            result.value = PropertyValue::enumeration(option);
        }
        return status;
    }
};

void test_multiple_ordered_sources_and_mixed_types() {
    OrderedReader reader;
    const PropertyReference refs[] = {{PropertyComponentKind::Sensor, 1, "value"},
        {PropertyComponentKind::Sensor, 2, "value"}, {PropertyComponentKind::Actuator, 3, "state"},
        {PropertyComponentKind::Controller, 4, "reason"}};
    auto result = formatPropertyText(reader, refs, 2, "Level: %.0f l %.0f%%");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::Formatted), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("Level: 21 l 52%", result.text);
    result = formatPropertyText(reader, refs, 4, "%.2f / %.0f / %s / %s");
    TEST_ASSERT_EQUAL_STRING("21.25 / 52 / True / Hold", result.text);
    const PropertyReference reverse[] = {refs[1], refs[0]};
    result = formatPropertyText(reader, reverse, 2, "%.0f %.2f");
    TEST_ASSERT_EQUAL_STRING("52 21.25", result.text);
}

void test_literal_and_empty_lines_require_no_sources() {
    Reader reader;
    auto result = formatPropertyText(reader, nullptr, 0, "RainControl 100%%");
    TEST_ASSERT_EQUAL_STRING("RainControl 100%", result.text);
    result = formatPropertyText(reader, nullptr, 0, "");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::Formatted), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("", result.text);
    result = formatPropertyText(reader, nullptr, 0, "%f");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::SourceCountMismatch), static_cast<int>(result.status));
    result = formatPropertyText(reader, &Source, 1, "Literal");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::SourceCountMismatch), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(0, reader.reads);
}

void test_multi_source_errors_clear_whole_line_and_bound_total_output() {
    OrderedReader reader;
    PropertyReference refs[] = {{PropertyComponentKind::Sensor, 1, "value"},
        {PropertyComponentKind::Sensor, 99, "missing"}};
    auto result = formatPropertyText(reader, refs, 2, "Value %.1f missing %.1f");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::UnknownReference), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("", result.text);
    refs[1] = {PropertyComponentKind::Actuator, 3, "state"};
    result = formatPropertyText(reader, refs, 2, "%f %f");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::TypeMismatch), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("", result.text);
    refs[1] = refs[0];
    result = formatPropertyText(reader, refs, 2, "%64f%64fX");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::OutputTooLong), static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_STRING("", result.text);
    result = formatPropertyText(reader, refs, 2, "%f%f%f%f%f");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyFormatStatus::InvalidFormat), static_cast<int>(result.status));
}

void test_six_line_page_preserves_layout_and_isolates_row_errors() {
    OrderedReader reader;
    PropertyPreviewPage page;
    page.formats[0] = "RainControl";
    page.formats[1] = "Level: %.0f l %.0f%%";
    page.sources[1][0] = "sensor/1/value";
    page.sources[1][1] = "sensor/2/value";
    page.formats[2] = "%s";
    page.sources[2][0] = "actuator/3/state";
    page.formats[3] = "Reason: %s";
    page.sources[3][0] = "controller/4/reason";
    page.formats[5] = "<End>";
    String html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "RainControl\nLevel: 21 l 52%\nTrue\nReason: Hold\n\n&lt;End&gt;\n"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;f5&quot;:&quot;&lt;End&gt;&quot;"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "id='page-row-template'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "name='f6'"));
    page.sources[1][1] = "sensor/99/value";
    html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "[Line 2: Source is unknown"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "\nTrue\nReason: Hold\n"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "Level: 21 l"));
    page.sources[1][0] = "";
    html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Fill sources in order without gaps"));
    const unsigned reads = reader.reads;
    html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_EQUAL_UINT32(reads, reader.reads);
    TEST_ASSERT_NULL(strstr(html.c_str(), "id='page-rendered'"));
}

void test_load_saved_submits_an_independent_form() {
    OrderedReader reader;
    PropertyPreviewPage page;
    page.formats[0] = "Unsaved draft";
    const String html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<div class='actions'><button"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<button type='submit' form='display-load'>Load saved settings</button>"));
    // Load must submit a separate form, without any draft fields or save action.
    const char* load = strstr(html.c_str(), "</form><form id='display-load' method='get' action='/display#text-preview'>");
    TEST_ASSERT_NOT_NULL(load);
    TEST_ASSERT_NOT_NULL(strstr(load, "<input type='hidden' name='loadDisplay' value='1'><input type='hidden' name='page' value='1'></form>"));
    TEST_ASSERT_NULL(strstr(load, "name='f0'"));
    TEST_ASSERT_NULL(strstr(load, "name='s0_0'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "<a href='/display#text-preview'>Load saved settings</a>"));
}

void test_boolean_labels_are_positional_literal_and_optional() {
    Reader reader;
    reader.description.valueKind = PropertyValueKind::Boolean;
    reader.description.trueText = "On"; reader.description.falseText = "Off";
    reader.snapshot.value = MeasurementValue::boolean(true);
    const PropertyReference refs[] = {Source, Source};
    PropertyBooleanLabels labels[2];
    labels[0].trueText = "Zisterne"; labels[0].falseText = "Hauswasser";
    labels[1].trueText = "100% %n";
    auto result = formatPropertyText(reader, refs, 2, "%s / %s", labels);
    TEST_ASSERT_EQUAL_STRING("Zisterne / 100% %n", result.text);
    reader.snapshot.value = MeasurementValue::boolean(false);
    result = formatPropertyText(reader, refs, 2, "%s / %s", labels);
    TEST_ASSERT_EQUAL_STRING("Hauswasser / Off", result.text);
    labels[0].falseText = "";
    result = formatPropertyText(reader, refs, 1, "%s", labels);
    TEST_ASSERT_EQUAL_STRING("Off", result.text);
    reader.description.valueKind = PropertyValueKind::FloatingPoint;
    reader.snapshot.value = MeasurementValue::floatingPoint(1.5F);
    result = formatPropertyText(reader, refs, 1, "%.1f", labels);
    TEST_ASSERT_EQUAL_STRING("1.5", result.text);
    static const PropertyEnumOption option{"hold", "Hold"};
    reader.description.valueKind = PropertyValueKind::Enumeration;
    reader.snapshot.value = PropertyValue::enumeration(option);
    result = formatPropertyText(reader, refs, 1, "%s", labels);
    TEST_ASSERT_EQUAL_STRING("Hold", result.text);
}
void test_translated_preview_escapes_html_and_rejects_invalid_labels() {
    Reader reader;
    reader.description.valueKind = PropertyValueKind::Boolean;
    reader.snapshot.value = MeasurementValue::boolean(true);
    PropertyPreviewPage page;
    page.formats[0] = "Valve: %s"; page.sources[0][0] = "actuator/1/state";
    page.labels[0][0].trueText = "<Tank>";
    page.labels[0][0].falseText = "Hauswasser";
    String html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Valve: &lt;Tank&gt;"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;true0_0&quot;:&quot;&lt;Tank&gt;&quot;"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "Valve: <Tank>"));
    page.labels[0][0].trueText = "Bad\nText";
    html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Boolean text: maximum"));
    page.sources[0][0] = "";
    html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Boolean text requires a source"));
}

void test_display_navigation_routes_and_boolean_visibility() {
    Reader reader;
    PropertyPreviewPage page;
    page.formats[0] = "%s"; page.sources[0][0] = "actuator/1/state";
    page.labels[0][0].trueText = "Zisterne";
    reader.description.valueKind = PropertyValueKind::Boolean;
    String html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;true0_0&quot;:&quot;Zisterne&quot;"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<details data-boolean-source='s0_1' hidden>"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "action='/display#text-preview'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "/measurements"));
    reader.description.valueKind = PropertyValueKind::FloatingPoint;
    html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;true0_0&quot;:&quot;Zisterne&quot;"));
    reader.description.valueKind = PropertyValueKind::Enumeration;
    html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;true0_0&quot;:&quot;Zisterne&quot;"));
    reader.known = false;
    html = buildPropertyPagePreviewHtml(reader, "", page, false);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;true0_0&quot;:&quot;Zisterne&quot;"));
    reader.description.valueKind = PropertyValueKind::Boolean;
    String option = buildPropertySourceOption(Source, reader.description, "Valve", "");
    TEST_ASSERT_NOT_NULL(strstr(option.c_str(), "data-boolean='1'"));
    reader.description.valueKind = PropertyValueKind::FloatingPoint;
    option = buildPropertySourceOption(Source, reader.description, "Sensor", "");
    TEST_ASSERT_NOT_NULL(strstr(option.c_str(), "data-boolean='0'"));
    const String nav = buildWebNavigationHtml("/display");
    TEST_ASSERT_NOT_NULL(strstr(nav.c_str(), "href='/display' class='active'>Display</a>"));
    TEST_ASSERT_NOT_NULL(strstr(nav.c_str(), "href='/measurements' class=''>Measurements</a>"));
}

void test_controller_translation_uses_code_and_preserves_fallback() {
    Reader reader;
    static const PropertyEnumOption options[] = {{"hysteresis_hold","Holding"},{"on_threshold","On threshold"}};
    reader.description.valueKind=PropertyValueKind::Enumeration;
    reader.description.enumOptions=options; reader.description.enumOptionCount=2;
    reader.snapshot.value=PropertyValue::enumeration(options[0]);
    PropertyPreviewPage page; page.formats[0]="Status: %s"; page.sources[0][0]="controller/1/reason";
    DisplayEnumTranslation entry; entry.line=0; entry.source=0; entry.code="hysteresis_hold"; entry.text="Halten %n";
    page.enumTranslations.push_back(entry);
    TEST_ASSERT_EQUAL_STRING("Status: Halten %n",formatDisplayLine(reader,page,0).value.text);
    reader.snapshot.value=PropertyValue::enumeration(options[1]);
    TEST_ASSERT_EQUAL_STRING("Status: On threshold",formatDisplayLine(reader,page,0).value.text);
    String html=buildPropertyPagePreviewHtml(reader,"",page,true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(),"&quot;e0_0_hysteresis_hold&quot;:&quot;Halten %n&quot;"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(),"<details data-enum-source='s0_0' hidden>"));
    const String option=buildPropertySourceOption({PropertyComponentKind::Controller,1,"reason"},reader.description,"Controller","");
    TEST_ASSERT_NOT_NULL(strstr(option.c_str(),"data-enum='"));
    TEST_ASSERT_NOT_NULL(strstr(option.c_str(),"hysteresis_hold"));
    reader.description.valueKind=PropertyValueKind::Text; reader.snapshot.value=PropertyValue::text("07.10.2026");
    TEST_ASSERT_EQUAL_STRING("Status: 07.10.2026",formatDisplayLine(reader,page,0).value.text);
}

void test_second_page_editor_preserves_assignment_and_load_target() {
    Reader reader; PropertyPreviewPage page;
    page.formats[0] = "First content"; page.secondPage.formats[0] = "Second content";
    page.secondHardware.enabled = true; page.secondHardware.bus = I2CBus::I2C1;
    String html = buildPropertyPagePreviewHtml(reader, "", page, true, 1);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&quot;f0&quot;:&quot;Second content&quot;"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "First content"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "name='displayEnabled2'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "name='displayPage2'>"));
    const char* load = strstr(html.c_str(), "<form id='display-load'");
    TEST_ASSERT_NOT_NULL(load);
    TEST_ASSERT_NOT_NULL(strstr(load, "name='page' value='2'"));
}
void test_hardware_dialog_contains_no_page_content_fields() {
    PropertyPreviewPage configuration;
    configuration.formats[0] = "Saved content";
    const String html = buildDisplayOutputsHtml(configuration);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "action='/display/outputs/save'"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "name='displayPage2'"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "name='displayEnabled'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "name='f0'"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "Saved content"));
}
void test_page_editor_compact_render_and_allocation_failure() {
    Reader reader; PropertyPreviewPage page;
    page.formats[0] = "</pre><script>bad()</script>";
    const String html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_LESS_THAN_UINT32(9000, html.length());
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "&lt;/pre&gt;&lt;script&gt;bad()&lt;/script&gt;"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "<script>bad()"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "id='page-fields'"));
    WebBody options;
    for (auto& row : page.sources)
        for (auto& entry : row) entry = "sensor/3/temperature";
    const std::string sourceList(3359, 'x');
    const String expected = buildPropertyPagePreviewHtml(reader, sourceList.c_str(), page, true);
    TEST_ASSERT_TRUE(options.append(sourceList.data(), sourceList.size()));
    const size_t previous = String::reservationLimit();
    String::reservationLimit() = 1024;
    DisplayRenderFailure failure;
    auto body = buildDisplayEditorBody(reader, std::move(options), page.page(0), page, true, 0, -1,
        Locale::EnglishUnitedKingdom, &failure);
    String::reservationLimit() = previous;
    TEST_ASSERT_NULL(failure.stage);
    TEST_ASSERT_EQUAL_UINT(0, options.length());
    std::string actual;
    while (body.length()) {
        TEST_ASSERT_TRUE(body.frontSize() > 0 && body.frontSize() <= WebBody::BlockSize);
        actual.append(body.data(), body.frontSize());
        body.pop();
    }
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), actual.c_str());
    TEST_ASSERT_TRUE(actual.size() > 10240);
    TEST_ASSERT_TRUE(actual.find("<select>" + sourceList + "</select>") != std::string::npos);
    TEST_ASSERT_TRUE(actual.find("</section>") != std::string::npos);
    String::reservationLimit() = 32;
    auto failed = buildDisplayEditorBody(reader, WebBody(), page.page(0), page, true, 0, -1,
        Locale::EnglishUnitedKingdom, &failure);
    String::reservationLimit() = previous;
    TEST_ASSERT_EQUAL_UINT(0, failed.length());
    TEST_ASSERT_EQUAL_STRING("field", failure.stage);
    TEST_ASSERT_TRUE(failure.requested > 32);
    TEST_ASSERT_EQUAL_UINT32(200000, failure.heap8);
    TEST_ASSERT_EQUAL_UINT32(100000, failure.largest8);
}

void test_page_editor_layout_and_optional_browser_fixture() {
    Reader reader; PropertyPreviewPage page;
    page.formats[1] = "Level: %.1f l %.0f%%";
    page.sources[1][0] = "sensor/3/temperature";
    page.sources[1][1] = "sensor/3/temperature";
    page.formats[2] = "Literal <text>";
    const String options = buildPropertySourceOption(Source, reader.description, "Temperature", "");
    const String html = buildPropertyPagePreviewHtml(reader, options, page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "id='page-formats' disabled"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "id='page-result'"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<script src='/display-editor.js' defer></script>"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "const DisplayPageEditor"));
    TEST_ASSERT_NULL(strstr(html.c_str(), "source.replaceChildren"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Format / one line per display line"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<label>Preview<textarea"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<pre hidden id='page-rendered'>\n\nLevel:"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "data-format='f'"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "data-source-slot"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "Literal &lt;text&gt;"));
    // Optional local fixture for browser interaction checks, never contacts a device.
    if (const char* path = std::getenv("ENVNODE_PAGE_EDITOR_FIXTURE")) {
        FILE* file = std::fopen(path, "w");
        TEST_ASSERT_NOT_NULL(file);
        std::fputs("<!doctype html><html><head><meta charset='utf-8'></head><body>", file);
        std::fputs(html.c_str(), file);
        std::fputs("</body></html>", file);
        std::fclose(file);
    }
}
void test_preview_clips_per_assigned_display_and_retains_full_page() {
    Reader reader; PropertyPreviewPage page;
    page.hardware.enabled = true; page.hardware.font = TextDisplayFont::Fixed8x13;
    page.secondHardware.enabled = true; page.pageAssignment[1] = 0;
    page.formats[0] = "123456789012345äöüXYZtail";
    page.formats[5] = "Stored sixth line";
    const String html = buildPropertyPagePreviewHtml(reader, "", page, true);
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "16 columns x 4 lines"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "21 columns x 6 lines"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<pre hidden id='page-rendered-0'>\n123456789012345ä\n\n\n\n</pre>"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "<pre hidden id='page-rendered-1'>\n123456789012345äöüXYZ\n\n\n\n\nStored sixth line\n</pre>"));
    TEST_ASSERT_NOT_NULL(strstr(html.c_str(), "123456789012345äöüXYZtail"));
    const String outputs = buildDisplayOutputsHtml(page);
    TEST_ASSERT_NOT_NULL(strstr(outputs.c_str(), "name='displayFont'"));
    TEST_ASSERT_NOT_NULL(strstr(outputs.c_str(), "name='displayFont2'"));
}
void test_presentation_converts_before_formatting_and_tracks_live_units() {
    Reader raw; PresentationConfiguration config;
    raw.description.measurementType = MeasurementType::AtmosphericPressure;
    raw.description.canonicalUnit = PresentationUnit::Pascal;
    raw.snapshot.value = MeasurementValue::floatingPoint(101325.0F);
    raw.snapshot.hasRevision = true; raw.snapshot.revision = 12;
    raw.snapshot.hasTimestamp = true; raw.snapshot.timestamp = 1234;
    config.atmosphericPressure = PresentationUnit::Hectopascal;
    PropertyPresentationReader presented(raw, config);
    auto result = formatPropertyText(presented, Source, "%.1f hPa");
    TEST_ASSERT_EQUAL_STRING("1013.2 hPa", result.text);
    PropertyDescription description;
    TEST_ASSERT_TRUE(presented.describe(Source, description));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PresentationUnit::Pascal), static_cast<int>(description.canonicalUnit));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PresentationUnit::Hectopascal), static_cast<int>(description.presentationUnit));
    const auto option = buildPropertySourceOption(Source, description, "Pressure", "");
    TEST_ASSERT_NOT_NULL(strstr(option.c_str(), "(hPa)"));
    PropertySnapshot snapshot; presented.read(Source, snapshot);
    TEST_ASSERT_EQUAL_UINT32(12, snapshot.revision); TEST_ASSERT_EQUAL_INT(1234, snapshot.timestamp);
    float number = 0; raw.snapshot.value.tryGetFloatingPoint(number);
    TEST_ASSERT_EQUAL_FLOAT(101325.0F, number);
    config.atmosphericPressure = PresentationUnit::Kilopascal;
    result = formatPropertyText(presented, Source, "%.3f");
    TEST_ASSERT_EQUAL_STRING("101.325", result.text);
    PropertyPresentationReader twice(presented, config);
    result = formatPropertyText(twice, Source, "%.3f");
    TEST_ASSERT_EQUAL_STRING("101.325", result.text);
    raw.description.measurementType = MeasurementType::SeaLevelPressure;
    result = formatPropertyText(presented, Source, "%.3f");
    TEST_ASSERT_EQUAL_STRING("101.325", result.text);
    raw.description.measurementType = MeasurementType::Temperature;
    raw.description.canonicalUnit = PresentationUnit::DegreeCelsius;
    raw.snapshot.value = MeasurementValue::floatingPoint(20.0F);
    config.temperature = PresentationUnit::DegreeFahrenheit;
    result = formatPropertyText(presented, Source, "%.1f");
    TEST_ASSERT_EQUAL_STRING("68.0", result.text);
    config.temperature = PresentationUnit::Pascal; // Same unsupported-unit fallback as Web/MQTT.
    result = formatPropertyText(presented, Source, "%.1f");
    TEST_ASSERT_EQUAL_STRING("20.0", result.text);
    raw.description.measurementType = MeasurementType::RainDetectorLevel;
    raw.snapshot.value = MeasurementValue::floatingPoint(0.42F);
    config.rainDetectorLevel = PresentationUnit::Percent;
    result = formatPropertyText(presented, Source, "%.0f%%");
    TEST_ASSERT_EQUAL_STRING("42%", result.text);
}
void test_presentation_preserves_untyped_values_and_invalid_states() {
    Reader raw; PresentationConfiguration config;
    config.temperature = PresentationUnit::DegreeFahrenheit;
    PropertyPresentationReader presented(raw, config);
    TEST_ASSERT_EQUAL_STRING("21.25", formatPropertyText(presented, Source, "%.2f").text);
    raw.description.valueKind = PropertyValueKind::UnsignedInteger;
    raw.snapshot.value = MeasurementValue::unsignedInteger(75);
    TEST_ASSERT_EQUAL_STRING("75", formatPropertyText(presented, Source, "%u").text);
    raw.description.valueKind = PropertyValueKind::Boolean;
    raw.snapshot.value = MeasurementValue::boolean(true);
    TEST_ASSERT_EQUAL_STRING("True", formatPropertyText(presented, Source, "%s").text);
    raw.description.valueKind = PropertyValueKind::FloatingPoint;
    raw.description.measurementType = MeasurementType::Temperature;
    raw.snapshot.value = MeasurementValue::floatingPoint(20.0F); raw.snapshot.valid = false;
    PropertySnapshot snapshot;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(presented.read(Source, snapshot)));
    TEST_ASSERT_FALSE(snapshot.valid);
    raw.snapshot.valid = true; raw.snapshot.value = MeasurementValue::floatingPoint(std::numeric_limits<float>::infinity());
    presented.read(Source, snapshot); TEST_ASSERT_FALSE(snapshot.valid);
    raw.status = PropertyReadResult::NoValue;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::NoValue), static_cast<int>(presented.read(Source, snapshot)));
    TEST_ASSERT_FALSE(snapshot.valid);
}

void test_frequency_presentation_applies_kilohertz_before_width_precision() {
    Reader reader; reader.description.measurementType=MeasurementType::RainDetectorFrequency;
    reader.description.canonicalUnit=PresentationUnit::Hertz;
    reader.snapshot.value=MeasurementValue::floatingPoint(32125);
    PresentationConfiguration config; config.rainDetectorFrequency=PresentationUnit::Kilohertz;
    PropertyPresentationReader presented(reader,config);
    TEST_ASSERT_EQUAL_STRING("32.12 kHz",formatPropertyText(presented,Source,"%5.2f kHz").text);
    config.rainDetectorFrequency=PresentationUnit::Hertz;
    TEST_ASSERT_EQUAL_STRING("32125 Hz",formatPropertyText(presented,Source,"%.0f Hz").text);
    float canonical=0; TEST_ASSERT_TRUE(reader.snapshot.value.tryGetFloatingPoint(canonical));
    TEST_ASSERT_EQUAL_FLOAT(32125,canonical);
}

void test_locale_decimal_separator_preserves_padding_literals_and_canonical_data() {
    Reader reader; reader.description.measurementType=MeasurementType::RainDetectorFrequency;
    reader.description.canonicalUnit=PresentationUnit::Hertz;
    reader.snapshot.value=MeasurementValue::floatingPoint(33948);
    PresentationConfiguration config; config.rainDetectorFrequency=PresentationUnit::Kilohertz;
    LocaleConfiguration locale; locale.locale=Locale::GermanGermany;
    PropertyPresentationReader presented(reader,config,&locale);
    TEST_ASSERT_EQUAL_STRING("Detfreq.: 33,948 kHz",formatPropertyText(presented,Source,"Detfreq.: %.3f kHz").text);
    TEST_ASSERT_EQUAL_STRING("v1.2 [  33,948]",formatPropertyText(presented,Source,"v1.2 [%8.3f]").text);
    TEST_ASSERT_EQUAL_STRING("[0033,948]",formatPropertyText(presented,Source,"[%08.3f]").text);
    TEST_ASSERT_EQUAL_STRING("[33,948  ]",formatPropertyText(presented,Source,"[%-8.3f]").text);
    locale.locale=Locale::EnglishUnitedStates;
    TEST_ASSERT_EQUAL_STRING("33.948 kHz",formatPropertyText(presented,Source,"%.3f kHz").text);
    TEST_ASSERT_EQUAL_STRING("33948.000 Hz",formatPropertyText(reader,Source,"%.3f Hz").text);
}
int main(int, char**) {
    UNITY_BEGIN(); RUN_TEST(test_page_editor_compact_render_and_allocation_failure); RUN_TEST(test_locale_decimal_separator_preserves_padding_literals_and_canonical_data); RUN_TEST(test_frequency_presentation_applies_kilohertz_before_width_precision); RUN_TEST(test_presentation_converts_before_formatting_and_tracks_live_units); RUN_TEST(test_presentation_preserves_untyped_values_and_invalid_states); RUN_TEST(test_preview_clips_per_assigned_display_and_retains_full_page); RUN_TEST(test_page_editor_layout_and_optional_browser_fixture); RUN_TEST(test_hardware_dialog_contains_no_page_content_fields); RUN_TEST(test_second_page_editor_preserves_assignment_and_load_target);
    RUN_TEST(test_controller_translation_uses_code_and_preserves_fallback);
    RUN_TEST(test_display_navigation_routes_and_boolean_visibility);
    RUN_TEST(test_boolean_labels_are_positional_literal_and_optional);
    RUN_TEST(test_translated_preview_escapes_html_and_rejects_invalid_labels);
    RUN_TEST(test_load_saved_submits_an_independent_form);
    RUN_TEST(test_float_width_precision_alignment_and_literal_percent);
    RUN_TEST(test_integer_and_boolean_text);
    RUN_TEST(test_enum_uses_display_text_and_never_interprets_it_as_format);
    RUN_TEST(test_unsupported_formats_are_rejected_before_reading);
    RUN_TEST(test_type_mismatch_and_invalid_values);
    RUN_TEST(test_unknown_and_missing_sources_are_distinct);
    RUN_TEST(test_bounded_formats_and_output_never_return_partial_text);
    RUN_TEST(test_source_parser_requires_complete_bounded_reference);
    RUN_TEST(test_web_preview_keeps_selection_and_escapes_all_user_text);
    RUN_TEST(test_web_does_not_read_before_submission_and_handles_empty_inventory);
    RUN_TEST(test_multiple_ordered_sources_and_mixed_types);
    RUN_TEST(test_literal_and_empty_lines_require_no_sources);
    RUN_TEST(test_multi_source_errors_clear_whole_line_and_bound_total_output);
    RUN_TEST(test_six_line_page_preserves_layout_and_isolates_row_errors);
    return UNITY_END();
}
