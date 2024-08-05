# 把aidl service和测试的client bin编译到固件中
PRODUCT_PACKAGES += \
    rockchip.aidl.vendorstorage-service
# Test client    AidlVendorStorageClient
# 可以使用Apex, 方便调试，但如果使用Apex出货，请务必替换签名，
# 否则会被被人轻易入侵，读写vendor storage!
#    com.rockchip.hardware.vendorstorages \

# 在system中注册这个服务
DEVICE_FRAMEWORK_COMPATIBILITY_MATRIX_FILE += hardware/rockchip/vendor_storage_service/default/frameworks_rockchip.aidl.vendorstorage-service.xml

# SELinux配置
BOARD_SEPOLICY_DIRS += hardware/rockchip/vendor_storage_service/default/sepolicy
