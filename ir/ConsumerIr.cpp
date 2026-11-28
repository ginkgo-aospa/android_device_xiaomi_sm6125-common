/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.ir-service.xiaomi"

#include <aidl/android/hardware/ir/BnConsumerIr.h>
#include <aidl/android/hardware/ir/ConsumerIrFreqRange.h>
#include <android-base/logging.h>
#include <android/binder_interface_utils.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <fcntl.h>
#include <linux/lirc.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>

using ::aidl::android::hardware::ir::BnConsumerIr;
using ::aidl::android::hardware::ir::ConsumerIrFreqRange;

namespace aidl::android::hardware::ir {

namespace {
const std::vector<ConsumerIrFreqRange> kCarrierFreqs = {
        {.minHz = 30000, .maxHz = 30000}, {.minHz = 33000, .maxHz = 33000},
        {.minHz = 36000, .maxHz = 36000}, {.minHz = 38000, .maxHz = 38000},
        {.minHz = 40000, .maxHz = 40000}, {.minHz = 56000, .maxHz = 56000},
};
}  // namespace

class ConsumerIr : public BnConsumerIr {
  public:
    ::ndk::ScopedAStatus getCarrierFreqs(std::vector<ConsumerIrFreqRange>* _aidl_return) override {
        *_aidl_return = kCarrierFreqs;
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus transmit(int32_t in_carrierFreqHz,
                                  const std::vector<int32_t>& in_pattern) override {
        if (in_carrierFreqHz <= 0 || in_pattern.empty()) {
            return ::ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
        }

        int fd = open("/dev/lirc0", O_RDWR);
        if (fd < 0) {
            PLOG(ERROR) << "Failed to open /dev/lirc0";
            return ::ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
        }

        uint32_t carrier = static_cast<uint32_t>(in_carrierFreqHz);
        if (ioctl(fd, LIRC_SET_SEND_CARRIER, &carrier) < 0) {
            PLOG(WARNING) << "LIRC_SET_SEND_CARRIER failed";
        }

        uint32_t duty_cycle = 50;
        if (ioctl(fd, LIRC_SET_SEND_DUTY_CYCLE, &duty_cycle) < 0) {
            PLOG(WARNING) << "LIRC_SET_SEND_DUTY_CYCLE failed";
        }

        // LIRC expects an odd number of pulse/space durations in microseconds.
        size_t count = in_pattern.size();
        if (count % 2 == 0) {
            count--;
        }
        if (count > 0) {
            ssize_t written = write(fd, in_pattern.data(), count * sizeof(int32_t));
            if (written < 0) {
                PLOG(ERROR) << "Failed to write IR pattern to /dev/lirc0";
                close(fd);
                return ::ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
            }
        }

        close(fd);
        return ::ndk::ScopedAStatus::ok();
    }
};

}  // namespace aidl::android::hardware::ir

using aidl::android::hardware::ir::ConsumerIr;

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    auto binder = ::ndk::SharedRefBase::make<ConsumerIr>();
    const std::string name = std::string() + ConsumerIr::descriptor + "/default";
    CHECK_EQ(STATUS_OK, AServiceManager_addService(binder->asBinder().get(), name.c_str()))
            << "Failed to register " << name;

    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
