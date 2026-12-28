#ifndef UTILS_H_
#define UTILS_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>


namespace HEVC
{
  class Slice;
  class SPS;
  class ProfileTierLevel;

  uint32_t log2(uint32_t k);
  uint32_t calcNumPocTotalCurr(std::shared_ptr<HEVC::Slice> pslice, std::shared_ptr<HEVC::SPS> psps);

  bool ptlExtensionPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag);
  bool ptlMax14bitConstraintPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag);
  bool ptlInbldFlagPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag);

  std::string profileName(const ProfileTierLevel &ptl);
  std::string levelName(uint8_t level_idc);
}


#endif
