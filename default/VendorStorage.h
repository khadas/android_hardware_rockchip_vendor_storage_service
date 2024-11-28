#pragma once

// Bn*.h是通过aidl的编译，自动生成的，可以在out下面找到
#include <aidl/rockchip/aidl/vendorstorage/BnVendorStorage.h>

namespace aidl {
namespace rockchip {
namespace aidl {
namespace vendorstorage {
namespace impl {

using ::aidl::rockchip::aidl::vendorstorage::VendorStorageCmd;
using ::aidl::rockchip::aidl::vendorstorage::VendorStorageRequest;
using ::aidl::rockchip::aidl::vendorstorage::VendorStorageResponse;
using ::aidl::rockchip::aidl::vendorstorage::IVendorStorageRunCallback;

// 实现接口，Bn*是通过aidl的编译，自动生成的class
// 可以在out下面找到
class VendorStorage : public BnVendorStorage {
public:
    // 如果有需要修改初始化一些参数，自己修改构造函数
    VendorStorage();

    // Methods from ::rockchip::aidl::vendorstorage::IVendorStorage follow.
    ::ndk::ScopedAStatus run(const VendorStorageRequest& request, VendorStorageResponse* response) override;
    ::ndk::ScopedAStatus registerCallback(const std::shared_ptr<IVendorStorageRunCallback>& callback) override;
    ::ndk::ScopedAStatus unregisterCallback(const std::shared_ptr<IVendorStorageRunCallback>& callback) override;
    ::ndk::ScopedAStatus runWithCached(const VendorStorageRequest& request, const std::string& cachePath, VendorStorageResponse* response) override;
private:
    std::mutex callbacks_lock_;
    std::vector<std::shared_ptr<IVendorStorageRunCallback>> callbacks_;
    std::mutex results_lock_;
    std::vector<VendorStorageResponse> results_;
    bool initial = false;
};

}
}  // namespace vendorstorage
}  // namespace aidl
}  // namespace rockchip
}  // namespace aidl
