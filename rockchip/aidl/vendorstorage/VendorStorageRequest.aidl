package rockchip.aidl.vendorstorage;

import rockchip.aidl.vendorstorage.VendorStorageCmd;

@VintfStability
parcelable VendorStorageRequest {
    int id;
    VendorStorageCmd cmd;
    byte[] buf;
    int buf_size;
}
