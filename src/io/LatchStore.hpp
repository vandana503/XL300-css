#pragma once
// Non-volatile store of the SES override latch (SRS-COM-SAF-012): written whenever the latch changes, read at start-up.
#include "core/Types.hpp"

#include <string>

namespace css {

bool saveLatch(const std::string &path, const LatchRecord &r); // temp file + rename; false on failure
bool loadLatch(const std::string &path, LatchRecord &r);       // false when absent or unreadable

} // namespace css
