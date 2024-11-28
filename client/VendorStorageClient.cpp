#include <VendorStorageClient.h>
#include <log/log.h>

namespace aidl::rockchip::aidl::vendorstorage {

#define VSDEBUG(...) if (debug_) ALOGD(__VA_ARGS__);

VendorStorageClient::VendorStorageClient() {
    const std::string instance = std::string() + IVendorStorage::descriptor + "/default";
    if (!AServiceManager_isDeclared(instance.c_str())) {
        ALOGE("VendorStorage service is not installed.");
        return;
    }
    vendorstorage = IVendorStorage::fromBinder(
      SpAIBinder(AServiceManager_waitForService(instance.c_str())));

    if (vendorstorage == nullptr) {
      ALOGE("Failed to get service VendorStorage");
      return;
    }

    VendorStorageRequest request;
    VendorStorageResponse response;
    request.cmd = VendorStorageCmd::CMD_INIT;
    vendorstorage->run(request, &response);
    ALOGI("Initial with ret: %s", response.toString().c_str());
}

int VendorStorageClient::read(uint32_t id, char* pbuf, uint32_t size) {
    if (vendorstorage == nullptr) {
        ALOGE("VendorStorage service is not initialized.");
        return -1;
    }
    VendorStorageRequest request;
    VendorStorageResponse response;

    request.buf_size = size;
    request.cmd = VendorStorageCmd::CMD_READ;
    request.id = id;
    VSDEBUG("Request: %s", request.toString().c_str());

    vendorstorage->run(request, &response);
    VSDEBUG("Response: %s", response.toString().c_str());

    std::string result(response.buf.begin(), response.buf.begin() + response.buf_size);
    strcpy(pbuf, result.c_str());
    return 0;
}

int VendorStorageClient::write(uint32_t id, const char* pbuf, uint32_t size) {
    if (vendorstorage == nullptr) {
        ALOGE("VendorStorage service is not initialized.");
        return -1;
    }
    VendorStorageRequest request;
    VendorStorageResponse response;

    std::vector<uint8_t> requestValue(pbuf, pbuf + size);
    request.cmd = VendorStorageCmd::CMD_WRITE;
    request.id = id;
    request.buf = requestValue;
    request.buf_size = size;

    VSDEBUG("Request: %s", request.toString().c_str());

    vendorstorage->run(request, &response);
    VSDEBUG("Response: %s", response.toString().c_str());

    return 0;
}

int VendorStorageClient::readCached(const char* key, char* pbuf, uint32_t size) {
    if (vendorstorage == nullptr) {
        ALOGE("VendorStorage service is not initialized.");
        return -1;
    }
    VendorStorageRequest request;
    VendorStorageResponse response;

    request.buf_size = size;
    request.cmd = VendorStorageCmd::CMD_READ;
    request.id = 0;
    VSDEBUG("Request: %s", request.toString().c_str());

    vendorstorage->runWithCached(request, key, &response);
    VSDEBUG("Response: %s", response.toString().c_str());

    std::string result(response.buf.begin(), response.buf.begin() + response.buf_size);
    strcpy(pbuf, result.c_str());
    return 0;
}

int VendorStorageClient::writeCached(const char* key, const char* pbuf, uint32_t size) {
    if (vendorstorage == nullptr) {
        ALOGE("VendorStorage service is not initialized.");
        return -1;
    }
    VendorStorageRequest request;
    VendorStorageResponse response;

    std::vector<uint8_t> requestValue(pbuf, pbuf + size);
    request.cmd = VendorStorageCmd::CMD_WRITE;
    request.id = 0;
    request.buf = requestValue;
    request.buf_size = size;
    VSDEBUG("Request: %s", request.toString().c_str());

    vendorstorage->runWithCached(request, key, &response);
    VSDEBUG("Response: %s", response.toString().c_str());

    return 0;
}
} // namespace
