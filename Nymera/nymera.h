#pragma once

// ==========================================
// Windows Configuration
// ==========================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

// ==========================================
// System Libraries
// ==========================================
#include <windows.h>
#include <mmsystem.h>

#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include <functional>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <sstream> // Added for nxa.cpp stringstream support

// ==========================================
// Namespace Shortcuts
// ==========================================
using namespace std;
namespace fs = std::filesystem;

// ==========================================
// Type Aliases
// ==========================================
using Str  = std::string;
using Strs = std::vector<Str>;

// ==========================================
// Nymera Components
// ==========================================
#include "UI\ui_manager.h"
#include "UI\ui_manager.cpp"
#include "ticker.cpp"
#include "sound.cpp"


