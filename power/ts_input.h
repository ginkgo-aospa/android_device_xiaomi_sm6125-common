/*
 * Copyright (C) 2020 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace xiaomi_power {

inline int open_ts_input() {
    int fd = -1;
    DIR* dir = opendir("/dev/input");

    if (dir != nullptr) {
        struct dirent* ent;

        while ((ent = readdir(dir)) != nullptr) {
            if (ent->d_type == DT_CHR) {
                char absolute_path[PATH_MAX] = {0};
                char name[80] = {0};

                snprintf(absolute_path, sizeof(absolute_path), "/dev/input/%s", ent->d_name);

                fd = open(absolute_path, O_RDWR);
                if (fd >= 0 && ioctl(fd, EVIOCGNAME(sizeof(name) - 1), &name) > 0) {
                    if (strcmp(name, "fts_ts") == 0 ||
                        strcmp(name, "NVTCapacitiveTouchScreen") == 0) {
                        break;
                    }
                }

                if (fd >= 0) {
                    close(fd);
                    fd = -1;
                }
            }
        }

        closedir(dir);
    }

    return fd;
}

}  // namespace xiaomi_power
