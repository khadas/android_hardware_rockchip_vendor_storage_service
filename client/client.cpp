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
  class VendorStorageAidl {
    public:
      // callback define
      class VendorStorageCB : public BnVendorStorageRunCallback {
      public:
        VendorStorageAidl& aidl_;
        VendorStorageCB(VendorStorageAidl& parent):aidl_(parent){};
        ::ndk::ScopedAStatus asyncDone(const VendorStorageResponse& response) override {
          aidl_.notify();
          cout << "Received " << response.toString() << endl;
          return ScopedAStatus::ok();
        }
      };

    int Setup() {
      const std::string instance = std::string() + IVendorStorage::descriptor + "/default";
      vendorstorage = IVendorStorage::fromBinder(
        SpAIBinder(AServiceManager_waitForService(instance.c_str())));
      if (vendorstorage == nullptr) {
        cout << "Failed to get service VendorStorage" << endl;
        return -1;
      }
      // register callback
      cb = SharedRefBase::make<VendorStorageCB>(*this);
      vendorstorage->registerCallback(cb);
      VendorStorageRequest request;
      VendorStorageResponse response;
      request.cmd = VendorStorageCmd::CMD_INIT;
      vendorstorage->run(request, &response);
      cout << "Initial with ret: " << response.toString() << endl;
      return 0;
    }

    // call func via aidl
    void run(const VendorStorageRequest& req, VendorStorageResponse* resp) {
      vendorstorage->run(req, resp);
    }

    void runWithCached(const VendorStorageRequest& req, VendorStorageResponse* resp, std::string cachePath) {
      vendorstorage->runWithCached(req, cachePath, resp);
    }

    // Used as a mechanism to inform the test about data/event callback.
    inline void notify() {
      std::unique_lock<std::mutex> lock(vendorstorage_mtx);
      vendorstorage_count++;
      vendorstorage_cv.notify_one();
    }

    // Test code calls this function to wait for data/event callback.
    inline std::cv_status wait() {
      std::unique_lock<std::mutex> lock(vendorstorage_mtx);
      std::cv_status status = std::cv_status::no_timeout;
      auto now = std::chrono::system_clock::now();
      while (vendorstorage_count == 0) {
        status =
            vendorstorage_cv.wait_until(lock, now + std::chrono::seconds(20));
        if (status == std::cv_status::timeout) {
          cout << "timeout" << endl;
          return status;
        }
      }
      vendorstorage_count--;
      return status;
    }

    // member
    std::shared_ptr<IVendorStorage> vendorstorage;
    std::shared_ptr<IVendorStorageRunCallback> cb;
    std::mutex vendorstorage_mtx;
    std::condition_variable vendorstorage_cv;
    int vendorstorage_count = 0;
  }; // VendorStorageAidl class
}

using aidl::rockchip::aidl::vendorstorage::VendorStorageAidl;

int main(int argc, char **argv) {
    // ABinderProcess_setThreadPoolMaxThreadCount(2);
    // default thread pool is 10
    ABinderProcess_startThreadPool();

    // Initial and set callback
    VendorStorageAidl aidl = VendorStorageAidl();
    aidl.Setup();

    if (argc < 3) {
        cout << "Usage: " << argv[0] << " r <id> # Read from vendor storage" << endl;
        cout << "Usage: " << argv[0] << " w <id> <data> # Write to vendor storage" << endl;
        cout << "Usage: " << argv[0] << " rc <id> # Read from vendor storage cached" << endl;
        cout << "Usage: " << argv[0] << " wc <id> <data> # Write to vendor storage cached" << endl;
        return -1;
    }
    std::string command = argv[1];
    if (command == "r") {
        VendorStorageRequest request;
        VendorStorageResponse response;
        request.buf_size = 256;
        request.cmd = VendorStorageCmd::CMD_READ;
        request.id = std::stoi(argv[2]);
        aidl.run(request, &response);
        cout << "Read from vendorstorage: " << request.toString() << endl;
        cout << "Response: " << response.toString() << endl;

        std::string result(response.buf.begin(), response.buf.begin() + response.buf_size);
        cout << "Read Result: " << result << endl;
    } else if (command == "rc") {
        VendorStorageRequest request;
        VendorStorageResponse response;
        request.buf_size = 256;
        request.cmd = VendorStorageCmd::CMD_READ;
        request.id = std::stoi(argv[2]);
        aidl.runWithCached(request, &response, "test");
        cout << "Read from vendorstorage: " << request.toString() << endl;
        cout << "Response: " << response.toString() << endl;

        std::string result(response.buf.begin(), response.buf.begin() + response.buf_size);
        cout << "Read Result: " << result << endl;
    } else if (command == "w" && argc > 3) {
        VendorStorageRequest request;
        VendorStorageResponse response;
        char *data = argv[3];
        int data_len = strlen(data);
        std::vector<uint8_t> requestValue(data, data + data_len);

        request.cmd = VendorStorageCmd::CMD_WRITE;
        request.id = std::stoi(argv[2]);
        request.buf = requestValue;
        request.buf_size = data_len;
        aidl.run(request, &response);
        cout << "Write to vendorstorage: " << request.toString() << endl;
        cout << "Response: " << response.toString() << endl;
    } else if (command == "wc" && argc > 3) {
        VendorStorageRequest request;
        VendorStorageResponse response;
        char *data = argv[3];
        int data_len = strlen(data);
        std::vector<uint8_t> requestValue(data, data + data_len);

        request.cmd = VendorStorageCmd::CMD_WRITE;
        request.id = std::stoi(argv[2]);
        request.buf = requestValue;
        request.buf_size = data_len;
        aidl.runWithCached(request, &response, "test");
        cout << "Write to vendorstorage: " << request.toString() << endl;
        cout << "Response: " << response.toString() << endl;
    }

    // We can also add wait here to accept data from callback
    return 0;
}
