#include "version.h"

// What src/version.cpp.in gets from the original's build
namespace Monique
{
const char* Build::MajorVersionStr = "1";
const int Build::MajorVersionInt = 1;
const char* Build::SubVersionStr = "2";
const int Build::SubVersionInt = 2;
const char* Build::ReleaseNumberStr = "0";
const char* Build::ReleaseStr = "1.2";
const char* Build::GitHash = MONIQUE_COMMIT;
const char* Build::GitBranch = "wclap";
const char* Build::BuildNumberStr = MONIQUE_COMMIT;
const char* Build::FullVersionStr = "1.2.0." MONIQUE_COMMIT;
const char* Build::BuildHost = "WebCLAP";
const char* Build::BuildArch = "WebAssembly";
const char* Build::BuildCompiler = "Clang";
const char* Build::BuildLocation = "Pipeline";
const char* Build::BuildDate = "2026";
const char* Build::BuildTime = "";
const char* Build::BuildYear = "2026";
const char* Build::CMAKE_INSTALL_PREFIX = "";
} // namespace Monique
