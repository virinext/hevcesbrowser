#include "H264.h"

#include <cstring>

using namespace H264;

bool NALHeader::operator == (const NALHeader &other) const
{
  return forbidden_zero_bit == other.forbidden_zero_bit &&
         nal_ref_idc == other.nal_ref_idc &&
         nal_unit_type == other.nal_unit_type;
}

void VuiParameters::toDefault()
{
  aspect_ratio_info_present_flag = 0;
  aspect_ratio_idc = 0;
  sar_width = 0;
  sar_height = 0;
  overscan_info_present_flag = 0;
  overscan_appropriate_flag = 0;
  video_signal_type_present_flag = 0;
  video_format = 5;
  video_full_range_flag = 0;
  colour_description_present_flag = 0;
  colour_primaries = 2;
  transfer_characteristics = 2;
  matrix_coefficients = 2;
  chroma_loc_info_present_flag = 0;
  chroma_sample_loc_type_top_field = 0;
  chroma_sample_loc_type_bottom_field = 0;
  timing_info_present_flag = 0;
  num_units_in_tick = 0;
  time_scale = 0;
  fixed_frame_rate_flag = 0;
  nal_hrd_parameters_present_flag = 0;
  vcl_hrd_parameters_present_flag = 0;
  low_delay_hrd_flag = 0;
  pic_struct_present_flag = 0;
  bitstream_restriction_flag = 0;
  motion_vectors_over_pic_boundaries_flag = 1;
  max_bytes_per_pic_denom = 2;
  max_bits_per_mb_denom = 1;
  log2_max_mv_length_horizontal = 15;
  log2_max_mv_length_vertical = 15;
  num_reorder_frames = 0;
  max_dec_frame_buffering = 0;
}

bool VuiParameters::operator == (const VuiParameters &other) const
{
  return aspect_ratio_info_present_flag == other.aspect_ratio_info_present_flag &&
         aspect_ratio_idc == other.aspect_ratio_idc &&
         sar_width == other.sar_width &&
         sar_height == other.sar_height &&
         overscan_info_present_flag == other.overscan_info_present_flag &&
         overscan_appropriate_flag == other.overscan_appropriate_flag &&
         video_signal_type_present_flag == other.video_signal_type_present_flag &&
         video_format == other.video_format &&
         video_full_range_flag == other.video_full_range_flag &&
         colour_description_present_flag == other.colour_description_present_flag &&
         colour_primaries == other.colour_primaries &&
         transfer_characteristics == other.transfer_characteristics &&
         matrix_coefficients == other.matrix_coefficients &&
         chroma_loc_info_present_flag == other.chroma_loc_info_present_flag &&
         chroma_sample_loc_type_top_field == other.chroma_sample_loc_type_top_field &&
         chroma_sample_loc_type_bottom_field == other.chroma_sample_loc_type_bottom_field &&
         timing_info_present_flag == other.timing_info_present_flag &&
         num_units_in_tick == other.num_units_in_tick &&
         time_scale == other.time_scale &&
         fixed_frame_rate_flag == other.fixed_frame_rate_flag &&
         nal_hrd_parameters_present_flag == other.nal_hrd_parameters_present_flag &&
         vcl_hrd_parameters_present_flag == other.vcl_hrd_parameters_present_flag &&
         low_delay_hrd_flag == other.low_delay_hrd_flag &&
         pic_struct_present_flag == other.pic_struct_present_flag &&
         bitstream_restriction_flag == other.bitstream_restriction_flag &&
         motion_vectors_over_pic_boundaries_flag == other.motion_vectors_over_pic_boundaries_flag &&
         max_bytes_per_pic_denom == other.max_bytes_per_pic_denom &&
         max_bits_per_mb_denom == other.max_bits_per_mb_denom &&
         log2_max_mv_length_horizontal == other.log2_max_mv_length_horizontal &&
         log2_max_mv_length_vertical == other.log2_max_mv_length_vertical &&
         num_reorder_frames == other.num_reorder_frames &&
         max_dec_frame_buffering == other.max_dec_frame_buffering;
}

void HrdParameters::toDefault()
{
  cpb_cnt_minus1 = 0;
  bit_rate_scale = 0;
  cpb_size_scale = 0;
  bit_rate_value_minus1.clear();
  cpb_size_value_minus1.clear();
  cbr_flag.clear();
  initial_cpb_removal_delay_length_minus1 = 23;
  cpb_removal_delay_length_minus1 = 23;
  dpb_output_delay_length_minus1 = 23;
  time_offset_length = 24;
}

bool HrdParameters::operator == (const HrdParameters &other) const
{
  return cpb_cnt_minus1 == other.cpb_cnt_minus1 &&
         bit_rate_scale == other.bit_rate_scale &&
         cpb_size_scale == other.cpb_size_scale &&
         bit_rate_value_minus1 == other.bit_rate_value_minus1 &&
         cpb_size_value_minus1 == other.cpb_size_value_minus1 &&
         cbr_flag == other.cbr_flag &&
         initial_cpb_removal_delay_length_minus1 == other.initial_cpb_removal_delay_length_minus1 &&
         cpb_removal_delay_length_minus1 == other.cpb_removal_delay_length_minus1 &&
         dpb_output_delay_length_minus1 == other.dpb_output_delay_length_minus1 &&
         time_offset_length == other.time_offset_length;
}

NALUnit::NALUnit(NALHeader header):
  m_processFailed(false),
  m_nalHeader(header)
{

}

NALUnit::~NALUnit()
{

}

NALUnitType NALUnit::getType() const
{
  return m_nalHeader.nal_unit_type;
}

std::shared_ptr<NALUnit> NALUnit::copy() const
{
  return std::shared_ptr<NALUnit>(new NALUnit(m_nalHeader));
}

SPS::SPS():
  NALUnit(NALHeader())
{
  toDefault();
}

void SPS::toDefault()
{
  profile_idc = 0;
  constraint_set0_flag = 0;
  constraint_set1_flag = 0;
  constraint_set2_flag = 0;
  constraint_set3_flag = 0;
  constraint_set4_flag = 0;
  constraint_set5_flag = 0;
  reserved_zero_2bits = 0;
  level_idc = 0;
  seq_parameter_set_id = 0;
  chroma_format_idc = 1;
  separate_colour_plane_flag = 0;
  bit_depth_luma_minus8 = 0;
  bit_depth_chroma_minus8 = 0;
  qpprime_y_zero_transform_bypass_flag = 0;
  seq_scaling_matrix_present_flag = 0;
  log2_max_frame_num_minus4 = 0;
  pic_order_cnt_type = 0;
  log2_max_pic_order_cnt_lsb_minus4 = 0;
  delta_pic_order_always_zero_flag = 0;
  offset_for_non_ref_pic = 0;
  offset_for_top_to_bottom_field = 0;
  num_ref_frames_in_pic_order_cnt_cycle = 0;
  offset_for_ref_frame.clear();
  max_num_ref_frames = 0;
  gaps_in_frame_num_value_allowed_flag = 0;
  pic_width_in_mbs_minus1 = 0;
  pic_height_in_map_units_minus1 = 0;
  frame_mbs_only_flag = 1;
  mb_adaptive_frame_field_flag = 0;
  direct_8x8_inference_flag = 0;
  frame_cropping_flag = 0;
  frame_crop_left_offset = 0;
  frame_crop_right_offset = 0;
  frame_crop_top_offset = 0;
  frame_crop_bottom_offset = 0;
  vui_parameters_present_flag = 0;
  vui_parameters.toDefault();
}

bool SPS::operator == (const SPS &other) const
{
  return profile_idc == other.profile_idc &&
         constraint_set0_flag == other.constraint_set0_flag &&
         constraint_set1_flag == other.constraint_set1_flag &&
         constraint_set2_flag == other.constraint_set2_flag &&
         constraint_set3_flag == other.constraint_set3_flag &&
         constraint_set4_flag == other.constraint_set4_flag &&
         constraint_set5_flag == other.constraint_set5_flag &&
         level_idc == other.level_idc &&
         seq_parameter_set_id == other.seq_parameter_set_id &&
         chroma_format_idc == other.chroma_format_idc &&
         separate_colour_plane_flag == other.separate_colour_plane_flag &&
         bit_depth_luma_minus8 == other.bit_depth_luma_minus8 &&
         bit_depth_chroma_minus8 == other.bit_depth_chroma_minus8 &&
         log2_max_frame_num_minus4 == other.log2_max_frame_num_minus4 &&
         pic_order_cnt_type == other.pic_order_cnt_type &&
         log2_max_pic_order_cnt_lsb_minus4 == other.log2_max_pic_order_cnt_lsb_minus4 &&
         max_num_ref_frames == other.max_num_ref_frames &&
         pic_width_in_mbs_minus1 == other.pic_width_in_mbs_minus1 &&
         pic_height_in_map_units_minus1 == other.pic_height_in_map_units_minus1 &&
         frame_mbs_only_flag == other.frame_mbs_only_flag &&
         vui_parameters_present_flag == other.vui_parameters_present_flag &&
         (!vui_parameters_present_flag || vui_parameters == other.vui_parameters);
}

PPS::PPS():
  NALUnit(NALHeader())
{
  toDefault();
}

void PPS::toDefault()
{
  pic_parameter_set_id = 0;
  seq_parameter_set_id = 0;
  entropy_coding_mode_flag = 0;
  bottom_field_pic_order_in_frame_present_flag = 0;
  num_slice_groups_minus1 = 0;
  slice_group_map_type = 0;
  run_length_minus1.clear();
  top_left.clear();
  bottom_right.clear();
  slice_group_change_direction_flag = 0;
  slice_group_change_rate_minus1 = 0;
  pic_size_in_map_units_minus1 = 0;
  slice_group_id.clear();
  num_ref_idx_l0_default_active_minus1 = 0;
  num_ref_idx_l1_default_active_minus1 = 0;
  weighted_pred_flag = 0;
  weighted_bipred_idc = 0;
  pic_init_qp_minus26 = 0;
  pic_init_qs_minus26 = 0;
  chroma_qp_index_offset = 0;
  deblocking_filter_control_present_flag = 0;
  constrained_intra_pred_flag = 0;
  redundant_pic_cnt_present_flag = 0;
  transform_8x8_mode_flag = 0;
  pic_scaling_matrix_present_flag = 0;
  second_chroma_qp_index_offset = 0;
}

bool PPS::operator == (const PPS &other) const
{
  return pic_parameter_set_id == other.pic_parameter_set_id &&
         seq_parameter_set_id == other.seq_parameter_set_id &&
         entropy_coding_mode_flag == other.entropy_coding_mode_flag &&
         bottom_field_pic_order_in_frame_present_flag == other.bottom_field_pic_order_in_frame_present_flag &&
         num_slice_groups_minus1 == other.num_slice_groups_minus1 &&
         num_ref_idx_l0_default_active_minus1 == other.num_ref_idx_l0_default_active_minus1 &&
         num_ref_idx_l1_default_active_minus1 == other.num_ref_idx_l1_default_active_minus1 &&
         weighted_pred_flag == other.weighted_pred_flag &&
         weighted_bipred_idc == other.weighted_bipred_idc &&
         pic_init_qp_minus26 == other.pic_init_qp_minus26 &&
         pic_init_qs_minus26 == other.pic_init_qs_minus26 &&
         chroma_qp_index_offset == other.chroma_qp_index_offset &&
         deblocking_filter_control_present_flag == other.deblocking_filter_control_present_flag &&
         constrained_intra_pred_flag == other.constrained_intra_pred_flag &&
         redundant_pic_cnt_present_flag == other.redundant_pic_cnt_present_flag;
}

Slice::Slice(NALHeader header):
  NALUnit(header)
{
  toDefault();
}

void Slice::toDefault()
{
  first_mb_in_slice = 0;
  slice_type = 0;
  pic_parameter_set_id = 0;
  colour_plane_id = 0;
  frame_num = 0;
  field_pic_flag = 0;
  bottom_field_flag = 0;
  idr_pic_id = 0;
  pic_order_cnt_lsb = 0;
  delta_pic_order_cnt_bottom = 0;
  delta_pic_order_cnt.clear();
  redundant_pic_cnt = 0;
  direct_spatial_mv_pred_flag = 0;
  num_ref_idx_active_override_flag = 0;
  num_ref_idx_l0_active_minus1 = 0;
  num_ref_idx_l1_active_minus1 = 0;
  ref_pic_list_modification_flag_l0 = 0;
  ref_pic_list_modification_flag_l1 = 0;
  no_output_of_prior_pics_flag = 0;
  long_term_reference_flag = 0;
  adaptive_ref_pic_marking_mode_flag = 0;
  cabac_init_idc = 0;
  slice_qp_delta = 0;
  sp_for_switch_flag = 0;
  slice_qs_delta = 0;
  disable_deblocking_filter_idc = 0;
  slice_alpha_c0_offset_div2 = 0;
  slice_beta_offset_div2 = 0;
  slice_group_change_cycle = 0;
}

AUD::AUD():
  NALUnit(NALHeader())
{
  toDefault();
}

void AUD::toDefault()
{
  primary_pic_type = 0;
}

SEI::SEI(NALHeader header):
  NALUnit(header)
{
  toDefault();
}

void SEI::toDefault()
{
  sei_payload.clear();
}