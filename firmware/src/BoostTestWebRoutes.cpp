// EnvNode: see repository LICENSE.
#include "BoostTestWebRoutes.h"
namespace EnvNode {
void BoostTestWebRoutes::registerRoutes(WebServer& server) {
    server.on("/diagnostics/boost",HTTP_GET,[this](){page();});
    server.on("/diagnostics/boost/on",HTTP_POST,[this](){start();});
    server.on("/diagnostics/boost/off",HTTP_POST,[this](){controller_.stop();page();});
}
void BoostTestWebRoutes::start() {
    const String slot=server_.arg("slot");
    const bool valid=slot=="A"||slot=="B";
    if (!valid || !controller_.start(slot=="B"?ModuleSlot::B:ModuleSlot::A,server_.arg("instance").c_str())) {
        page(409,pages_.webLocale()==Locale::GermanGermany?"Nicht eingeschaltet. Modul oder Testzustand prüfen und Seite neu laden.":"Not enabled. Check module/test state and reload the page.");return;
    }
    page();
}
void BoostTestWebRoutes::page(int status,const char* message) {
    controller_.service();
    const bool de=pages_.webLocale()==Locale::GermanGermany;
    String c="<section class='card'><h2>AnalogHydroPressure Boost-Test</h2>";
    if(message)c+=String("<p class='notice'>")+message+"</p>";
    c+=de?"<p>Sonde abgesteckt lassen. Multimeter: J5.1 = GND, J5.2 = Ausgang. Erwartet bei EIN: etwa 24 V. Bei Rev. 0.8 fällt der Ausgang nach AUS auf 0 V.</p>":"<p>Keep probe disconnected. Meter: J5.1 = GND, J5.2 = output. Expected when ON: about 24 V. On Rev. 0.8 the output drops to 0 V after switching off.</p>";
    if(controller_.active()) {
        c+=String("<p><strong>EIN / ON — Slot ")+moduleSlotName(controller_.slot())+"</strong> · ";
        c+=String((controller_.remainingMs()+999)/1000);c+=de?" Sekunden verbleibend</p>":" seconds remaining</p>";
    } else c+=de?"<p><strong>Manueller Test AUS</strong></p>":"<p><strong>Manual test OFF</strong></p>";
    c+="<form method='post' action='/diagnostics/boost/off'><button class='danger'>";
    c+=de?"Sofort ausschalten":"Switch off now";c+="</button></form>";
    c+=de?"<p>Testfreigabe für 30 Sekunden. Erneutes Klicken verlängert den laufenden Test nicht. Danach automatisch AUS. Für einen neuen Test Seite neu laden.</p>":"<p>30-second test release. Repeated clicks do not extend a running test. OFF afterwards. Reload the page for another test.</p>";
    for(size_t i=0;i<ModuleDiscoveryService::SlotCount;++i) {
        const auto slot=static_cast<ModuleSlot>(i);char token[33];
        if(!controller_.identity(slot,token))continue;
        c+=String("<form method='post' action='/diagnostics/boost/on'><input type='hidden' name='slot' value='")+moduleSlotName(slot)+"'><input type='hidden' name='instance' value='"+token+"'><button";
        const bool continuous = controller_.continuousActive(slot);
        if(controller_.active() || continuous)c+=" disabled";
        c+=">Slot ";c+=moduleSlotName(slot);
        if (continuous) c+=de?": Sondenversorgung automatisch EIN":": automatic probe supply ON";
        else c+=de?": 30 Sekunden einschalten":": enable for 30 seconds";c+="</button></form>";
    }
    c+=de?"<p>Die Anzeige wird erst beim Neuladen aktualisiert. Bei Rev. 0.6 können nach AUS ungefähr 5 V am Ausgang verbleiben.</p>":"<p>Reload to update the display. On Rev. 0.6 about 5 V may remain after switching off.</p>";
    c+="<p><a href='/diagnostics'>";c+=de?"Zur Diagnose":"Diagnostics";c+="</a></p></section>";
    pages_.sendPage("Boost-Test","/diagnostics",std::move(c),status);
}
}
