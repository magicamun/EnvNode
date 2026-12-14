// EnvNode: see repository LICENSE.
#pragma once

// Exercise the real registered upload callback on both device targets.
static void checkFirmwareSwitch(WebServer& server, OTAService& ota,
                                const char* otherMarker, const char* otherType) {
    auto& upload=server.uploadState;
    upload.name="firmware";
    upload.filename="renamed.bin";
    server.arguments["firmwareSize"]="512";
    auto event=[&](HTTPUploadStatus status){
        upload.status=status;
        server.uploadEvent("/firmware/upload");
    };
    for(int attempt=0;attempt<6;++attempt){
        server.arguments["switchTo"]=attempt==0?"":attempt==1?"true":
            attempt==2?firmwareType(envnodeOtaTarget):otherType;
        upload.buf[0]=0xe9;
        upload.currentSize=attempt==4?300:512;
        memcpy(upload.buf+FirmwareTargetOffset,attempt==3?"EnvNode:Other01":otherMarker,16);
        event(UPLOAD_FILE_START);
        event(UPLOAD_FILE_WRITE);
        event(UPLOAD_FILE_END);
        if(attempt<5){
            TEST_ASSERT_EQUAL(OTAState::Failed,ota.state());
            TEST_ASSERT_EQUAL(0,ota.bytesReceived());
            TEST_ASSERT_FALSE(ota.restartRequired());
        }
    }
    TEST_ASSERT_TRUE(ota.firmwareStaged());
    TEST_ASSERT_EQUAL(512,ota.bytesReceived());
    TEST_ASSERT_TRUE(ota.restartRequired());
}
