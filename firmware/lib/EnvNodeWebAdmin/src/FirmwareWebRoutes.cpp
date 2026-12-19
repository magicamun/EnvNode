#include "WebResult.h"
// EnvNode: see repository LICENSE.
#include "FirmwareWebRoutes.h"
#include "FirmwareTarget.h"
#include "HtmlEscaping.h"
#include <cstring>
namespace EnvNode {
#ifdef ARDUINO_ARCH_ESP32
#define OTA_DESCRIPTOR __attribute__((section(".rodata_custom_desc"), used, aligned(4)))
#else
#define OTA_DESCRIPTOR
#endif
extern "C" const char envnodeOtaTarget[FirmwareDescriptorSize] OTA_DESCRIPTOR =
#ifdef ENVNODE_TESTER
    ENVNODE_TESTER_MARKER "\0" ENVNODE_OTA_TARGET_MARKER;
#else
    ENVNODE_DEVICE_MARKER "\0" ENVNODE_OTA_TARGET_MARKER;
#endif
#undef OTA_DESCRIPTOR

namespace {
const char FirmwareUploadScript[] PROGMEM = R"OTA((()=>{
const {installed,lang,chip,hardware,deviceMarker,testerMarker}=document.currentScript.dataset;
const de=lang==='de';
const el=id=>document.getElementById(id),form=el('otaForm'),file=el('firmwareFile'),
      confirm=el('otaConfirm'),send=el('otaSend'),warning=el('otaWarning'),error=el('otaError');
const panel=el('otaProgress'),bar=el('otaBar'),phase=el('otaPhase'),check=el('otaCheck');
const invalidImage=error.textContent;
let checkedFile=null,target='',generation=0,busy=false;
function ready(){
    return !busy && checkedFile && checkedFile===file.files[0] && (target===installed || confirm.checked);
}
async function inspect(){
    if(busy)return;
    const current=++generation,selected=file.files[0];
    checkedFile=null;target='';confirm.checked=false;send.disabled=true;
    form.elements.switchTo.value='';warning.hidden=true;error.hidden=true;error.textContent=invalidImage;
    if(!selected)return;
    try{
        const header=new Uint8Array(await selected.slice(0,312).arrayBuffer());
        if(current!==generation)return;
        if(header.length!==312 || header[0]!==233){error.hidden=false;return;}
        const marker=String.fromCharCode(...header.slice(288,304));
        if(marker===deviceMarker+'\0')target='EnvNode';
        if(marker===testerMarker+'\0')target='Tester';
        if(!target){error.hidden=false;return;}
        if(String(header[12] | (header[13]<<8))!==chip){
            error.textContent=de?'Firmware für einen anderen Prozessor.':'Firmware is for a different processor.';
            error.hidden=false;return;
        }
        if(String.fromCharCode(...header.slice(304))!==hardware+'\0'){
            error.textContent=de?'Hardwareziel fehlt oder passt nicht.':'Missing or incompatible hardware target.';
            error.hidden=false;return;
        }
        checkedFile=selected;
        el('otaSelected').textContent=target;
        warning.hidden=target===installed;
        send.disabled=!ready();
    }catch(e){if(current===generation)error.hidden=false;}
}
file.onchange=inspect;
confirm.onchange=()=>{send.disabled=!ready();};
function showProgress(size,fraction,elapsed){
    const percent=fraction===1?100:Math.floor(100*fraction);
    const bytes=size*fraction,rate=bytes/Math.max(elapsed,0.001);
    const mb=n=>(n/1e6).toFixed(2).replace('.',de?',':'.')+' MB';
    bar.value=percent;
    el('otaPercent').textContent=percent+' %';
    let stats=mb(bytes)+(de?' von ':' of ')+mb(size);
    if(bytes && elapsed>=0.25){
        stats+=' · '+Math.round(rate/1000)+' kB/s';
        if(fraction<1)stats+=(de?' · ca. ':' · about ')+Math.ceil((size-bytes)/rate)+(de?' s verbleibend':' s left');
    }
    el('otaStats').textContent=stats;
    if(fraction===1)phase.textContent=de?'Übertragung abgeschlossen. Warte auf Firmwareprüfung …':'Upload sent. Waiting for firmware verification …';
}
form.onsubmit=event=>{
    event.preventDefault();
    if(!ready())return;
    const size=checkedFile.size;
    form.elements.firmwareSize.value=size;
    form.elements.switchTo.value=target===installed?'':target;
    // Capture file and confirmation before disabling the controls.
    const body=new FormData(form),xhr=new XMLHttpRequest();
    busy=true;
    file.disabled=confirm.disabled=send.disabled=true;
    const actions=document.querySelectorAll('form[action="/restart"] button,form[action="/factory-reset"] button');
    actions.forEach(button=>button.disabled=true);
    panel.hidden=false;check.hidden=true;
    phase.textContent=de?'Firmware wird hochgeladen …':'Uploading firmware …';
    showProgress(size,0,0);
    const started=performance.now();
    const update=fraction=>showProgress(size,fraction,(performance.now()-started)/1000);
    const failed=()=>{
        if(!busy)return;
        busy=false;
        phase.textContent=de?'Upload nicht bestätigt. Bitte Verbindung und Firmware-Status prüfen.':'Upload not confirmed. Check the connection and firmware status.';
        check.hidden=false;
        actions.forEach(button=>button.disabled=false);
        file.disabled=confirm.disabled=false;
        file.value='';
        inspect();
    };
    xhr.upload.onprogress=e=>{
        if(!busy)return;
        // The browser counts multipart framing as well as file bytes.
        if(e.lengthComputable && e.total)update(Math.min(1,e.loaded/e.total));
        else bar.removeAttribute('value');
    };
    xhr.upload.onload=()=>{if(busy)update(1);};
    xhr.onerror=xhr.onabort=xhr.ontimeout=failed;
    xhr.onload=()=>{
        const main=xhr.response && xhr.response.querySelector('main');
        const result=xhr.status===200?'staged':xhr.status===400?'failed':'';
        if(!main || !result || !main.querySelector('[data-ota-result="'+result+'"]')){
            failed();return;
        }
        busy=false;
        document.querySelector('main').replaceWith(document.importNode(main,true));
        window.scrollTo(0,0);
    };
    try{
        xhr.open('POST',form.action);
        xhr.responseType='document';
        xhr.timeout=300000;
        xhr.send(body);
    }catch(e){failed();}
};
window.addEventListener('pageshow',inspect);
})();)OTA";

const char* webOtaStateName(OTAState state, Locale locale) {
    switch (state) {
        case OTAState::Idle: return webText(locale, TextId::Idle);
        case OTAState::Uploading: return webText(locale, TextId::Uploading);
        case OTAState::Verifying: return webText(locale, TextId::Verifying);
        case OTAState::FirmwareStaged: return webText(locale, TextId::FirmwareStaged);
        case OTAState::Failed: return webText(locale, TextId::Failed);
        default: return webText(locale, TextId::Unknown);
    }
}
String badge(const char* text, const char* style) {
    return "<span class='badge " + String(style) + "'>" + text + "</span>";
}
}
FirmwareWebRoutes::FirmwareWebRoutes(WebServer& server, IWebPagePresenter& pages,
    OTAService& ota, IDeviceRestart& restart, FirmwareWebBuildInfo build,
    ResetConfiguration resetConfiguration, FormatNumber formatNumber)
    : server_(server), pages_(pages), otaService_(ota), deviceRestart_(restart),
      build_(build), resetConfiguration_(resetConfiguration), formatNumber_(formatNumber) {}
void FirmwareWebRoutes::registerRoutes(WebServer& server) {
    server.on("/firmware", HTTP_GET, [this]() { handleFirmware(); });
    server.on("/firmware-upload.js", HTTP_GET, [this]() {
        if (!pages_.sendStaticContent("application/javascript; charset=utf-8", FirmwareUploadScript))
            server_.send(503, "text/plain", "Static content unavailable");
    });
    server.on("/firmware/upload", HTTP_POST,
        [this]() { handleFirmwareUpload(); }, [this]() { handleFirmwareUploadData(); });
    server.on("/restart", HTTP_POST, [this]() { handleRestart(); });
    server.on("/factory-reset", HTTP_POST, [this]() { handleFactoryReset(); });
}
const char* FirmwareWebRoutes::uiText(TextId id) const { return webText(pages_.webLocale(), id); }
String FirmwareWebRoutes::otaStatusHtml() const {
    String html;
    html.reserve(520);
    html = (String("<div class='kv'><span>") + uiText(TextId::OTAState) + "</span><span>");
    html += webOtaStateName(otaService_.state(), pages_.webLocale());
    html += (String("</span><span>") + uiText(TextId::UploadStatus) + "</span><span>");
    if (otaService_.totalBytesKnown()) {
        html += formatNumber_(otaService_.bytesReceived(), 0);
        html += " / ";
        html += formatNumber_(otaService_.totalBytes(), 0);
        html += (String(" ") + uiText(TextId::Bytes2));
        html += formatNumber_(otaService_.progressPercent(), 0);
        html += "%)";
    } else if (otaService_.bytesReceived() > 0) {
        html += formatNumber_(otaService_.bytesReceived(), 0);
        html += (String(" ") + uiText(TextId::BytesReceived));
    } else {
        html += "—";
    }
    html += (String("</span><span>") + uiText(TextId::RestartRequired) + "</span><span>");
    html += uiText(otaService_.restartRequired() ? TextId::Yes : TextId::No);
    html += "</span>";
    if (otaService_.state() == OTAState::Failed && !otaService_.lastError().isEmpty()) {
        html += (String("<span>") + uiText(TextId::LastError) + "</span><span>");
        html += escapeHtml(otaService_.lastError());
        html += "</span>";
    }
    html += "</div>";
    return html;
}

void FirmwareWebRoutes::handleFirmware() {
    String c;
    c.reserve(4096);
    const char* sourceStyle = build_.SourceDirty ? "warn"
        : String(build_.SourceState) == "clean" ? "good" : "warn";
    c += (String("<section class='card'><h2>") + uiText(TextId::RunningFirmware) + "</h2><div class='kv'><span>" + uiText(TextId::FirmwareVersion) + "</span><span>") + String(build_.SemanticVersion) + (String("</span><span>") + uiText(TextId::BuildIdentity) + "</span><span>") + build_.CompactIdentity + (String("</span><span>") + uiText(TextId::BuildNumber) + "</span><span>") + build_.BuildNumber + (String("</span><span>") + uiText(TextId::GitCommit) + "</span><span>") + build_.GitCommit + (String("</span><span>") + uiText(TextId::GitBranch) + "</span><span>") + escapeHtml(build_.GitBranch) + (String("</span><span>") + uiText(TextId::BuildTimestamp) + "</span><span>") + build_.BuildTimestampUtc + (String("</span><span>") + uiText(TextId::SourceState) + "</span><span>") + badge(build_.SourceDirty ? uiText(TextId::Dirty) : String(build_.SourceState) == "clean" ? uiText(TextId::Clean) : uiText(TextId::Unknown), sourceStyle) + (String("</span><span>") + uiText(TextId::StagedFirmware) + "</span><span>")+(otaService_.firmwareStaged()?uiText(TextId::ReadyForActivation):"—")+"</span></div>";
    if (otaService_.firmwareStaged()) c += (String("<p class='help'>") + uiText(TextId::StagedFirmwareVersionMetadataIsNotYetAvailable) + "</p>");
    c += (String("</section><section class='card'><h2>") + uiText(TextId::FirmwareUpdateStatus) + "</h2>") + otaStatusHtml() + "</section>";
    if (!otaService_.firmwareStaged() && !otaService_.busy()) {
        const bool de = pages_.webLocale() == Locale::GermanGermany;
        const char* installed = firmwareType(envnodeOtaTarget);
        c += String("<section class='card'><h2>") + uiText(TextId::UploadFirmware) + "</h2>";
        // The multipart parser exposes only fields received before the file.
        c += "<form id='otaForm' method='post' action='/firmware/upload' enctype='multipart/form-data'>"
             "<input type='hidden' name='firmwareSize' value='0'>"
             "<input type='hidden' name='switchTo' value=''><label>";
        c += uiText(TextId::FirmwareBinary);
        c += "<input id='firmwareFile' type='file' name='firmware' accept='.bin,application/octet-stream' required></label>"
             "<div id='otaWarning' class='notice warn' role='alert' hidden><strong>";
        c += de ? "Die ausgewählte Firmware ist für einen anderen Gerätetyp bestimmt." :
                  "The selected firmware is for a different device type.";
        c += de ? "</strong><p>Installiert: " : "</strong><p>Installed: ";
        c += installed;
        c += de ? "<br>Ausgewählt: " : "<br>Selected: ";
        c += "<b id='otaSelected'></b></p><label class='choice'><input type='checkbox' id='otaConfirm' autocomplete='off'>";
        c += de ? "Firmwarewechsel ausdrücklich bestätigen" : "I confirm the change of firmware type";
        c += "</label></div><p id='otaError' role='alert' hidden>";
        c += de ? "Keine gültige Firmware-Kennung gefunden. Bitte die BIN-Datei prüfen." :
                  "No valid firmware identifier found. Check the BIN file.";
        c += "</p><div class='actions'><button id='otaSend' disabled>";
        c += uiText(TextId::UploadFirmware);
        c += "</button></div></form><div id='otaProgress' hidden>"
             "<p id='otaPhase' role='status'></p>"
             "<progress id='otaBar' max='100' value='0' aria-labelledby='otaPhase' "
             "style='width:100%;height:1.2rem;accent-color:var(--good)'></progress>"
             "<p><strong id='otaPercent'></strong> <span id='otaStats'></span></p>"
             "<a id='otaCheck' href='/firmware' hidden>";
        c += de ? "Firmware-Status prüfen" : "Check firmware status";
        c += "</a></div></section><script defer src='/firmware-upload.js' data-installed='";
        c += installed;
        c += de ? "' data-lang='de'" : "' data-lang='en'";
        c += " data-hardware='" ENVNODE_OTA_TARGET_MARKER "' data-device-marker='" ENVNODE_DEVICE_MARKER "' data-tester-marker='" ENVNODE_TESTER_MARKER "' data-chip='";
        c += String(static_cast<unsigned>(InstalledFirmwareChip));
        c += "'></script>";
    }
    c += (String("<section class='card'><h2>") + uiText(TextId::Restart) + (String("</h2><form method='post' action='/restart' onsubmit='return confirm(globalThis.EnvNodeUi.RestartTheDeviceNow)'><button>") + uiText(TextId::RestartNow) + "</button></form></section><section class='card'><h2>") + uiText(TextId::FactoryReset) + (String("</h2><p>") + uiText(TextId::ThisPermanentlyRemovesAllStoredConfigurationAndRestarts) + "</p><form method='post' action='/factory-reset' onsubmit='return confirm(globalThis.EnvNodeUi.EraseALLConfigurationAndRestart)'><button class='danger'>") + uiText(TextId::FactoryReset) + "</button></form></section>");
    pages_.sendPage(uiText(TextId::Firmware), "/firmware", std::move(c));
}

void FirmwareWebRoutes::handleFirmwareUploadData() {
    HTTPUpload& upload = server_.upload();
    if (upload.status == UPLOAD_FILE_START) {
        firmwareUploadRequestAccepted_ = false;
        firmwareUploadRequestError_ = String();
        if (otaService_.busy()) {
            firmwareUploadRequestError_ = uiText(TextId::AnotherFirmwareUploadIsAlreadyActive);
            return;
        }
        if (otaService_.firmwareStaged()) {
            firmwareUploadRequestError_ = uiText(TextId::FirmwareIsAlreadyStagedAndAwaitingRestart);
            return;
        }
        if (upload.name != "firmware" || upload.filename.isEmpty()
            || !upload.filename.endsWith(".bin")) {
            firmwareUploadRequestError_ = uiText(TextId::SelectAValidPlatformIOFirmwareBinFile);
            otaService_.rejectUpload(firmwareUploadRequestError_.c_str());
            return;
        }
        const size_t expectedSize = static_cast<size_t>(server_.arg("firmwareSize").toInt());
        firmwareUploadRequestAccepted_ = otaService_.beginUpload(expectedSize);
        if (!firmwareUploadRequestAccepted_) {
            firmwareUploadRequestError_ = otaService_.lastError().isEmpty()
                ? String(uiText(TextId::FirmwareUploadCouldNotBeStarted)) : otaService_.lastError();
        }
        return;
    }
    if (!firmwareUploadRequestAccepted_) return;
    if (upload.status == UPLOAD_FILE_WRITE) {
        // The SDK emits a full first multipart block or the final short block.
        if (otaService_.bytesReceived() == 0) {
            const auto decision = checkFirmwareUpload(upload.buf, upload.currentSize,
                                                      server_.arg("switchTo").c_str());
            const bool de = pages_.webLocale() == Locale::GermanGermany;
            if (decision == FirmwareUploadDecision::InvalidImage) {
                otaService_.abortUpload(de ? "Ungültige oder fehlende Firmware-Kennung." :
                    "Invalid or missing firmware identifier.");
            } else if (decision == FirmwareUploadDecision::WrongChip) {
                otaService_.abortUpload(de ? "Firmware für einen anderen Prozessor." :
                    "Firmware is for a different processor.");
            } else if (decision == FirmwareUploadDecision::WrongHardware) {
                otaService_.abortUpload(de ? "Hardwareziel fehlt oder passt nicht." :
                    "Missing or incompatible hardware target.");
            } else if (decision == FirmwareUploadDecision::ConfirmationRequired) {
                otaService_.abortUpload(de ? "Firmwarewechsel nicht bestätigt." :
                    "Firmware type change was not confirmed.");
            }
            if (!otaService_.busy()) {
                firmwareUploadRequestAccepted_ = false;
                firmwareUploadRequestError_ = otaService_.lastError();
                return;
            }
        }
        if (!otaService_.writeChunk(upload.buf, upload.currentSize)) {
            firmwareUploadRequestAccepted_ = false;
            firmwareUploadRequestError_ = otaService_.lastError();
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (!otaService_.finishUpload()) {
            firmwareUploadRequestAccepted_ = false;
            firmwareUploadRequestError_ = otaService_.lastError();
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        otaService_.abortUpload(uiText(TextId::FirmwareUploadWasAbortedBeforeCompletion));
        firmwareUploadRequestAccepted_ = false;
        firmwareUploadRequestError_ = otaService_.lastError();
    }
}

void FirmwareWebRoutes::handleFirmwareUpload() {
    if (firmwareUploadRequestAccepted_ && otaService_.firmwareStaged()) {
        String content;
        content.reserve(520);
        content = (String("<div class='notice success' data-ota-result='staged'><strong>") + uiText(TextId::FirmwareUploadedSuccessfully) + "</strong><p>" + uiText(TextId::FirmwareIsStaged) + "</p><p>" + uiText(TextId::DeviceRestartIsRequiredToActivateTheNew) + "</p></div><div class='actions equal'><form method='post' action='/restart' onsubmit='return confirm(globalThis.EnvNodeUi.RestartTheDeviceNow)'><button>" + uiText(TextId::RestartNow) + "</button></form><a class='button' href='/firmware'>" + uiText(TextId::RestartLater) + "</a></div>");
        pages_.sendPage(uiText(TextId::FirmwareStaged), "/firmware", std::move(content));
        return;
    }
    const String reason = !firmwareUploadRequestError_.isEmpty()
        ? firmwareUploadRequestError_ : otaService_.lastError();
    String content;
    content.reserve(480 + reason.length());
    content = (String("<div class='notice error' data-ota-result='failed'><strong>") + uiText(TextId::FirmwareUpdateFailed2) + "</strong><p>");
    content += escapeHtml(reason.isEmpty() ? String(uiText(TextId::InvalidFirmwareUploadRequest)) : reason);
    content += (((String("</p><p>") + uiText(TextId::TheCurrentlyRunningFirmwareRemainsActive) + "</p></div><a class='button' href='/firmware'>")) + uiText(TextId::Back) + "</a>");
    pages_.sendPage(uiText(TextId::FirmwareUpdateFailed), "/firmware", std::move(content), 400);
}

void FirmwareWebRoutes::handleRestart() { if(otaService_.busy()){sendResult(uiText(TextId::RestartUnavailable),"/firmware",uiText(TextId::AFirmwareUploadIsCurrentlyActive),false);return;} deviceRestart_.requestDeviceRestart(); sendResult(uiText(TextId::Restarting),"/firmware",uiText(TextId::TheDeviceIsRestartingNow),true); performExplicitRestart(); }

void FirmwareWebRoutes::handleFactoryReset() { if(otaService_.busy()){sendResult(uiText(TextId::FactoryResetUnavailable),"/firmware",uiText(TextId::AFirmwareUploadIsCurrentlyActive),false);return;} if(!resetConfiguration_()){sendResult(uiText(TextId::FactoryResetFailed),"/firmware",uiText(TextId::StoredConfigurationCouldNotBeCleared),false);return;} deviceRestart_.requestDeviceRestart(); sendResult(uiText(TextId::FactoryResetComplete),"/firmware",uiText(TextId::ConfigurationErasedRestartingIntoProvisioningMode),true);performExplicitRestart(); }

void FirmwareWebRoutes::performExplicitRestart() { pages_.afterResponse([this]() {server_.client().flush();deviceRestart_.performDeviceRestart();}); }
}

namespace EnvNode {
void FirmwareWebRoutes::sendResult(const char* title, const char* route, const char* message, bool success) { sendWebResult(pages_, title, route, message, success); }
}
