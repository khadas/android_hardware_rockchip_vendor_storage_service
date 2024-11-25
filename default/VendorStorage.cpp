#include "VendorStorage.h"

#include <log/log.h>
#include <vendor_storage.h>
#include <sys/stat.h>
namespace aidl {
namespace rockchip {
namespace aidl {
namespace vendorstorage {
namespace impl {

VendorStorage::VendorStorage() {
    ALOGI("Initial VendorStorage class.");
}

/**
 * Top level exceptions types for Android binder errors, mapping to Java
 * exceptions. Also see Parcel.java.
 */
// enum {
//     EX_NONE = 0,
//     EX_SECURITY = -1,
//     EX_BAD_PARCELABLE = -2,
//     EX_ILLEGAL_ARGUMENT = -3,
//     EX_NULL_POINTER = -4,
//     EX_ILLEGAL_STATE = -5,
//     EX_NETWORK_MAIN_THREAD = -6,
//     EX_UNSUPPORTED_OPERATION = -7,
//     EX_SERVICE_SPECIFIC = -8,
//     EX_PARCELABLE = -9,

//     /**
//      * This is special, and indicates to native binder proxies that the
//      * transaction has failed at a low level.
//      */
//     EX_TRANSACTION_FAILED = -129,
// };

::ndk::ScopedAStatus VendorStorage::run(const VendorStorageRequest& request, VendorStorageResponse* response) {
    // 会自动生成toString方法
    // ALOGD("Receive request cmd: %s", request.toString().c_str());
    int ret = 0;
    switch (request.cmd) {
        case VendorStorageCmd::CMD_INIT: {
            std::vector<uint8_t> responseValue(1);
            ret = vendor_storage_init();
            responseValue[0] = ret;
            response->id = 0;
            response->buf_size = 1;
            response->buf = responseValue;
            initial = (ret == 0);
            ALOGI("initial ret: %d", ret);
            break;
        }
        case VendorStorageCmd::CMD_WRITE: {
            if (initial) {
                // 把返回值给调用者
                std::vector<uint8_t> responseValue(1);
                ret = emmc_vendor_write(request.id, (void *)request.buf.data(), request.buf_size);
                responseValue[0] = ret;
                response->id = request.id;
                response->buf = responseValue;
                response->buf_size = 1;
            } else {
                ALOGE("Please call CMD_INIT first!");
                ret = -5; // EX_ILLEGAL_STATE
            }
            break;
        }
        case VendorStorageCmd::CMD_READ: {
            if (initial) {
                // 把返回值给调用者
                int req_len = request.buf_size;
                std::vector<uint8_t> responseValue(req_len);
                int size = emmc_vendor_read(request.id, responseValue.data(), req_len);
                ret = (size > 0) ? 0 : size;
                response->id = request.id;
                response->buf = responseValue;
                response->buf_size = size;
            } else {
                ALOGE("Please call CMD_INIT first!");
                ret = -5;
            }
            break;
        }
        default: break;
    }
    if (ret == 0) {
        return ::ndk::ScopedAStatus::ok();
    } else {
        ALOGE("failed to run cmd (ret = %d): %s", ret, request.toString().c_str());
        return ::ndk::ScopedAStatus::fromExceptionCodeWithMessage(ret, "Error from AIDL HAL");
    }

}

::ndk::ScopedAStatus VendorStorage::runWithCached(const VendorStorageRequest& request, const std::string& cachePath, VendorStorageResponse* response) {
    // 会自动生成toString方法
    // ALOGD("Receive request cmd: %s", request.toString().c_str());
    int ret = 0;
    std::string realPath = "/data/vendor/vendorstorage/" + cachePath;
    mode_t new_umask = 0007;
    mode_t old_umask = umask(new_umask);
    ALOGI("Try changing umask from %04o to %04o", old_umask, new_umask);

    switch (request.cmd) {
        case VendorStorageCmd::CMD_WRITE: {
            // 把返回值给调用者
            std::vector<uint8_t> responseValue(sizeof(int));
            int fd = open(realPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0640);
            if (fd < 0) {
                ret = -4;
                ALOGE("Failed to open %s, %s", realPath.c_str(), strerror(errno));
                break;
            }
            int totalWritten = 0;
            while (totalWritten < request.buf_size) {
                int len = write(fd, request.buf.data() + totalWritten, request.buf_size - totalWritten);
                if (len < 0) {
                    ALOGE("Failed to save data to %s", realPath.c_str());
                    ret = -4;
                    close(fd);
                    break;
                }
                totalWritten += len;
            }
            memcpy(responseValue.data(), &totalWritten, sizeof(int));

            responseValue[0] = ret;
            response->id = request.id;
            response->buf = responseValue;
            response->buf_size = sizeof(int);
            close(fd);
            break;
        }
        case VendorStorageCmd::CMD_READ: {
            int fd = open(realPath.c_str(), O_RDONLY);
            if (fd < 0) {
                ALOGE("Failed to open %s, %s", realPath.c_str(), strerror(errno));
                response->id = request.id;
                std::vector<uint8_t> responseValue(0);
                response->buf = responseValue;
                response->buf_size = 0;
                break;
            }
            // 把返回值给调用者
            int req_len = request.buf_size;
            std::vector<uint8_t> responseValue(req_len);

            int totalRead = 0;
            while (totalRead < req_len) {
                int size = read(fd, responseValue.data() + totalRead, req_len - totalRead);
                if (size < 0) {
                    ALOGE("Failed to read from %s, %s", realPath.c_str(), strerror(errno));
                    ret = -2;
                    close(fd);
                    break;
                }
                if (size == 0) break; // EOF
                totalRead += size;
            }

            if (totalRead >= 0) {
                responseValue.resize(totalRead);
                response->id = request.id;
                response->buf = responseValue;
                response->buf_size = totalRead;
                ret = 0; // SUCCESS
            }
            close(fd);
            break;
        }
        default: break;
    }
    if (ret == 0) {
        return ::ndk::ScopedAStatus::ok();
    } else {
        ALOGE("failed to run cmd (ret = %d): %s", ret, request.toString().c_str());
        return ::ndk::ScopedAStatus::fromExceptionCodeWithMessage(ret, "Error from AIDL HAL");
    }

}

::ndk::ScopedAStatus VendorStorage::registerCallback(const std::shared_ptr<IVendorStorageRunCallback>& callback) {
    ALOGI("registerCallback...");
    if (callback == nullptr) {
        ALOGI("registerCallback failed, nullptr!");
        return ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }

    {
        std::lock_guard<decltype(callbacks_lock_)> lock(callbacks_lock_);
        callbacks_.emplace_back(callback);
        // unlock
    }
    ALOGI("registerCallback OK!");
    return ndk::ScopedAStatus::ok();
}
::ndk::ScopedAStatus VendorStorage::unregisterCallback(const std::shared_ptr<IVendorStorageRunCallback>& callback) {
    if (callback == nullptr) {
        // For now, this shouldn't happen because argument is not nullable.
        return ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }

    std::lock_guard<decltype(callbacks_lock_)> lock(callbacks_lock_);

    auto matches = [callback](const auto& list) {
        return list->asBinder() == callback->asBinder();  // compares binder object
    };
    auto it = std::remove_if(callbacks_.begin(), callbacks_.end(), matches);
    bool removed = (it != callbacks_.end());
    callbacks_.erase(it, callbacks_.end());  // calls unlinkToDeath on deleted callbacks.
    return removed ? ndk::ScopedAStatus::ok()
                   : ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
}
}
}  // namespace vendorstorage
}  // namespace aidl
}  // namespace rockchip
}  // namespace aidl
