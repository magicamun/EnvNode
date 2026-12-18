#pragma once
#include "WebLocalization.h"
#include "WebBody.h"

#include <Arduino.h>
#include "IPropertyReader.h"
#include "PropertyTextFormatter.h"
#include "PropertySourceInput.h"
#include "DisplayConfiguration.h"

namespace EnvNode {

String buildDisplayTabs(size_t selected, Locale locale = Locale::EnglishUnitedKingdom);
String buildDisplayOutputsHtml(const DisplayConfiguration& configuration, Locale locale = Locale::EnglishUnitedKingdom);
String propertySourceText(const PropertyReference& reference);
String buildPropertySourceOption(const PropertyReference& reference,
    const PropertyDescription& description, const char* componentName, const String& selectedSource, Locale locale = Locale::EnglishUnitedKingdom);
// optionsHtml must come only from buildPropertySourceOption(), never request data.
String buildPropertyPreviewHtml(const IPropertyReader& reader, const String& optionsHtml,
    const String& source, const String& format, bool submitted, bool sourceListed, Locale locale = Locale::EnglishUnitedKingdom);

constexpr size_t PropertyPreviewLineCount = DisplayLineCount;
using PropertyPreviewPage = DisplayConfiguration;
struct DisplayRenderFailure {
    const char* stage = nullptr;
    unsigned requested = 0;
    unsigned heap8 = 0;
    unsigned largest8 = 0;
};
// optionsHtml contains escaped options produced by buildPropertySourceOption.
WebBody buildDisplayEditorBody(const IPropertyReader& reader, WebBody&& optionsHtml,
    const DisplayPage& contentPage,
    const PropertyPreviewPage& page, bool submitted, size_t pageIndex = 0, int previewOutput = -1,
    Locale locale = Locale::EnglishUnitedKingdom, DisplayRenderFailure* failure = nullptr);

} // namespace EnvNode
