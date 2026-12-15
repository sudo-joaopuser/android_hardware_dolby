/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.dolby.media.c2-service"

#include <C2Component.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <codec2/aidl/ComponentStore.h>
#include <log/log.h>

#include <csignal>
#include <memory>
#include <string>

namespace android {
// Exported by the stock libcodec2_store_dolby.so.
std::shared_ptr<C2ComponentStore> GetCodec2DolbyComponentStore();
}  // namespace android

int main() {
    signal(SIGPIPE, SIG_IGN);

    ABinderProcess_setThreadPoolMaxThreadCount(8);
    ABinderProcess_startThreadPool();

    std::shared_ptr<C2ComponentStore> dolbyStore = android::GetCodec2DolbyComponentStore();
    if (!dolbyStore) {
        ALOGE("GetCodec2DolbyComponentStore() returned null");
        return 1;
    }

    using ::aidl::android::hardware::media::c2::IComponentStore;
    using ::aidl::android::hardware::media::c2::utils::ComponentStore;

    std::shared_ptr<IComponentStore> store =
            ::ndk::SharedRefBase::make<ComponentStore>(dolbyStore);
    if (!store) {
        ALOGE("Failed to create the AIDL ComponentStore");
        return 1;
    }

    const std::string instance = std::string(IComponentStore::descriptor) + "/default1";
    binder_exception_t ex = AServiceManager_addService(store->asBinder().get(), instance.c_str());
    if (ex != EX_NONE) {
        ALOGE("Failed to register %s (ex=%d)", instance.c_str(), ex);
        return 1;
    }

    ALOGI("Registered %s", instance.c_str());
    ABinderProcess_joinThreadPool();
    return 1;  // joinThreadPool() should not return
}
