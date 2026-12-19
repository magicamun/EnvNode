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
    memcpy(upload.buf+FirmwareHardwareOffset,ENVNODE_OTA_TARGET_MARKER,FirmwareHardwareSize);
    auto submit=[&](const char* marker, uint16_t chip, const char* confirmation, size_t length){
        server.arguments["switchTo"]=confirmation;
        upload.buf[0]=0xe9;
        upload.buf[12]=chip & 0xff;
        upload.buf[13]=chip >> 8;
        upload.currentSize=length;
        memcpy(upload.buf+FirmwareTargetOffset,marker,16);
        event(UPLOAD_FILE_START);
        event(UPLOAD_FILE_WRITE);
        event(UPLOAD_FILE_END);
    };
    auto rejected=[&](){
        TEST_ASSERT_EQUAL(OTAState::Failed,ota.state());
        TEST_ASSERT_EQUAL(0,ota.bytesReceived());
        TEST_ASSERT_FALSE(ota.restartRequired());
    };
    const char* installed=firmwareType(envnodeOtaTarget);
    for(const char* confirmation : {"","true",installed}){
        submit(otherMarker,0,confirmation,512);
        rejected();
    }
    submit("EnvNode:Other01",0,otherType,512);
    rejected();
    submit(otherMarker,0,otherType,303);
    rejected();
    submit(otherMarker,0,otherType,FirmwareHeaderBytes-1);
    rejected();
    upload.buf[FirmwareHardwareOffset+6]='2';
    submit(otherMarker,0,otherType,512);
    rejected();
    submit(envnodeOtaTarget,0,installed,512);
    rejected();
    upload.buf[FirmwareHardwareOffset+6]='1';
    for(uint16_t chip : {9,256,65535}){
        submit(envnodeOtaTarget,chip,installed,512);
        rejected();
        submit(otherMarker,chip,otherType,512);
        rejected();
    }
    submit(otherMarker,0,otherType,512);
    TEST_ASSERT_TRUE(ota.firmwareStaged());
    TEST_ASSERT_EQUAL(512,ota.bytesReceived());
    TEST_ASSERT_TRUE(ota.restartRequired());
}
