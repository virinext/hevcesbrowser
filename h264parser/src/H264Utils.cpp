#include "H264Utils.h"

using namespace H264;

std::string H264Utils::NALUnitTypeToString(NALUnitType type)
{
  switch(type)
  {
    case NAL_UNSPECIFIED:
      return "Unspecified";
    case NAL_SLICE:
      return "Coded slice of a non-IDR picture";
    case NAL_DPA:
      return "Coded slice data partition A";
    case NAL_DPB:
      return "Coded slice data partition B";
    case NAL_DPC:
      return "Coded slice data partition C";
    case NAL_IDR_SLICE:
      return "Coded slice of an IDR picture";
    case NAL_SEI:
      return "Supplemental enhancement information (SEI)";
    case NAL_SPS:
      return "Sequence parameter set";
    case NAL_PPS:
      return "Picture parameter set";
    case NAL_AUD:
      return "Access unit delimiter";
    case NAL_END_SEQUENCE:
      return "End of sequence";
    case NAL_END_STREAM:
      return "End of stream";
    case NAL_FILLER_DATA:
      return "Filler data";
    case NAL_SPS_EXT:
      return "Sequence parameter set extension";
    case NAL_PREFIX:
      return "Prefix NAL unit";
    case NAL_SUB_SPS:
      return "Subset sequence parameter set";
    case NAL_AUXILIARY_SLICE:
      return "Coded slice of an auxiliary coded picture";
    case NAL_SLICE_EXT:
      return "Coded slice extension";
    default:
      return "Unknown";
  }
}

std::string H264Utils::SliceTypeToString(Slice::SliceType type)
{
  switch(type)
  {
    case Slice::P_SLICE:
    case Slice::P_SLICE_A:
      return "P";
    case Slice::B_SLICE:
    case Slice::B_SLICE_A:
      return "B";
    case Slice::I_SLICE:
    case Slice::I_SLICE_A:
      return "I";
    case Slice::SP_SLICE:
    case Slice::SP_SLICE_A:
      return "SP";
    case Slice::SI_SLICE:
    case Slice::SI_SLICE_A:
      return "SI";
    default:
      return "Unknown";
  }
}

std::string H264Utils::ProfileToString(uint8_t profile_idc)
{
  switch(profile_idc)
  {
    case 66:
      return "Baseline";
    case 77:
      return "Main";
    case 88:
      return "Extended";
    case 100:
      return "High";
    case 110:
      return "High 10";
    case 122:
      return "High 4:2:2";
    case 244:
      return "High 4:4:4 Predictive";
    case 44:
      return "CAVLC 4:4:4";
    case 83:
      return "Scalable Baseline";
    case 86:
      return "Scalable High";
    case 118:
      return "Multiview High";
    case 128:
      return "Stereo High";
    default:
      return "Unknown";
  }
}

std::string H264Utils::LevelToString(uint8_t level_idc)
{
  switch(level_idc)
  {
    case 10:
      return "1";
    case 11:
      return "1.1";
    case 12:
      return "1.2";
    case 13:
      return "1.3";
    case 20:
      return "2";
    case 21:
      return "2.1";
    case 22:
      return "2.2";
    case 30:
      return "3";
    case 31:
      return "3.1";
    case 32:
      return "3.2";
    case 40:
      return "4";
    case 41:
      return "4.1";
    case 42:
      return "4.2";
    case 50:
      return "5";
    case 51:
      return "5.1";
    case 52:
      return "5.2";
    case 60:
      return "6";
    case 61:
      return "6.1";
    case 62:
      return "6.2";
    default:
      return "Unknown";
  }
}