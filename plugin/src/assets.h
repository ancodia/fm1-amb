// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstddef>
struct Asset { const char *name; const unsigned char *data; size_t size; };
extern const Asset kAssets[];   // the editor's files, ended by a null name (assets.gen.cpp)
