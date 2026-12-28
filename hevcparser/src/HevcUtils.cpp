#include "HevcUtils.h"

#include "Hevc.h"

#include <cstdio>
#include <cstring>

static const uint8_t log2_tab[256]={
        0,0,1,1,2,2,2,2,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
        5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
        6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
        6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
        7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
        7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
        7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
        7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7
};

uint32_t HEVC::log2(uint32_t k)
{
  uint32_t res = 0;

  if (k & 0xffff0000) {
      k >>= 16;
      res += 16;
  }


  if (k & 0xff00) {
      k >>= 8;
      res += 8;
  }

  res += log2_tab[k];

  return res;
}

uint32_t HEVC::calcNumPocTotalCurr(std::shared_ptr<HEVC::Slice> pslice, std::shared_ptr<HEVC::SPS> psps)
{
  std::size_t NumPocTotalCurr = 0;
  std::size_t currRpsIdx;

  bool UsedByCurrPicLt[16];
  std::size_t num_long_term = pslice -> num_long_term_sps + pslice -> num_long_term_pics;

  for(std::size_t i=0; i < num_long_term; i++)
  {
    if (i < pslice -> num_long_term_sps)
      UsedByCurrPicLt[i] = psps -> used_by_curr_pic_lt_sps_flag[pslice -> lt_idx_sps[i]];
    else
      UsedByCurrPicLt[i] = pslice -> used_by_curr_pic_lt_flag[i];
  }

  if(pslice -> short_term_ref_pic_set_sps_flag)
    currRpsIdx = pslice -> short_term_ref_pic_set_idx;
  else
    currRpsIdx = psps -> num_short_term_ref_pic_sets;

  if(psps -> short_term_ref_pic_set.size() <= currRpsIdx)
  {
    if(currRpsIdx != 0 || pslice->short_term_ref_pic_set_sps_flag)
      return 0;
  }

  ShortTermRefPicSet strps;

  if(currRpsIdx < psps -> short_term_ref_pic_set.size()  )
    strps = psps -> short_term_ref_pic_set[currRpsIdx];
  else
    strps = pslice -> short_term_ref_pic_set;

  for(std::size_t i = 0; i < strps.num_negative_pics; i++)
    if (strps.used_by_curr_pic_s0_flag[i])
      NumPocTotalCurr++;

  for(std::size_t i = 0; i < strps.num_positive_pics; i++)
    if (strps.used_by_curr_pic_s1_flag[i])
      NumPocTotalCurr++;

  for(std::size_t i = 0;i < (pslice -> num_long_term_sps + pslice -> num_long_term_pics); i++)
    if (UsedByCurrPicLt[i])
      NumPocTotalCurr++;

  return NumPocTotalCurr;
}

static bool ptlProfileIdcInSet(uint8_t profile_idc, const uint8_t *profile_compatibility_flag, uint8_t first, uint8_t last)
{
  for(uint8_t j = first; j <= last; j++)
    if(profile_idc == j || profile_compatibility_flag[j])
      return true;

  return false;
}

bool HEVC::ptlExtensionPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag)
{
  return ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 4, 11);
}

bool HEVC::ptlMax14bitConstraintPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag)
{
  return ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 5, 5) ||
         ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 9, 11);
}

bool HEVC::ptlInbldFlagPresent(uint8_t profile_idc, const uint8_t *profile_compatibility_flag)
{
  return ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 1, 5) ||
         ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 9, 9) ||
         ptlProfileIdcInSet(profile_idc, profile_compatibility_flag, 11, 11);
}

namespace
{
  struct ProfileEntry
  {
    uint8_t     idc;
    // max_14bit, max_12bit, max_10bit, max_8bit, max_422chroma, max_420chroma,
    // max_monochrome, intra, one_picture_only, lower_bit_rate
    uint8_t     flags[10];
    const char *name;
  };

  // ITU-T H.265 (V11): Tables A.2, A.3, A.5, A.7, H.4, G.2 and clauses G.11.1, H.11.1, I.11.1.
  // Main 12 / Main 4:2:2 12 (and the matching Intra pairs) share the same PTL indication;
  // they differ only in chroma_format_idc signalled in the SPS.
  const ProfileEntry profileEntries[] = {
    {4, {0,1,1,1,1,1,1,0,0,1}, "Monochrome"},
    {4, {0,1,1,0,1,1,1,0,0,1}, "Monochrome 10"},
    {4, {0,1,0,0,1,1,1,0,0,1}, "Monochrome 12"},
    {4, {0,0,0,0,1,1,1,0,0,1}, "Monochrome 16"},
    {4, {0,1,0,0,1,1,0,0,0,1}, "Main 12 / Main 4:2:2 12"},
    {4, {0,1,1,0,1,1,0,0,0,1}, "Main 4:2:2 10"},
    {4, {0,1,1,1,0,0,0,0,0,1}, "Main 4:4:4"},
    {4, {0,1,1,0,0,0,0,0,0,1}, "Main 4:4:4 10"},
    {4, {0,1,0,0,0,0,0,0,0,1}, "Main 4:4:4 12"},
    {4, {0,0,0,0,0,0,0,1,0,0}, "Main 4:4:4 16 Intra"},
    {4, {0,0,0,0,0,0,0,1,0,1}, "Main 4:4:4 16 Intra"},
    {4, {0,1,1,1,0,0,0,0,1,1}, "Main 4:4:4 Still Picture"},
    {4, {0,0,0,0,0,0,0,0,1,1}, "Main 4:4:4 16 Still Picture"},
    {4, {0,1,1,1,1,1,0,1,0,1}, "Main Intra"},
    {4, {0,1,1,0,1,1,0,1,0,1}, "Main 10 Intra / Main 4:2:2 10 Intra"},
    {4, {0,1,0,0,1,1,0,1,0,1}, "Main 12 Intra / Main 4:2:2 12 Intra"},
    {4, {0,1,1,1,0,0,0,1,0,1}, "Main 4:4:4 Intra"},
    {4, {0,1,1,0,0,0,0,1,0,1}, "Main 4:4:4 10 Intra"},
    {4, {0,1,0,0,0,0,0,1,0,1}, "Main 4:4:4 12 Intra"},
    {5, {1,1,1,1,0,0,0,0,0,1}, "High Throughput 4:4:4"},
    {5, {1,1,1,0,0,0,0,0,0,1}, "High Throughput 4:4:4 10"},
    {5, {1,0,0,0,0,0,0,0,0,1}, "High Throughput 4:4:4 14"},
    {5, {0,0,0,0,0,0,0,1,0,0}, "High Throughput 4:4:4 16 Intra"},
    {5, {0,0,0,0,0,0,0,1,0,1}, "High Throughput 4:4:4 16 Intra"},
    {6, {0,1,1,1,1,1,0,0,0,1}, "Multiview Main"},
    {6, {0,1,1,0,1,1,0,0,0,1}, "Multiview Main 10"},
    {7, {0,1,1,1,1,1,0,0,0,1}, "Scalable Main"},
    {7, {0,1,1,0,1,1,0,0,0,1}, "Scalable Main 10"},
    {8, {0,1,1,1,1,1,0,0,0,1}, "3D Main"},
    {9, {1,1,1,1,1,1,0,0,0,1}, "Screen-Extended Main"},
    {9, {1,1,1,0,1,1,0,0,0,1}, "Screen-Extended Main 10"},
    {9, {1,1,1,1,0,0,0,0,0,1}, "Screen-Extended Main 4:4:4"},
    {9, {1,1,1,0,0,0,0,0,0,1}, "Screen-Extended Main 4:4:4 10"},
    {10, {1,1,1,1,1,1,1,0,0,1}, "Scalable Monochrome"},
    {10, {1,1,0,0,1,1,1,0,0,1}, "Scalable Monochrome 12"},
    {10, {0,0,0,0,1,1,1,0,0,1}, "Scalable Monochrome 16"},
    {10, {1,1,1,1,0,0,0,0,0,1}, "Scalable Main 4:4:4"},
    {11, {1,1,1,1,0,0,0,0,0,1}, "Screen-Extended High Throughput 4:4:4"},
    {11, {1,1,1,0,0,0,0,0,0,1}, "Screen-Extended High Throughput 4:4:4 10"},
    {11, {1,0,0,0,0,0,0,0,0,1}, "Screen-Extended High Throughput 4:4:4 14"},
    {12, {0,1,1,1,1,1,0,0,0,1}, "Multiview Extended"},
    {13, {0,1,1,0,1,1,0,0,0,1}, "Multiview Extended 10"},
    {14, {1,1,1,1,1,1,1,0,0,1}, "Multiview Monochrome"},
    {14, {1,1,1,0,1,1,1,0,0,1}, "Multiview Monochrome 10"},
    {14, {1,1,0,0,1,1,1,0,0,1}, "Multiview Monochrome 12"},
    {14, {0,0,0,0,1,1,1,0,0,1}, "Multiview Monochrome 16"}
  };
}

std::string HEVC::profileName(const ProfileTierLevel &ptl)
{
  uint8_t idc = ptl.general_profile_idc;

  if(idc == 0)
    for(uint8_t j = 1; j <= 14; j++)
      if(ptl.general_profile_compatibility_flag[j])
      {
        idc = j;
        break;
      }

  switch(idc)
  {
    case 1:
      return "Main";
    case 2:
      return ptl.general_one_picture_only_constraint_flag ? "Main 10 Still Picture" : "Main 10";
    case 3:
      return "Main Still Picture";
    default:
      break;
  }

  const uint8_t flags[10] = {
    ptl.general_max_14bit_constraint_flag,
    ptl.general_max_12bit_constraint_flag,
    ptl.general_max_10bit_constraint_flag,
    ptl.general_max_8bit_constraint_flag,
    ptl.general_max_422chroma_constraint_flag,
    ptl.general_max_420chroma_constraint_flag,
    ptl.general_max_monochrome_constraint_flag,
    ptl.general_intra_constraint_flag,
    ptl.general_one_picture_only_constraint_flag,
    ptl.general_lower_bit_rate_constraint_flag
  };

  for(std::size_t i = 0; i < sizeof(profileEntries) / sizeof(profileEntries[0]); i++)
    if(profileEntries[i].idc == idc && memcmp(profileEntries[i].flags, flags, sizeof(flags)) == 0)
      return profileEntries[i].name;

  switch(idc)
  {
    case 4:
      return "Format Range Extensions (unspecified)";
    case 5:
      return "High Throughput (unspecified)";
    case 6:
      return "Multiview (unspecified)";
    case 7:
      return "Scalable (unspecified)";
    case 8:
      return "3D (unspecified)";
    case 9:
    case 11:
      return "Screen-Extended (unspecified)";
    case 10:
      return "Scalable Range Extensions (unspecified)";
    case 12:
    case 13:
      return "Multiview Extended (unspecified)";
    case 14:
      return "Multiview Monochrome (unspecified)";
    default:
      break;
  }

  return "Unknown (idc " + std::to_string((int) ptl.general_profile_idc) + ")";
}

std::string HEVC::levelName(uint8_t level_idc)
{
  char buf[16];

  if(level_idc % 30 == 0)
    snprintf(buf, sizeof(buf), "%u", (unsigned) (level_idc / 30));
  else
    snprintf(buf, sizeof(buf), "%.1f", level_idc / 30.0);

  return buf;
}
