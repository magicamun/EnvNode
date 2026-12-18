// EnvNode: see repository LICENSE.
#include "SystemDiagnostics.h"
#include <Arduino.h>
#include "InternalDataHeap.h"
namespace EnvNode {
namespace {
bool wasEnabled=false;uint32_t lastProduced=0;
}
void serviceSystemDiagnostics() {
    auto& recorder=diagnosticRecorder();
    const DiagnosticSource source(DiagnosticSourceKind::System,0);
    const bool enabled=recorder.enabled(source);const uint32_t now=millis();
    if(enabled && (!wasEnabled || now-lastProduced>=60000)) {
        DiagnosticEvent event("runtime_health");event.integer("free_heap_8bit",freeInternalHeap8());event.integer("largest_heap_8bit",largestInternalHeap8());
        recorder.record(source,event);lastProduced=now;
    }
    wasEnabled=enabled;
}
DiagnosticRecordResult recordDiagnosticTest() {
    DiagnosticEvent event("recorder_test");event.integer("free_heap_8bit",freeInternalHeap8());event.integer("largest_heap_8bit",largestInternalHeap8());
    event.text("origin","web");return diagnosticRecorder().record({DiagnosticSourceKind::System,0},event);
}
}
