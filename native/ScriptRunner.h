#pragma once

// Repeatable scripted playthrough runner for the native CLI host.
//
// Reads a plain-text script file, feeds commands into GameManager, and checks
// expect_* assertions. Filesystem access and std::chrono timing live strictly
// here in native/, never inside deadair_core.

#include <string>

namespace deadair {
namespace cli {

// Runs the script file at scriptPath. Returns 0 on success or non-zero on any
// I/O error, command failure, or failed assertion (reporting file:line).
int runScriptFile(const std::string& scriptPath);

} // namespace cli
} // namespace deadair
