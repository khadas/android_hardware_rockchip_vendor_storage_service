#include <aidl/rockchip/aidl/vendorstorage/IVendorStorage.h>
#include <aidl/rockchip/aidl/vendorstorage/BnVendorStorageRunCallback.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#include <stdlib.h>

#include <chrono>
#include <condition_variable>
#include <mutex>

using ::aidl::rockchip::aidl::vendorstorage::IVendorStorage;
using ::aidl::rockchip::aidl::vendorstorage::VendorStorageCmd;
using ::aidl::rockchip::aidl::vendorstorage::VendorStorageRequest;
using ::aidl::rockchip::aidl::vendorstorage::VendorStorageResponse;
using ::aidl::rockchip::aidl::vendorstorage::IVendorStorageRunCallback;

using ::ndk::SpAIBinder;
using namespace std;

using ndk::SharedRefBase;
using ndk::ScopedAStatus;

namespace aidl::rockchip::aidl::vendorstorage {
  class VendorStorageClient {
    public:
    VendorStorageClient();

    void setDebug(bool debug) {
        debug_ = debug;
    }

    // call func via aidl
    int read(uint32_t id, char* pbuf, uint32_t size);
    int write(uint32_t id, const char* pbuf, uint32_t size);
    int readCached(const char* key, char* pbuf, uint32_t size);
    int writeCached(const char* key, const char* pbuf, uint32_t size);

    private:
    // member
    std::shared_ptr<IVendorStorage> vendorstorage;
    bool debug_;
  }; // VendorStorageClient class
}
