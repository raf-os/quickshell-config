#pragma once

#include "instance_info.h"

void store_instance_info(const InstanceInfo &info);

namespace ns::crash {
void init_crash_handler();
bool check_is_crash();
} // namespace ns::crash
