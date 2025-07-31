#include "H264ParserImpl.h"
#include "H264Utils.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>
#include <assert.h>

using namespace H264;

#define SLICE_P 0
#define SLICE_B 1
#define SLICE_I 2
#define SLICE_SP 3
#define SLICE_SI 4

void H264ParserImpl::addConsumer(Consumer *pconsumer)
{
  m_consumers.push_back(pconsumer);
}

void H264ParserImpl::releaseConsumer(Consumer *pconsumer)
{
  m_consumers.remove(pconsumer);
}

void H264ParserImpl::onWarning(const std::string &warning, const Info *pInfo, WarningType type)
{
  std::list<Consumer *>::const_iterator itr = m_consumers.begin();
  for(; itr != m_consumers.end(); itr++)
    (*itr) -> onWarning(warning, pInfo, type);
}

std::size_t H264ParserImpl::process(const uint8_t *pdata, std::size_t size, std::size_t offset)
{
  std::size_t parsed = 0;
  bool parseFailed = false;
  for(std::size_t pos = 0; pos + 3 < size;)
  {
    std::size_t startOffset = 3;
    bool naluFinded = pdata[pos] == 0 && pdata[pos+1] == 0 && pdata[pos+2] == 1;

    if(!naluFinded)
    {
      if(size - pos >= 4 && pdata[pos] == 0 && pdata[pos+1] == 0 && pdata[pos+2] == 0 && pdata[pos+3] == 1)
      {
        naluFinded = true;
        startOffset = 4;
      }
    }
    if(naluFinded)
    {
      Parser::Info info;
      info.m_position = offset + pos;

      try
      {
        processNALUnit(pdata + pos + startOffset, size - pos - startOffset, info);
      }
      catch (std::runtime_error &err)
      {
        std::cerr << pos << " " << err.what();
        parseFailed = true;
      }

      std::size_t nextPos = pos + startOffset;
      for(; nextPos + 2 < size; nextPos++)
      {
        if(pdata[nextPos] == 0 && pdata[nextPos+1] == 0 && pdata[nextPos+2] == 1)
          break;
        if(nextPos + 3 < size && pdata[nextPos] == 0 && pdata[nextPos+1] == 0 && pdata[nextPos+2] == 0 && pdata[nextPos+3] == 1)
          break;
      }
      pos = nextPos;
      parsed = pos;
    }
    else
    {
      pos++;
    }
  }

  if(parseFailed)
    throw std::runtime_error("Parsing failed");

  return parsed;
}

void H264ParserImpl::processNALUnit(const uint8_t *pdata, std::size_t size, const Parser::Info &info)
{
  if(size < 1)
    return;

  BitstreamReader bs(pdata, size);
  NALHeader nalHeader;
  processNALUnitHeader(bs, &nalHeader);

  std::shared_ptr<NALUnit> pnalu;

  switch(nalHeader.nal_unit_type)
  {
    case NAL_SPS:
    {
      std::shared_ptr<SPS> psps(new SPS);
      psps->m_nalHeader = nalHeader;
      processSPS(psps, bs, info);
      pnalu = std::dynamic_pointer_cast<NALUnit>(psps);
      m_spsMap[psps->seq_parameter_set_id] = psps;
      break;
    }

    case NAL_PPS:
    {
      std::shared_ptr<PPS> ppps(new PPS);
      ppps->m_nalHeader = nalHeader;
      processPPS(ppps, bs, info);
      pnalu = std::dynamic_pointer_cast<NALUnit>(ppps);
      m_ppsMap[ppps->pic_parameter_set_id] = ppps;
      break;
    }

    case NAL_SLICE:
    case NAL_IDR_SLICE:
    {
      std::shared_ptr<Slice> pslice(new Slice(nalHeader));
      processSlice(pslice, bs, info);
      pnalu = std::dynamic_pointer_cast<NALUnit>(pslice);
      m_lastSlice = pslice;
      break;
    }

    case NAL_AUD:
    {
      std::shared_ptr<AUD> paud(new AUD);
      paud->m_nalHeader = nalHeader;
      processAUD(paud, bs, info);
      pnalu = std::dynamic_pointer_cast<NALUnit>(paud);
      break;
    }

    case NAL_SEI:
    {
      std::shared_ptr<SEI> psei(new SEI(nalHeader));
      processSEI(psei, bs, info);
      pnalu = std::dynamic_pointer_cast<NALUnit>(psei);
      break;
    }

    default:
    {
      pnalu = std::shared_ptr<NALUnit>(new NALUnit(nalHeader));
      break;
    }
  }

  std::list<Consumer *>::const_iterator itr = m_consumers.begin();
  for(; itr != m_consumers.end(); itr++)
    (*itr) -> onNALUnit(pnalu, &info);
}

void H264ParserImpl::processNALUnitHeader(BitstreamReader &bs, NALHeader* header)
{
  header->forbidden_zero_bit = bs.getBits(1);
  header->nal_ref_idc = bs.getBits(2);
  header->nal_unit_type = (NALUnitType)bs.getBits(5);
}

void H264ParserImpl::processSPS(std::shared_ptr<SPS> psps, BitstreamReader &bs, const Parser::Info &info)
{
  psps->toDefault();

  psps->profile_idc = bs.getBits(8);
  psps->constraint_set0_flag = bs.getBits(1);
  psps->constraint_set1_flag = bs.getBits(1);
  psps->constraint_set2_flag = bs.getBits(1);
  psps->constraint_set3_flag = bs.getBits(1);
  psps->constraint_set4_flag = bs.getBits(1);
  psps->constraint_set5_flag = bs.getBits(1);
  psps->reserved_zero_2bits = bs.getBits(2);
  psps->level_idc = bs.getBits(8);
  psps->seq_parameter_set_id = bs.getGolombU();

  if(psps->profile_idc == 100 || psps->profile_idc == 110 ||
     psps->profile_idc == 122 || psps->profile_idc == 244 ||
     psps->profile_idc == 44  || psps->profile_idc == 83  ||
     psps->profile_idc == 86  || psps->profile_idc == 118 ||
     psps->profile_idc == 128 || psps->profile_idc == 138)
  {
    psps->chroma_format_idc = bs.getGolombU();
    if(psps->chroma_format_idc == 3)
      psps->separate_colour_plane_flag = bs.getBits(1);
    psps->bit_depth_luma_minus8 = bs.getGolombU();
    psps->bit_depth_chroma_minus8 = bs.getGolombU();
    psps->qpprime_y_zero_transform_bypass_flag = bs.getBits(1);
    psps->seq_scaling_matrix_present_flag = bs.getBits(1);
    // Note: scaling matrix parsing would go here
  }

  psps->log2_max_frame_num_minus4 = bs.getGolombU();
  psps->pic_order_cnt_type = bs.getGolombU();

  if(psps->pic_order_cnt_type == 0)
  {
    psps->log2_max_pic_order_cnt_lsb_minus4 = bs.getGolombU();
  }
  else if(psps->pic_order_cnt_type == 1)
  {
    psps->delta_pic_order_always_zero_flag = bs.getBits(1);
    psps->offset_for_non_ref_pic = bs.getGolombS();
    psps->offset_for_top_to_bottom_field = bs.getGolombS();
    psps->num_ref_frames_in_pic_order_cnt_cycle = bs.getGolombU();
    psps->offset_for_ref_frame.resize(psps->num_ref_frames_in_pic_order_cnt_cycle);
    for(uint32_t i = 0; i < psps->num_ref_frames_in_pic_order_cnt_cycle; i++)
      psps->offset_for_ref_frame[i] = bs.getGolombS();
  }

  psps->max_num_ref_frames = bs.getGolombU();
  psps->gaps_in_frame_num_value_allowed_flag = bs.getBits(1);
  psps->pic_width_in_mbs_minus1 = bs.getGolombU();
  psps->pic_height_in_map_units_minus1 = bs.getGolombU();
  psps->frame_mbs_only_flag = bs.getBits(1);

  if(!psps->frame_mbs_only_flag)
    psps->mb_adaptive_frame_field_flag = bs.getBits(1);

  psps->direct_8x8_inference_flag = bs.getBits(1);
  psps->frame_cropping_flag = bs.getBits(1);

  if(psps->frame_cropping_flag)
  {
    psps->frame_crop_left_offset = bs.getGolombU();
    psps->frame_crop_right_offset = bs.getGolombU();
    psps->frame_crop_top_offset = bs.getGolombU();
    psps->frame_crop_bottom_offset = bs.getGolombU();
  }

  psps->vui_parameters_present_flag = bs.getBits(1);
  if(psps->vui_parameters_present_flag)
    psps->vui_parameters = processVuiParameters(bs);
}

void H264ParserImpl::processPPS(std::shared_ptr<PPS> ppps, BitstreamReader &bs, const Parser::Info &info)
{
  ppps->toDefault();

  ppps->pic_parameter_set_id = bs.getGolombU();
  ppps->seq_parameter_set_id = bs.getGolombU();
  ppps->entropy_coding_mode_flag = bs.getBits(1);
  ppps->bottom_field_pic_order_in_frame_present_flag = bs.getBits(1);
  ppps->num_slice_groups_minus1 = bs.getGolombU();

  if(ppps->num_slice_groups_minus1 > 0)
  {
    ppps->slice_group_map_type = bs.getGolombU();
    // Note: slice group mapping would be parsed here based on map type
  }

  ppps->num_ref_idx_l0_default_active_minus1 = bs.getGolombU();
  ppps->num_ref_idx_l1_default_active_minus1 = bs.getGolombU();
  ppps->weighted_pred_flag = bs.getBits(1);
  ppps->weighted_bipred_idc = bs.getBits(2);
  ppps->pic_init_qp_minus26 = bs.getGolombS();
  ppps->pic_init_qs_minus26 = bs.getGolombS();
  ppps->chroma_qp_index_offset = bs.getGolombS();
  ppps->deblocking_filter_control_present_flag = bs.getBits(1);
  ppps->constrained_intra_pred_flag = bs.getBits(1);
  ppps->redundant_pic_cnt_present_flag = bs.getBits(1);

  // More PPS fields would be parsed here if needed
}

void H264ParserImpl::processSlice(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info)
{
  pslice->toDefault();
  processSliceHeader(pslice, bs, info);
}

void H264ParserImpl::processSliceHeader(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info)
{
  pslice->first_mb_in_slice = bs.getGolombU();
  pslice->slice_type = bs.getGolombU();
  pslice->pic_parameter_set_id = bs.getGolombU();

  if(m_ppsMap.find(pslice->pic_parameter_set_id) == m_ppsMap.end())
  {
    onWarning("PPS not found", &info, REFERENCE_STRUCT_NOT_PRESENT);
    return;
  }

  std::shared_ptr<PPS> ppps = m_ppsMap[pslice->pic_parameter_set_id];
  if(m_spsMap.find(ppps->seq_parameter_set_id) == m_spsMap.end())
  {
    onWarning("SPS not found", &info, REFERENCE_STRUCT_NOT_PRESENT);
    return;
  }

  std::shared_ptr<SPS> psps = m_spsMap[ppps->seq_parameter_set_id];

  if(psps->separate_colour_plane_flag)
    pslice->colour_plane_id = bs.getBits(2);

  pslice->frame_num = bs.getBits(psps->log2_max_frame_num_minus4 + 4);

  if(!psps->frame_mbs_only_flag)
  {
    pslice->field_pic_flag = bs.getBits(1);
    if(pslice->field_pic_flag)
      pslice->bottom_field_flag = bs.getBits(1);
  }

  if(pslice->m_nalHeader.nal_unit_type == NAL_IDR_SLICE)
    pslice->idr_pic_id = bs.getGolombU();

  if(psps->pic_order_cnt_type == 0)
  {
    pslice->pic_order_cnt_lsb = bs.getBits(psps->log2_max_pic_order_cnt_lsb_minus4 + 4);
    if(ppps->bottom_field_pic_order_in_frame_present_flag && !pslice->field_pic_flag)
      pslice->delta_pic_order_cnt_bottom = bs.getGolombS();
  }

  // Additional slice header parsing would continue here...
}

void H264ParserImpl::processAUD(std::shared_ptr<AUD> paud, BitstreamReader &bs, const Parser::Info &info)
{
  paud->toDefault();
  paud->primary_pic_type = bs.getBits(3);
}

void H264ParserImpl::processSEI(std::shared_ptr<SEI> psei, BitstreamReader &bs, const Parser::Info &info)
{
  psei->toDefault();
  // SEI parsing would be implemented here
}

VuiParameters H264ParserImpl::processVuiParameters(BitstreamReader &bs)
{
  VuiParameters vui;
  vui.toDefault();

  vui.aspect_ratio_info_present_flag = bs.getBits(1);
  if(vui.aspect_ratio_info_present_flag)
  {
    vui.aspect_ratio_idc = bs.getBits(8);
    if(vui.aspect_ratio_idc == 255) // Extended_SAR
    {
      vui.sar_width = bs.getBits(16);
      vui.sar_height = bs.getBits(16);
    }
  }

  vui.overscan_info_present_flag = bs.getBits(1);
  if(vui.overscan_info_present_flag)
    vui.overscan_appropriate_flag = bs.getBits(1);

  vui.video_signal_type_present_flag = bs.getBits(1);
  if(vui.video_signal_type_present_flag)
  {
    vui.video_format = bs.getBits(3);
    vui.video_full_range_flag = bs.getBits(1);
    vui.colour_description_present_flag = bs.getBits(1);
    if(vui.colour_description_present_flag)
    {
      vui.colour_primaries = bs.getBits(8);
      vui.transfer_characteristics = bs.getBits(8);
      vui.matrix_coefficients = bs.getBits(8);
    }
  }

  vui.chroma_loc_info_present_flag = bs.getBits(1);
  if(vui.chroma_loc_info_present_flag)
  {
    vui.chroma_sample_loc_type_top_field = bs.getGolombU();
    vui.chroma_sample_loc_type_bottom_field = bs.getGolombU();
  }

  vui.timing_info_present_flag = bs.getBits(1);
  if(vui.timing_info_present_flag)
  {
    vui.num_units_in_tick = bs.getBits(32);
    vui.time_scale = bs.getBits(32);
    vui.fixed_frame_rate_flag = bs.getBits(1);
  }

  vui.nal_hrd_parameters_present_flag = bs.getBits(1);
  if(vui.nal_hrd_parameters_present_flag)
  {
    // HRD parameters parsing would go here
  }

  vui.vcl_hrd_parameters_present_flag = bs.getBits(1);
  if(vui.vcl_hrd_parameters_present_flag)
  {
    // HRD parameters parsing would go here
  }

  if(vui.nal_hrd_parameters_present_flag || vui.vcl_hrd_parameters_present_flag)
    vui.low_delay_hrd_flag = bs.getBits(1);

  vui.pic_struct_present_flag = bs.getBits(1);
  vui.bitstream_restriction_flag = bs.getBits(1);

  if(vui.bitstream_restriction_flag)
  {
    vui.motion_vectors_over_pic_boundaries_flag = bs.getBits(1);
    vui.max_bytes_per_pic_denom = bs.getGolombU();
    vui.max_bits_per_mb_denom = bs.getGolombU();
    vui.log2_max_mv_length_horizontal = bs.getGolombU();
    vui.log2_max_mv_length_vertical = bs.getGolombU();
    vui.num_reorder_frames = bs.getGolombU();
    vui.max_dec_frame_buffering = bs.getGolombU();
  }

  return vui;
}

HrdParameters H264ParserImpl::processHrdParameters(BitstreamReader &bs)
{
  HrdParameters hrd;
  hrd.toDefault();

  hrd.cpb_cnt_minus1 = bs.getGolombU();
  hrd.bit_rate_scale = bs.getBits(4);
  hrd.cpb_size_scale = bs.getBits(4);

  hrd.bit_rate_value_minus1.resize(hrd.cpb_cnt_minus1 + 1);
  hrd.cpb_size_value_minus1.resize(hrd.cpb_cnt_minus1 + 1);
  hrd.cbr_flag.resize(hrd.cpb_cnt_minus1 + 1);

  for(uint32_t i = 0; i <= hrd.cpb_cnt_minus1; i++)
  {
    hrd.bit_rate_value_minus1[i] = bs.getGolombU();
    hrd.cpb_size_value_minus1[i] = bs.getGolombU();
    hrd.cbr_flag[i] = bs.getBits(1);
  }

  hrd.initial_cpb_removal_delay_length_minus1 = bs.getBits(5);
  hrd.cpb_removal_delay_length_minus1 = bs.getBits(5);
  hrd.dpb_output_delay_length_minus1 = bs.getBits(5);
  hrd.time_offset_length = bs.getBits(5);

  return hrd;
}