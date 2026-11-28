/*
 * SPDX-FileCopyrightText: Paranoid Android
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/vendor/aospa/power/Feature.h>
#include <android-base/logging.h>
#include <linux/input.h>
#include <unistd.h>

#include "ts_input.h"

namespace aidl {
namespace vendor {
namespace aospa {
namespace power {

static constexpr int kInputEventWakeupModeOff = 4;
static constexpr int kInputEventWakeupModeOn = 5;

bool setDeviceSpecificFeature(Feature feature, bool enabled) {
    switch (feature) {
        case Feature::DOUBLE_TAP: {
            int fd = xiaomi_power::open_ts_input();
            if (fd == -1) {
                LOG(WARNING) << "DT2W won't work because no supported touchscreen input devices "
                                "were found";
                return false;
            }
            struct input_event ev = {};
            ev.type = EV_SYN;
            ev.code = SYN_CONFIG;
            ev.value = enabled ? kInputEventWakeupModeOn : kInputEventWakeupModeOff;
            write(fd, &ev, sizeof(ev));
            close(fd);
            return true;
        }
        default:
            return false;
    }
}

}  // namespace power
}  // namespace aospa
}  // namespace vendor
}  // namespace aidl
