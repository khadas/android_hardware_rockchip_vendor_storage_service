package rockchip.aidl.vendorstorage;

import rockchip.aidl.vendorstorage.VendorStorageCmd;
import rockchip.aidl.vendorstorage.VendorStorageRequest;
import rockchip.aidl.vendorstorage.VendorStorageResponse;
import rockchip.aidl.vendorstorage.IVendorStorageRunCallback;

@VintfStability
interface IVendorStorage {
    const int STATUS_FAILED = 1;
    const int STATUS_SUCCESSFULLY = 2;
    VendorStorageResponse run(in VendorStorageRequest request);
    void registerCallback(in IVendorStorageRunCallback callback);
    void unregisterCallback(in IVendorStorageRunCallback callback);
    VendorStorageResponse runWithCached(in VendorStorageRequest request, String cachePath);
}
