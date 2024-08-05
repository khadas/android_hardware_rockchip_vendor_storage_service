package rockchip.aidl.vendorstorage;

import rockchip.aidl.vendorstorage.VendorStorageResponse;

@VintfStability
interface IVendorStorageRunCallback {
    oneway void asyncDone(in VendorStorageResponse response);
}
