// EnvNode: see repository LICENSE.
#include "WebHost.h"
#include "WebDataHeap.h"
#include "WebFavicon.h"
#include "WebPageFrame.h"
#include "WebStyle.h"
#include <cstring>
#if defined(ARDUINO_ARCH_ESP32)
#include <sys/socket.h>
#include <cerrno>
#endif
namespace EnvNode {
WebHost::WebHost(ILogger& logger, IWiFiService& wifi, uint16_t port)
    : logger_(logger), wifi_(wifi), server_(port) {}
WebServer& WebHost::server() { return server_; }
void WebHost::registerRoutes(IWebRoutes& routes) { routes.registerRoutes(server_); }
void WebHost::begin() {
    server_.on("/favicon.png", HTTP_GET, [this]() {
        server_.sendHeader("Cache-Control", "public, max-age=86400");
        server_.send_P(200, PSTR("image/png"), reinterpret_cast<const char*>(WebFaviconPng),
                       sizeof(WebFaviconPng));
    });
    server_.on("/apple-touch-icon.png", HTTP_GET, [this]() {
        server_.sendHeader("Cache-Control", "public, max-age=86400");
        server_.send_P(200, PSTR("image/png"), reinterpret_cast<const char*>(WebTouchIconPng),
                       sizeof(WebTouchIconPng));
    });
    server_.on("/style.css", HTTP_GET, [this]() {
        server_.sendHeader("Cache-Control", "public, max-age=86400");
        sendResponse(String(),String(),200,"text/css",sharedWebStyle());
    });
    server_.begin();
    logger_.info("Web administration started");
}
void WebHost::sendStaticContent(const char* type,const char* bytes) {
    if(!administrationAvailable() || !bytes) {
        server_.send(503,"text/plain","Static content unavailable");return;
    }
    server_.sendHeader("Cache-Control","no-cache");
    sendResponse(String(),String(),200,type,bytes);
}
void WebHost::afterResponse(std::function<void()> action) {
    if(!response_.active() && !arduinoResponseSent_) {action();return;}
    if(arduinoResponseSent_)afterResponseAt_=millis();
    afterResponse_=std::move(action);
}
void WebHost::loop() {
    if(afterResponse_ && !response_.active()) {
        if(millis()-afterResponseAt_>=200) {auto action=std::move(afterResponse_);afterResponse_=nullptr;action();}
        return;
    }
    if(response_.active()) {serviceResponse();return;}
    successfulFirmwareUpload_=false;
    server_.beginMeasurement();headerRenderMs_=0;arduinoResponseSent_=false;
    const uint32_t started=millis();
    server_.handleClient();
    const uint32_t elapsed=millis()-started;
    if(elapsed>=1000 && !successfulFirmwareUpload_) logger_.warnf(
        "Web request slow: elapsed_ms=%lu route=%s first_write_ms=%lu send_ms=%lu header_ms=%lu bytes=%u heap8=%u largest8=%u",
        static_cast<unsigned long>(elapsed),server_.responseRoute().isEmpty() ? "(no response)" : server_.responseRoute().c_str(),
        static_cast<unsigned long>(server_.firstWriteMs()),static_cast<unsigned long>(server_.writeMs()),
        static_cast<unsigned long>(headerRenderMs_),static_cast<unsigned>(server_.writtenBytes()),
        webFreeHeap8(),webLargestHeap8());
    if(response_.active())serviceResponse();
}
bool WebHost::administrationAvailable() const {
    return wifi_.inSetupAccessPointMode() || wifi_.connected();
}
void WebHost::sendPage(const std::function<String()>& renderHeader,
    WebBody content, int status, const char* unavailableMessage,
    const char* renderFailureMessage) {
    if (!administrationAvailable()) {
        server_.send(503, "text/plain", unavailableMessage);
        return;
    }
    const uint32_t started=millis();
    String header = renderHeader();
    headerRenderMs_+=millis()-started;
    const char* footer = webPageFooter();
    if (header.isEmpty() || !content.length()) {
        logger_.errorf("Web page rendering failed: route=%.40s header=%u content=%u heap8=%u largest8=%u",
            server_.uri().c_str(), static_cast<unsigned>(header.length()), static_cast<unsigned>(content.length()),
            webFreeHeap8(), webLargestHeap8());
        server_.send(503, "text/plain", renderFailureMessage);
        return;
    }
    sendResponse(std::move(header),std::move(content),status,"text/html; charset=utf-8",footer);
}
void WebHost::sendResponse(String header,WebBody content,int status,const char* type,const char* footer) {
    if(response_.active()) {logger_.errorf("HTTP response already active: route=%.40s heap8=%u largest8=%u",
        server_.uri().c_str(), webFreeHeap8(), webLargestHeap8());return;}
    successfulFirmwareUpload_ = status == 200 && server_.uri() == "/firmware/upload";
    const size_t footerSize = strlen(footer);
    String wireHeader;
    server_.prepareDeferredHeader(wireHeader, status, type,
        header.length() + content.length() + footerSize);
    if (arduinoResponsesReady_ && arduinoResponsesReady_()) {
        arduinoResponseSent_ = true;
        const size_t expected = wireHeader.length() + header.length() + content.length() + footerSize;
        const size_t before = server_.writtenBytes();
        const auto write = [&](const char* data, size_t length) {
            if (!length) return true;
            const size_t sent = server_.writtenBytes();
            server_.sendContent(data, length);
            return server_.writtenBytes() - sent == length;
        };
        bool ok = write(wireHeader.c_str(), wireHeader.length()) && write(header.c_str(), header.length());
        while (ok && content.length()) {
            ok = write(content.data(), content.frontSize());
            content.pop();
        }
        if (ok) write(footer, footerSize);
        const size_t written = server_.writtenBytes() - before;
        if (written != expected)
            logger_.warnf("HTTP Arduino response incomplete: route=%.40s sent=%u expected=%u heap8=%u largest8=%u",
                server_.uri().c_str(), static_cast<unsigned>(written), static_cast<unsigned>(expected),
                webFreeHeap8(), webLargestHeap8());
        return;
    }
    responseClient_=server_.client();responseRoute_=server_.uri();
    responseSteps_=responseBlocked_=responseMaxGapMs_=responseMaxStepMs_=0;
    responseLastStepMs_=millis();
    responseWriteErrno_=0;
    if(wireHeader.length()>2048 || !wireHeader.endsWith("\r\n\r\n")
        || !response_.begin(std::move(wireHeader),std::move(header),std::move(content),footer,millis())) {
        logger_.warnf("HTTP response aborted: route=%.40s reason=buffer_limit_or_allocation heap8=%u largest8=%u",
            responseRoute_.c_str(), webFreeHeap8(), webLargestHeap8());
        responseClient_.stop();
    }
}
bool WebHost::connected() {return responseClient_.connected();}
int WebHost::send(const char* data,size_t size) {
#if defined(ARDUINO_ARCH_ESP32)
    const int result=::send(responseClient_.fd(),data,size,MSG_DONTWAIT);
    responseWriteErrno_ = result < 0 ? errno : 0;
    if(result<0 && (responseWriteErrno_==EAGAIN || responseWriteErrno_==EWOULDBLOCK
        || responseWriteErrno_==EINTR))return 0;
    return result;
#else
    return responseClient_.sendNonblocking(data,size);
#endif
}
void WebHost::serviceResponse() {
    const uint32_t now=millis();
    const uint32_t gap=now-responseLastStepMs_;
    if(gap>responseMaxGapMs_)responseMaxGapMs_=gap;
    responseLastStepMs_=now;
    const size_t before=response_.sent();
    const auto state=response_.step(*this,now);
    const uint32_t stepMs=millis()-now;
    if(stepMs>responseMaxStepMs_)responseMaxStepMs_=stepMs;
    ++responseSteps_;
    if(state==HttpResponseState::More && response_.sent()==before)++responseBlocked_;
    if(state==HttpResponseState::More)return;
    const uint32_t elapsed=now-response_.started();
    if(state!=HttpResponseState::Complete || elapsed>=1000) {
        char message[256];
        snprintf(message,sizeof(message),
            "HTTP response %s: route=%.40s elapsed_ms=%lu sent=%u expected=%u state=%u steps=%lu blocked_steps=%lu max_gap_ms=%lu max_step_ms=%lu heap8=%u largest8=%u errno=%d",
            state==HttpResponseState::Complete?"complete":"aborted",responseRoute_.c_str(),
            static_cast<unsigned long>(elapsed),static_cast<unsigned>(response_.sent()),
            static_cast<unsigned>(response_.expected()),static_cast<unsigned>(state),
            static_cast<unsigned long>(responseSteps_),static_cast<unsigned long>(responseBlocked_),
            static_cast<unsigned long>(responseMaxGapMs_),static_cast<unsigned long>(responseMaxStepMs_),
            webFreeHeap8(),webLargestHeap8(),
            responseWriteErrno_);
        logger_.log(state==HttpResponseState::Complete?LogLevel::Info:LogLevel::Warn,message);
    }
    responseClient_.stop();responseRoute_=String();afterResponseAt_=now;
}
}
