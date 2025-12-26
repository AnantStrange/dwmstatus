#pragma once

#include <cstdint>
#include <string>

struct Task;
enum class NotifType : uint8_t;

std::string trim(const std::string &str);
void notify(const Task&,  NotifType);
