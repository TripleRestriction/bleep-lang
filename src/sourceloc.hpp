#ifndef SOURCE_LOC_STRUCT
#define SOURCE_LOC_STRUCT
#include <cstddef>
struct SourceLoc {
  size_t line = 0;
  size_t col = 0;
};
#endif
