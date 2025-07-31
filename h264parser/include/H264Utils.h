#ifndef H264_UTILS_H_
#define H264_UTILS_H_

#include "H264.h"
#include <string>

namespace H264
{
  class H264Utils
  {
    public:
      static std::string NALUnitTypeToString(NALUnitType type);
      static std::string SliceTypeToString(Slice::SliceType type);
      static std::string ProfileToString(uint8_t profile_idc);
      static std::string LevelToString(uint8_t level_idc);
  };
}

#endif