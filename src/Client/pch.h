#pragma once

#include "../lib/cpulib/include/cpu-engine/cpu-engine.h"

#include "Ship.h"
#include "PlayerManager.h"
#include <vector>

#include "ClientApp.h"

#define BORDER_PLUS 50.f
#define BORDER_MINUS - BORDER_PLUS
#define BORDER_SIZE BORDER_PLUS + BORDER_PLUS

#ifndef CPU_PI
#define CPU_PI 3.14159265358979323846f
#endif