#include "H264InfoWriter.h"

#include <H264Utils.h>
#include <ConvToString.h>

#include <iostream>

using namespace H264;

void H264InfoWriter::onNALUnit(std::shared_ptr<H264::NALUnit> pNALUnit, const H264::Parser::Info *pInfo)
{
  NALUInfo nalUInfo;

  nalUInfo.m_pNALUnit = pNALUnit;
  nalUInfo.m_info = *pInfo;
  m_nalus.push_back(nalUInfo);
}

void H264InfoWriter::write(std::ostream &out)
{
  out << "H.264 Syntax elements (count = " << m_nalus.size() << "):" << std::endl;
  for(std::size_t i=0; i<m_nalus.size(); i++)
  {
    writeNALHeader(m_nalus[i], out);

    switch(m_nalus[i].m_pNALUnit -> m_nalHeader.nal_unit_type)
    {
      case NAL_SPS:
      {
        std::shared_ptr<H264::SPS> pSPS = std::dynamic_pointer_cast<H264::SPS>(m_nalus[i].m_pNALUnit);
        writeSPS(pSPS, out);
        m_spsMap[pSPS -> seq_parameter_set_id] = pSPS;
        break;
      }

      case NAL_PPS:
      {
        std::shared_ptr<H264::PPS> pPPS = std::dynamic_pointer_cast<H264::PPS>(m_nalus[i].m_pNALUnit);
        writePPS(pPPS, out);
        m_ppsMap[pPPS -> pic_parameter_set_id] = pPPS;
        break;
      }

      case NAL_SLICE:
      case NAL_IDR_SLICE:
      {
        writeSlice(std::dynamic_pointer_cast<H264::Slice>(m_nalus[i].m_pNALUnit), out);
        break;
      }

      case NAL_AUD:
      {
        std::shared_ptr<H264::AUD> pAUD = std::dynamic_pointer_cast<H264::AUD>(m_nalus[i].m_pNALUnit);
        writeAUD(pAUD, out);
        break;
      }

      case NAL_SEI:
      {
        writeSEI(std::dynamic_pointer_cast<H264::SEI>(m_nalus[i].m_pNALUnit), out);
        break;
      }
    };
    out << std::endl;
  }
}

void H264InfoWriter::writeNALHeader(const NALUInfo& naluInfo, std::ostream &out)
{
  out << std::hex << "0x" << naluInfo.m_info.m_position << std::dec << ": ";
  out << H264Utils::NALUnitTypeToString(naluInfo.m_pNALUnit -> m_nalHeader.nal_unit_type) << std::endl;
}

void H264InfoWriter::writeSPS(std::shared_ptr<H264::SPS> pSPS, std::ostream &out)
{
  out << "\t" << "profile_idc = " << (int) pSPS -> profile_idc << " (" << H264Utils::ProfileToString(pSPS -> profile_idc) << ")" << std::endl;
  out << "\t" << "constraint_set0_flag = " << (int) pSPS -> constraint_set0_flag << std::endl;
  out << "\t" << "constraint_set1_flag = " << (int) pSPS -> constraint_set1_flag << std::endl;
  out << "\t" << "constraint_set2_flag = " << (int) pSPS -> constraint_set2_flag << std::endl;
  out << "\t" << "constraint_set3_flag = " << (int) pSPS -> constraint_set3_flag << std::endl;
  out << "\t" << "constraint_set4_flag = " << (int) pSPS -> constraint_set4_flag << std::endl;
  out << "\t" << "constraint_set5_flag = " << (int) pSPS -> constraint_set5_flag << std::endl;
  out << "\t" << "level_idc = " << (int) pSPS -> level_idc << " (" << H264Utils::LevelToString(pSPS -> level_idc) << ")" << std::endl;
  out << "\t" << "seq_parameter_set_id = " << (int) pSPS -> seq_parameter_set_id << std::endl;
  out << "\t" << "chroma_format_idc = " << (int) pSPS -> chroma_format_idc << std::endl;
  
  if(pSPS -> chroma_format_idc == 3)
    out << "\t" << "separate_colour_plane_flag = " << (int) pSPS -> separate_colour_plane_flag << std::endl;
    
  out << "\t" << "bit_depth_luma_minus8 = " << (int) pSPS -> bit_depth_luma_minus8 << std::endl;
  out << "\t" << "bit_depth_chroma_minus8 = " << (int) pSPS -> bit_depth_chroma_minus8 << std::endl;
  out << "\t" << "log2_max_frame_num_minus4 = " << (int) pSPS -> log2_max_frame_num_minus4 << std::endl;
  out << "\t" << "pic_order_cnt_type = " << (int) pSPS -> pic_order_cnt_type << std::endl;
  
  if(pSPS -> pic_order_cnt_type == 0)
    out << "\t" << "log2_max_pic_order_cnt_lsb_minus4 = " << (int) pSPS -> log2_max_pic_order_cnt_lsb_minus4 << std::endl;
  else if(pSPS -> pic_order_cnt_type == 1)
  {
    out << "\t" << "delta_pic_order_always_zero_flag = " << (int) pSPS -> delta_pic_order_always_zero_flag << std::endl;
    out << "\t" << "offset_for_non_ref_pic = " << (int) pSPS -> offset_for_non_ref_pic << std::endl;
    out << "\t" << "offset_for_top_to_bottom_field = " << (int) pSPS -> offset_for_top_to_bottom_field << std::endl;
    out << "\t" << "num_ref_frames_in_pic_order_cnt_cycle = " << (int) pSPS -> num_ref_frames_in_pic_order_cnt_cycle << std::endl;
  }
  
  out << "\t" << "max_num_ref_frames = " << (int) pSPS -> max_num_ref_frames << std::endl;
  out << "\t" << "gaps_in_frame_num_value_allowed_flag = " << (int) pSPS -> gaps_in_frame_num_value_allowed_flag << std::endl;
  out << "\t" << "pic_width_in_mbs_minus1 = " << (int) pSPS -> pic_width_in_mbs_minus1 << std::endl;
  out << "\t" << "pic_height_in_map_units_minus1 = " << (int) pSPS -> pic_height_in_map_units_minus1 << std::endl;
  out << "\t" << "frame_mbs_only_flag = " << (int) pSPS -> frame_mbs_only_flag << std::endl;
  
  if(!pSPS -> frame_mbs_only_flag)
    out << "\t" << "mb_adaptive_frame_field_flag = " << (int) pSPS -> mb_adaptive_frame_field_flag << std::endl;
    
  out << "\t" << "direct_8x8_inference_flag = " << (int) pSPS -> direct_8x8_inference_flag << std::endl;
  out << "\t" << "frame_cropping_flag = " << (int) pSPS -> frame_cropping_flag << std::endl;
  
  if(pSPS -> frame_cropping_flag)
  {
    out << "\t" << "frame_crop_left_offset = " << (int) pSPS -> frame_crop_left_offset << std::endl;
    out << "\t" << "frame_crop_right_offset = " << (int) pSPS -> frame_crop_right_offset << std::endl;
    out << "\t" << "frame_crop_top_offset = " << (int) pSPS -> frame_crop_top_offset << std::endl;
    out << "\t" << "frame_crop_bottom_offset = " << (int) pSPS -> frame_crop_bottom_offset << std::endl;
  }
  
  out << "\t" << "vui_parameters_present_flag = " << (int) pSPS -> vui_parameters_present_flag << std::endl;
  
  if(pSPS -> vui_parameters_present_flag)
    writeVuiParameters(pSPS -> vui_parameters, out, "\t");
}

void H264InfoWriter::writePPS(std::shared_ptr<H264::PPS> pPPS, std::ostream &out)
{
  out << "\t" << "pic_parameter_set_id = " << (int) pPPS -> pic_parameter_set_id << std::endl;
  out << "\t" << "seq_parameter_set_id = " << (int) pPPS -> seq_parameter_set_id << std::endl;
  out << "\t" << "entropy_coding_mode_flag = " << (int) pPPS -> entropy_coding_mode_flag << std::endl;
  out << "\t" << "bottom_field_pic_order_in_frame_present_flag = " << (int) pPPS -> bottom_field_pic_order_in_frame_present_flag << std::endl;
  out << "\t" << "num_slice_groups_minus1 = " << (int) pPPS -> num_slice_groups_minus1 << std::endl;
  out << "\t" << "num_ref_idx_l0_default_active_minus1 = " << (int) pPPS -> num_ref_idx_l0_default_active_minus1 << std::endl;
  out << "\t" << "num_ref_idx_l1_default_active_minus1 = " << (int) pPPS -> num_ref_idx_l1_default_active_minus1 << std::endl;
  out << "\t" << "weighted_pred_flag = " << (int) pPPS -> weighted_pred_flag << std::endl;
  out << "\t" << "weighted_bipred_idc = " << (int) pPPS -> weighted_bipred_idc << std::endl;
  out << "\t" << "pic_init_qp_minus26 = " << (int) pPPS -> pic_init_qp_minus26 << std::endl;
  out << "\t" << "pic_init_qs_minus26 = " << (int) pPPS -> pic_init_qs_minus26 << std::endl;
  out << "\t" << "chroma_qp_index_offset = " << (int) pPPS -> chroma_qp_index_offset << std::endl;
  out << "\t" << "deblocking_filter_control_present_flag = " << (int) pPPS -> deblocking_filter_control_present_flag << std::endl;
  out << "\t" << "constrained_intra_pred_flag = " << (int) pPPS -> constrained_intra_pred_flag << std::endl;
  out << "\t" << "redundant_pic_cnt_present_flag = " << (int) pPPS -> redundant_pic_cnt_present_flag << std::endl;
}

void H264InfoWriter::writeSlice(std::shared_ptr<H264::Slice> pSlice, std::ostream &out)
{
  out << "\t" << "first_mb_in_slice = " << (int) pSlice -> first_mb_in_slice << std::endl;
  out << "\t" << "slice_type = " << (int) pSlice -> slice_type << " (" << H264Utils::SliceTypeToString((Slice::SliceType)(pSlice -> slice_type % 5)) << ")" << std::endl;
  out << "\t" << "pic_parameter_set_id = " << (int) pSlice -> pic_parameter_set_id << std::endl;
  out << "\t" << "frame_num = " << (int) pSlice -> frame_num << std::endl;
  
  if(pSlice -> m_nalHeader.nal_unit_type == NAL_IDR_SLICE)
    out << "\t" << "idr_pic_id = " << (int) pSlice -> idr_pic_id << std::endl;
}

void H264InfoWriter::writeAUD(std::shared_ptr<H264::AUD> pAUD, std::ostream &out)
{
  out << "\t" << "primary_pic_type = " << (int) pAUD -> primary_pic_type << std::endl;
}

void H264InfoWriter::writeSEI(std::shared_ptr<H264::SEI> pSEI, std::ostream &out)
{
  out << "\t" << "SEI payload size = " << pSEI -> sei_payload.size() << " bytes" << std::endl;
}

void H264InfoWriter::writeVuiParameters(const H264::VuiParameters &vui, std::ostream &out, const std::string &prefix)
{
  out << prefix << "aspect_ratio_info_present_flag = " << (int) vui.aspect_ratio_info_present_flag << std::endl;
  if(vui.aspect_ratio_info_present_flag)
  {
    out << prefix << "aspect_ratio_idc = " << (int) vui.aspect_ratio_idc << std::endl;
    if(vui.aspect_ratio_idc == 255)
    {
      out << prefix << "sar_width = " << (int) vui.sar_width << std::endl;
      out << prefix << "sar_height = " << (int) vui.sar_height << std::endl;
    }
  }
  
  out << prefix << "overscan_info_present_flag = " << (int) vui.overscan_info_present_flag << std::endl;
  if(vui.overscan_info_present_flag)
    out << prefix << "overscan_appropriate_flag = " << (int) vui.overscan_appropriate_flag << std::endl;
    
  out << prefix << "video_signal_type_present_flag = " << (int) vui.video_signal_type_present_flag << std::endl;
  if(vui.video_signal_type_present_flag)
  {
    out << prefix << "video_format = " << (int) vui.video_format << std::endl;
    out << prefix << "video_full_range_flag = " << (int) vui.video_full_range_flag << std::endl;
    out << prefix << "colour_description_present_flag = " << (int) vui.colour_description_present_flag << std::endl;
    if(vui.colour_description_present_flag)
    {
      out << prefix << "colour_primaries = " << (int) vui.colour_primaries << std::endl;
      out << prefix << "transfer_characteristics = " << (int) vui.transfer_characteristics << std::endl;
      out << prefix << "matrix_coefficients = " << (int) vui.matrix_coefficients << std::endl;
    }
  }
  
  out << prefix << "timing_info_present_flag = " << (int) vui.timing_info_present_flag << std::endl;
  if(vui.timing_info_present_flag)
  {
    out << prefix << "num_units_in_tick = " << (int) vui.num_units_in_tick << std::endl;
    out << prefix << "time_scale = " << (int) vui.time_scale << std::endl;
    out << prefix << "fixed_frame_rate_flag = " << (int) vui.fixed_frame_rate_flag << std::endl;
  }
}

void H264InfoWriter::writeHrdParameters(const H264::HrdParameters &hrd, std::ostream &out, const std::string &prefix)
{
  out << prefix << "cpb_cnt_minus1 = " << (int) hrd.cpb_cnt_minus1 << std::endl;
  out << prefix << "bit_rate_scale = " << (int) hrd.bit_rate_scale << std::endl;
  out << prefix << "cpb_size_scale = " << (int) hrd.cpb_size_scale << std::endl;
  out << prefix << "initial_cpb_removal_delay_length_minus1 = " << (int) hrd.initial_cpb_removal_delay_length_minus1 << std::endl;
  out << prefix << "cpb_removal_delay_length_minus1 = " << (int) hrd.cpb_removal_delay_length_minus1 << std::endl;
  out << prefix << "dpb_output_delay_length_minus1 = " << (int) hrd.dpb_output_delay_length_minus1 << std::endl;
  out << prefix << "time_offset_length = " << (int) hrd.time_offset_length << std::endl;
}