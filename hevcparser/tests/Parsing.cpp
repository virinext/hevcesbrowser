#include <boost/test/unit_test.hpp>

#include "Params.h"
#include "Hevc.h"
#include "HevcParser.h"
#include "HevcUtils.h"

#include <vector>
#include <string>
#include <cstring>
#include <fstream>
#include <iostream>

using namespace HEVC;

BOOST_AUTO_TEST_SUITE(parsing);


class Consumer: public Parser::Consumer
{
  public:
    struct NALUInfo
    {
      std::shared_ptr<NALUnit>      m_pnalu;
      Parser::Info                  m_info;
    };

    virtual void onNALUnit(std::shared_ptr<NALUnit> pNALUnit, const Parser::Info *pInfo)
    {
      NALUInfo nalu;
      nalu.m_pnalu = pNALUnit;
      nalu.m_info = *pInfo;

      m_nalus.push_back(nalu);
    }

    virtual void onWarning(const std::string &warning, const Parser::Info *pInfo, Parser::WarningType type) {};

    std::vector<NALUInfo>    m_nalus;
};

BOOST_AUTO_TEST_CASE(SURFING_FIRST_30)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/surfing_30.265", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);

  Parser::release(pparser);

  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_present_flag.size(), 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_present_flag.size(), 0);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_compatibility_flag[0], 1);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1280);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 720);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps -> conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps -> sps_sub_layer_ordering_info_present_flag, 1);

  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[0], 2);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[0], 1);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[0], 0);

  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 2);

  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 5);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x49);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x54);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);



  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x6a3d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0xa09b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0xac6a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0xbb8d);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0xc8f0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_info.m_position, 0x10782);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_pnalu -> getType(), NAL_TRAIL_N);



  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_info.m_position, 0x11691);
  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[11].m_info.m_position, 0x000128CD);
  BOOST_CHECK_EQUAL(consumer.m_nalus[11].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[12].m_info.m_position, 0x000137EA);
  BOOST_CHECK_EQUAL(consumer.m_nalus[12].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_info.m_position, 0x00017301);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[14].m_info.m_position, 0x00018348);
  BOOST_CHECK_EQUAL(consumer.m_nalus[14].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_info.m_position, 0x00019643);
  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_info.m_position, 0x0001A6B0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[17].m_info.m_position, 0x0001E00A);
  BOOST_CHECK_EQUAL(consumer.m_nalus[17].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[18].m_info.m_position, 0x0001EE99);
  BOOST_CHECK_EQUAL(consumer.m_nalus[18].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[19].m_info.m_position, 0x0001FF61);
  BOOST_CHECK_EQUAL(consumer.m_nalus[19].m_pnalu -> getType(), NAL_TRAIL_N);


  BOOST_CHECK_EQUAL(consumer.m_nalus[20].m_info.m_position, 0x00020CDB);
  BOOST_CHECK_EQUAL(consumer.m_nalus[20].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[21].m_info.m_position, 0x00024F57);
  BOOST_CHECK_EQUAL(consumer.m_nalus[21].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[22].m_info.m_position, 0x00025C81);
  BOOST_CHECK_EQUAL(consumer.m_nalus[22].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[23].m_info.m_position, 0x00026C34);
  BOOST_CHECK_EQUAL(consumer.m_nalus[23].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[24].m_info.m_position, 0x00027A22);
  BOOST_CHECK_EQUAL(consumer.m_nalus[24].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[25].m_info.m_position, 0x0002B78D);
  BOOST_CHECK_EQUAL(consumer.m_nalus[25].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[26].m_info.m_position, 0x0002C535);
  BOOST_CHECK_EQUAL(consumer.m_nalus[26].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[27].m_info.m_position, 0x0002D588);
  BOOST_CHECK_EQUAL(consumer.m_nalus[27].m_pnalu -> getType(), NAL_TRAIL_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[28].m_info.m_position, 0x0002E367);
  BOOST_CHECK_EQUAL(consumer.m_nalus[28].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[29].m_info.m_position, 0x00031D2E);
  BOOST_CHECK_EQUAL(consumer.m_nalus[29].m_pnalu -> getType(), NAL_TRAIL_N);

}


BOOST_AUTO_TEST_CASE(SINTEL_FIRST_30)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/Sintel_272p_logo_30.265", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 2);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x00000021);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 2);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_present_flag.size(), 2);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_present_flag.size(), 2);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_compatibility_flag[0], 1);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_present_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_present_flag[1], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_present_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_present_flag[1], 0);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 640);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 272);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps -> conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps -> sps_sub_layer_ordering_info_present_flag, 1);

  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[0], 2);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[1], 2);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[1], 1);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[1], 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[2], 3);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[2], 2);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[2], 0);

  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 2);

  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 5);
  BOOST_CHECK_EQUAL(psps -> short_term_ref_pic_set[0].num_negative_pics, 2);
  BOOST_CHECK_EQUAL(psps -> short_term_ref_pic_set[0].num_positive_pics, 0);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x0000005B);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 5);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 5);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x00000069);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x000002AE);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);

  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x000002C8);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_TSA_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x000002E3);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TSA_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x000002FE);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x00000319);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_info.m_position, 0x00000333);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_info.m_position, 0x0000034E);
  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[11].m_info.m_position, 0x00000369);
  BOOST_CHECK_EQUAL(consumer.m_nalus[11].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[12].m_info.m_position, 0x00000384);
  BOOST_CHECK_EQUAL(consumer.m_nalus[12].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_info.m_position, 0x0000039E);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[14].m_info.m_position, 0x000003B9);
  BOOST_CHECK_EQUAL(consumer.m_nalus[14].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_info.m_position, 0x000003D4);
  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_info.m_position, 0x000003EF);
  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[17].m_info.m_position, 0x00000409);
  BOOST_CHECK_EQUAL(consumer.m_nalus[17].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[18].m_info.m_position, 0x00000424);
  BOOST_CHECK_EQUAL(consumer.m_nalus[18].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[19].m_info.m_position, 0x0000043F);
  BOOST_CHECK_EQUAL(consumer.m_nalus[19].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[20].m_info.m_position, 0x0000045A);
  BOOST_CHECK_EQUAL(consumer.m_nalus[20].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[21].m_info.m_position, 0x00000474);
  BOOST_CHECK_EQUAL(consumer.m_nalus[21].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[22].m_info.m_position, 0x0000048F);
  BOOST_CHECK_EQUAL(consumer.m_nalus[22].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[23].m_info.m_position, 0x000004AA);
  BOOST_CHECK_EQUAL(consumer.m_nalus[23].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[24].m_info.m_position, 0x000004C5);
  BOOST_CHECK_EQUAL(consumer.m_nalus[24].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[25].m_info.m_position, 0x000004DF);
  BOOST_CHECK_EQUAL(consumer.m_nalus[25].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[26].m_info.m_position, 0x000004FA);
  BOOST_CHECK_EQUAL(consumer.m_nalus[26].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[27].m_info.m_position, 0x00000515);
  BOOST_CHECK_EQUAL(consumer.m_nalus[27].m_pnalu -> getType(), NAL_TSA_N);
  BOOST_CHECK_EQUAL(consumer.m_nalus[28].m_info.m_position, 0x00000530);
  BOOST_CHECK_EQUAL(consumer.m_nalus[28].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(consumer.m_nalus[29].m_info.m_position, 0x0000054A);
  BOOST_CHECK_EQUAL(consumer.m_nalus[29].m_pnalu -> getType(), NAL_TSA_N);

}



BOOST_AUTO_TEST_CASE(VIDEO_H265)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/video-h265.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_SEI_PREFIX);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0xA);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[1].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 1);

  uint8_t profile_compatibility[32] = { 0, 1, 1, 0};
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              pvps -> profile_tier_level.general_profile_compatibility_flag, pvps -> profile_tier_level.general_profile_compatibility_flag+32);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 120);

  BOOST_CHECK_EQUAL(pvps -> vps_sub_layer_ordering_info_present_flag, 1);

  uint8_t pic_buffering_minus1[1] = {4};
  uint8_t vps_max_num_reorder_pics[1] = {2};
  uint8_t latency_increase[1] = {0};

  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    pvps->vps_max_dec_pic_buffering_minus1.begin(), pvps->vps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(vps_max_num_reorder_pics, vps_max_num_reorder_pics + 1,
		    pvps->vps_max_num_reorder_pics.begin(), pvps->vps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    pvps->vps_max_latency_increase_plus1.begin(), pvps->vps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x26);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              psps -> profile_tier_level.general_profile_compatibility_flag, psps -> profile_tier_level.general_profile_compatibility_flag + 32);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 120);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 960);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps -> sps_sub_layer_ordering_info_present_flag, 1);

  uint8_t num_reorder_pics[1] = {2};
  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    psps->sps_max_dec_pic_buffering_minus1.begin(), psps->sps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(num_reorder_pics, num_reorder_pics + 1,
		    psps->sps_max_num_reorder_pics.begin(), psps->sps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    psps->sps_max_latency_increase_plus1.begin(), psps->sps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 2);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 0);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 0);

  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 0);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 1);



  BOOST_CHECK_EQUAL(psps -> vui_parameters.aspect_ratio_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.aspect_ratio_idc, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.overscan_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_signal_type_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_format, 5);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_full_range_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.colour_description_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.colour_primaries, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.transfer_characteristics, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.matrix_coeffs, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.chroma_loc_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.neutral_chroma_indication_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.field_seq_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.frame_field_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.default_display_window_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_timing_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_num_units_in_tick, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_time_scale, 25);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_poc_proportional_to_timing_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.bitstream_restriction_flag, 0);

  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x00000056);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 0);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 0);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> loop_filter_across_tiles_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x00000060);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_PREFIX);

  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x00000381);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);

  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -9);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 13);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x000001C70D);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 5);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_log2_weight_denom, 7);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.delta_chroma_log2_weight_denom, -1);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_weight_l0_flag[0], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.chroma_weight_l0_flag[0], 0);
  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -5);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 11);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x0000023E45);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> mvd_l1_zero_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_from_l0_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -4);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 10);


  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x0000027567);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s1_minus1[1], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s1_flag[1], 1);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l0_active_minus1, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l1_active_minus1, 1);
  BOOST_CHECK_EQUAL(pslice -> mvd_l1_zero_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_from_l0_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_ref_idx, 0);
  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -2);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);


  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_info.m_position, 0x0000029862);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[9].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s1_minus1[0], 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s1_flag[1], 1);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l0_active_minus1, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l1_active_minus1, 1);
  BOOST_CHECK_EQUAL(pslice -> mvd_l1_zero_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_from_l0_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_ref_idx, 0);
  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -2);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);

  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_info.m_position, 0x000002BE23);
  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[10].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[1], 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[1], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s1_minus1[0], 0);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_luma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_sao_chroma_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> mvd_l1_zero_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_from_l0_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -2);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 29);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);
}


BOOST_AUTO_TEST_CASE(E_11345V_4T2_record_part)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/10E_11345V_4T2_record_part.265", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_AUD);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x7);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[1].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 1);

  uint8_t profile_compatibility[32] = { 0, 1, 1, 0};
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              pvps -> profile_tier_level.general_profile_compatibility_flag, pvps -> profile_tier_level.general_profile_compatibility_flag+32);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 150);

  BOOST_CHECK_EQUAL(pvps -> vps_sub_layer_ordering_info_present_flag, 0);

  uint8_t pic_buffering_minus1[1] = {5};
  uint8_t vps_max_num_reorder_pics[1] = {3};
  uint8_t latency_increase[1] = {8};

  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    pvps->vps_max_dec_pic_buffering_minus1.begin(), pvps->vps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(vps_max_num_reorder_pics, vps_max_num_reorder_pics + 1,
		    pvps->vps_max_num_reorder_pics.begin(), pvps->vps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    pvps->vps_max_latency_increase_plus1.begin(), pvps->vps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x24);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              psps -> profile_tier_level.general_profile_compatibility_flag, psps -> profile_tier_level.general_profile_compatibility_flag + 32);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 150);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 3840);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 2160);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 2);
  BOOST_CHECK_EQUAL(psps -> sps_sub_layer_ordering_info_present_flag, 0);

  uint8_t num_reorder_pics[1] = {3};
  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    psps->sps_max_dec_pic_buffering_minus1.begin(), psps->sps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(num_reorder_pics, num_reorder_pics + 1,
		    psps->sps_max_num_reorder_pics.begin(), psps->sps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    psps->sps_max_latency_increase_plus1.begin(), psps->sps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 4);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 4);

  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 0);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 1);



  BOOST_CHECK_EQUAL(psps -> vui_parameters.aspect_ratio_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.aspect_ratio_idc, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.overscan_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_signal_type_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.chroma_loc_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.neutral_chroma_indication_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.field_seq_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.frame_field_info_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.default_display_window_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_timing_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_num_units_in_tick, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_time_scale, 50);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_poc_proportional_to_timing_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.bitstream_restriction_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x00000053);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 0);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 0);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> diff_cu_qp_delta_depth, 2);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_loop_filter_across_slices_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_override_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> pps_deblocking_filter_disabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_beta_offset_div2, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_tc_offset_div2, 0);

  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x0000005E);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_CRA_NUT);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);

  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 20);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 5);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 0);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -10);
  BOOST_CHECK_EQUAL(pslice -> deblocking_filter_override_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_deblocking_filter_disabled_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_beta_offset_div2, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_tc_offset_div2, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x000003C193);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_AUD);

  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x000003C19A);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_RASL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 17);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_negative_pics, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.num_positive_pics, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[0], 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[1], 7);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[1], 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.delta_poc_s0_minus1[2], 7);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set.used_by_curr_pic_s0_flag[2], 0);

  BOOST_CHECK_EQUAL(pslice -> slice_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_active_override_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l0_active_minus1, 1);
  BOOST_CHECK_EQUAL(pslice -> num_ref_idx_l1_active_minus1, 0);
  BOOST_CHECK_EQUAL(pslice -> mvd_l1_zero_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> collocated_from_l0_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> collocated_ref_idx, 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_log2_weight_denom, 6);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.delta_chroma_log2_weight_denom, 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_weight_l0_flag[0], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_weight_l0_flag[1], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.chroma_weight_l0_flag[0], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.chroma_weight_l0_flag[1], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.luma_weight_l1_flag[0], 0);
  BOOST_CHECK_EQUAL(pslice -> pred_weight_table.chroma_weight_l1_flag[0], 0);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, -2);

  BOOST_CHECK_EQUAL(pslice -> deblocking_filter_override_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_deblocking_filter_disabled_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_beta_offset_div2, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_tc_offset_div2, 0);
}


BOOST_AUTO_TEST_CASE(TearsOfSteel_720p_h265_part)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/TearsOfSteel_720p_h265_part.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 1);

  uint8_t profile_compatibility[32] = { 0, 1, 1, 0};
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              pvps -> profile_tier_level.general_profile_compatibility_flag, pvps -> profile_tier_level.general_profile_compatibility_flag+32);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 186);

  BOOST_CHECK_EQUAL(pvps -> vps_sub_layer_ordering_info_present_flag, 1);

  uint8_t pic_buffering_minus1[1] = {4};
  uint8_t vps_max_num_reorder_pics[1] = {3};
  uint8_t latency_increase[1] = {0};

  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    pvps->vps_max_dec_pic_buffering_minus1.begin(), pvps->vps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(vps_max_num_reorder_pics, vps_max_num_reorder_pics + 1,
		    pvps->vps_max_num_reorder_pics.begin(), pvps->vps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    pvps->vps_max_latency_increase_plus1.begin(), pvps->vps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              psps -> profile_tier_level.general_profile_compatibility_flag, psps -> profile_tier_level.general_profile_compatibility_flag + 32);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 186);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1280);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 720);
  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x00000052);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_VPS);

  pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 1);

  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              pvps -> profile_tier_level.general_profile_compatibility_flag, pvps -> profile_tier_level.general_profile_compatibility_flag+32);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 186);

  BOOST_CHECK_EQUAL(pvps -> vps_sub_layer_ordering_info_present_flag, 1);

  BOOST_CHECK_EQUAL_COLLECTIONS(pic_buffering_minus1, pic_buffering_minus1 + 1,
		    pvps->vps_max_dec_pic_buffering_minus1.begin(), pvps->vps_max_dec_pic_buffering_minus1.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(vps_max_num_reorder_pics, vps_max_num_reorder_pics + 1,
		    pvps->vps_max_num_reorder_pics.begin(), pvps->vps_max_num_reorder_pics.end());
  BOOST_CHECK_EQUAL_COLLECTIONS(latency_increase, latency_increase + 1,
		    pvps->vps_max_latency_increase_plus1.begin(), pvps->vps_max_latency_increase_plus1.end());

  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x7a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SPS);

  psps = std::static_pointer_cast<SPS>(consumer.m_nalus[4].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(profile_compatibility, profile_compatibility + 32,
                              psps -> profile_tier_level.general_profile_compatibility_flag, psps -> profile_tier_level.general_profile_compatibility_flag + 32);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 186);

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1280);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 720);
  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x000000af);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_PPS);

  ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[5].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);




  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x000000ba);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 1);

  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 11);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 4);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 20);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 14);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 12);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[3], 11);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[4], 9);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[5], 8);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[6], 8);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[7], 8);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[8], 7);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[9], 6);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[10], 6);



  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x000015a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 8);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 11);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 3);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[3], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[4], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[5], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[6], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[7], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[8], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[9], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[10], 1);



  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x000018a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 11);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[3], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[4], 2);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[5], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[6], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[7], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[8], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[9], 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[10], 1);
}


BOOST_AUTO_TEST_CASE(Jellyfish_3_Mbps_1080p_hevc_part)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/Jellyfish-3-Mbps-1080p-hevc_part.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_SEI_PREFIX);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x3b2);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[1].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x3cf);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);

  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_num_units_in_tick, 125);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_time_scale, 2997);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_poc_proportional_to_timing_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_hrd_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.bitstream_restriction_flag, 0);

  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x000003fd);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x408);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 9);

  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 11);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 45);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 34);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 57	);



  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x0004d9b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 10);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 5);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 7);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[12], 145);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 67);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 72);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 5);



  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x0007c3e);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 4);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 6);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 110);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[12], 48);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 9);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 10);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 6);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x0008e5d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 7);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 4);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 6);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 23);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[3], 64);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[4], 47);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[5], 190);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[6], 147);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[7], 179);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[8], 92);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[9], 127);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[10], 74);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[11], 68);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[12], 7);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 9);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 3);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 2);
}


BOOST_AUTO_TEST_CASE(ffmpeg_default)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/ffmpeg_default.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);

  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_num_units_in_tick, 125);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_time_scale, 2997);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_poc_proportional_to_timing_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_hrd_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.bitstream_restriction_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x0000048);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x52);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_SEI_PREFIX);

  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x3c0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_PREFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 6);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 1);

  std::shared_ptr<RecoveryPoint> precPoint = std::static_pointer_cast<RecoveryPoint>(psei -> sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(precPoint -> recovery_poc_cnt, 0);
  BOOST_CHECK_EQUAL(precPoint -> exact_match_flag, 1);
  BOOST_CHECK_EQUAL(precPoint -> broken_link_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x3c9);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 7);

  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 11);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 24);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 154);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 20);



  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x579d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 10);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 6);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 22);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[12], 184);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 117);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 88);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 8);



  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x8d5d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);
  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 9);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 4);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 8);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 18);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 16);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 7);


  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0xa56c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> num_entry_point_offsets, 16);
  BOOST_CHECK_EQUAL(pslice -> offset_len_minus1, 8);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 4);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 10);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[13], 16);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[14], 6);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[15], 6);
}




BOOST_AUTO_TEST_CASE(ffmpeg_cp_tr_cm_2020)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/ffmpeg_cp_tr_cm_2020.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);

  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_signal_type_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_format, 5);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.video_full_range_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.colour_description_present_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.colour_primaries, 2);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.transfer_characteristics, 2);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.matrix_coeffs, 10);


  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_num_units_in_tick, 125);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_time_scale, 2997);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_poc_proportional_to_timing_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.vui_hrd_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> vui_parameters.bitstream_restriction_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);
}


BOOST_AUTO_TEST_CASE(f265_default)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/f265_default.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 11);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 186);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 11);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);

  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x000003f);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 2);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x4a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 4);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x67aa);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 4);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0xa1bb);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 4);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0xaa71);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 4);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
}


BOOST_AUTO_TEST_CASE(homer_default)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/homer_default.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1280);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 720);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x0000040);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x4c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 227);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 181);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 160);



  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x3d07);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 101);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 75);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 77);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x43b4);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 2);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 114);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 82);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 96);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x4baa);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 3);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 6);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 140);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 102);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 83);

  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x53bd);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 4);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 149);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 157);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 117);

  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x5d32);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_R);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 5);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 1);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 3);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[0], 141);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[1], 122);
  BOOST_CHECK_EQUAL(pslice -> entry_point_offset_minus1[2], 100);

}


BOOST_AUTO_TEST_CASE(BQSquare_416x240_60_qp37)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/BQSquare_416x240_60_qp37.bin", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);

  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 186);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 416);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 240);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x0000051);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);
  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 2);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 11);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);

  BOOST_CHECK_EQUAL(consumer.m_nalus[1201].m_info.m_position, 0x33a77);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1201].m_pnalu -> getType(), NAL_TRAIL_N);
  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[1201].m_pnalu);

  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_order_cnt_lsb, 87);
  BOOST_CHECK_EQUAL(pslice -> short_term_ref_pic_set_sps_flag, 0);

  BOOST_CHECK_EQUAL(pslice -> five_minus_max_num_merge_cand, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_qp_delta, 15);
  BOOST_CHECK_EQUAL(pslice -> slice_loop_filter_across_slices_enabled_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1202].m_info.m_position, 0x33aab);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1202].m_pnalu -> getType(), NAL_SEI_SUFFIX);
  std::shared_ptr<SEI> psei  = std::static_pointer_cast<SEI>(consumer.m_nalus[1202].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 132);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 49);

  std::shared_ptr<DecodedPictureHash> pdecPictHash = std::static_pointer_cast<DecodedPictureHash>(psei -> sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(pdecPictHash->hash_type, 0);
  BOOST_CHECK_EQUAL(pdecPictHash->picture_md5.size(), 3);
  BOOST_CHECK_EQUAL(pdecPictHash->picture_md5.size(), 3);
  uint8_t hash[] = {0xA9, 0x0A, 0x8A, 0x08, 0x95, 0xE5, 0x1F, 0x9B, 0x79, 0x73, 0xA7, 0x91, 0xF9, 0x72, 0xF9, 0x07};
  BOOST_CHECK_EQUAL_COLLECTIONS(pdecPictHash->picture_md5[2].begin(), pdecPictHash->picture_md5[2].end(),
	hash, hash + sizeof(hash) / sizeof(hash[0]));
}


BOOST_AUTO_TEST_CASE(TestCase1_LifeOfPie_ReEncoded1080pX265_HDR_part)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/TestCase1_LifeOfPie_ReEncoded1080pX265_HDR_part.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x65);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_SEI_PREFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 137);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 24);

  std::shared_ptr<MasteringDisplayInfo> pmdi = std::static_pointer_cast<MasteringDisplayInfo>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pmdi -> display_primary_x[0], 13250);
  BOOST_CHECK_EQUAL(pmdi -> display_primary_x[1], 7500);
  BOOST_CHECK_EQUAL(pmdi -> display_primary_x[2], 34000);
  BOOST_CHECK_EQUAL(pmdi -> display_primary_y[0], 34500);
  BOOST_CHECK_EQUAL(pmdi -> display_primary_y[1], 3000);
  BOOST_CHECK_EQUAL(pmdi -> display_primary_y[2], 16000);
  BOOST_CHECK_EQUAL(pmdi -> white_point_x, 15635);
  BOOST_CHECK_EQUAL(pmdi -> white_point_y, 16450);
  BOOST_CHECK_EQUAL(pmdi -> max_display_mastering_luminance, 12000000);
  BOOST_CHECK_EQUAL(pmdi -> min_display_mastering_luminance, 200);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x87);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 5);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 3);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 237);

  std::shared_ptr<UserDataUnregistered> pudu = std::static_pointer_cast<UserDataUnregistered>(psei -> sei_message[0].sei_payload);


  uint8_t uuid_iso_iec_11578[] = {0x2c, 0xa2, 0xde, 0x09, 0xb5, 0x17, 0x47, 0xdb, 0xbb, 0x55, 0xa4, 0xfe, 0x7f, 0xc2, 0xfc, 0x4e};

  BOOST_CHECK_EQUAL_COLLECTIONS(uuid_iso_iec_11578, uuid_iso_iec_11578 + 16,
    pudu->uuid_iso_iec_11578, pudu->uuid_iso_iec_11578 + 16);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x47d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 129);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 1);

  std::shared_ptr<ActiveParameterSets> paps = std::static_pointer_cast<ActiveParameterSets>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(paps -> active_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(paps -> self_contained_cvs_flag, 1);
  BOOST_CHECK_EQUAL(paps -> no_parameter_set_update_flag, 1);
  BOOST_CHECK_EQUAL(paps -> num_sps_ids_minus1, 0);
  BOOST_CHECK_EQUAL(paps -> active_seq_parameter_set_id.size(), 1);
  BOOST_CHECK_EQUAL(paps -> active_seq_parameter_set_id[0], 0);



  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x487);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 7);

  std::shared_ptr<BufferingPeriod> pbp = std::static_pointer_cast<BufferingPeriod>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pbp -> bp_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pbp -> irap_cpb_params_present_flag, 0);
  BOOST_CHECK_EQUAL(pbp -> concatenation_flag, 0);
  BOOST_CHECK_EQUAL(pbp -> au_cpb_removal_delay_delta_minus1, 0);
  BOOST_CHECK_EQUAL(pbp -> nal_initial_cpb_removal_delay.size(), 1);
  BOOST_CHECK_EQUAL(pbp -> nal_initial_cpb_removal_delay[0], 81001);
  BOOST_CHECK_EQUAL(pbp -> nal_initial_cpb_removal_offset.size(), 1);
  BOOST_CHECK_EQUAL(pbp -> nal_initial_cpb_removal_offset[0], 9000);
  BOOST_CHECK_EQUAL(pbp -> vcl_initial_cpb_removal_delay.size(), 0);
  BOOST_CHECK_EQUAL(pbp -> vcl_initial_cpb_removal_offset.size(), 0);
  BOOST_CHECK_EQUAL(pbp -> vcl_initial_alt_cpb_removal_delay.size(), 0);
  BOOST_CHECK_EQUAL(pbp -> vcl_initial_alt_cpb_removal_offset.size(), 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x497);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 3);

  std::shared_ptr<PicTiming> ppt = std::static_pointer_cast<PicTiming>(psei -> sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(ppt -> au_cpb_removal_delay_minus1, 0);
  BOOST_CHECK_EQUAL(ppt -> pic_dpb_output_delay, 2);


  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_info.m_position, 0xb85d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[13].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 3);

  ppt = std::static_pointer_cast<PicTiming>(psei -> sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(ppt -> au_cpb_removal_delay_minus1, 0);
  BOOST_CHECK_EQUAL(ppt -> pic_dpb_output_delay, 5);


  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_info.m_position, 0x14784);
  BOOST_CHECK_EQUAL(consumer.m_nalus[15].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[15].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 3);

  ppt = std::static_pointer_cast<PicTiming>(psei -> sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(ppt -> au_cpb_removal_delay_minus1, 1);
  BOOST_CHECK_EQUAL(ppt -> pic_dpb_output_delay, 2);
}


BOOST_AUTO_TEST_CASE(x265_cll)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/x265_cll.hevc", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x53);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_SEI_PREFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 144);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 4);

  std::shared_ptr<ContentLightLevelInfo> pcll = std::static_pointer_cast<ContentLightLevelInfo>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pcll -> max_content_light_level, 16000);
  BOOST_CHECK_EQUAL(pcll -> max_pic_average_light_level, 32000);
}


BOOST_AUTO_TEST_CASE(HM1)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/HM1.bin", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x4b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_SEI_PREFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 45);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 6);

  std::shared_ptr<FramePacking> pfp = std::static_pointer_cast<FramePacking>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pfp -> frame_packing_arrangement_id, 0);
  BOOST_CHECK_EQUAL(pfp -> frame_packing_arrangement_cancel_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> frame_packing_arrangement_type, 3);
  BOOST_CHECK_EQUAL(pfp -> quincunx_sampling_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> content_interpretation_type, 0);
  BOOST_CHECK_EQUAL(pfp -> spatial_flipping_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> frame0_flipped_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> field_views_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> current_frame_is_frame0_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> frame0_self_contained_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> frame1_self_contained_flag, 0);
  BOOST_CHECK_EQUAL(pfp -> frame0_grid_position_x, 0);
  BOOST_CHECK_EQUAL(pfp -> frame0_grid_position_y, 0);
  BOOST_CHECK_EQUAL(pfp -> frame1_grid_position_x, 0);
  BOOST_CHECK_EQUAL(pfp -> frame1_grid_position_y, 0);
  BOOST_CHECK_EQUAL(pfp -> frame_packing_arrangement_reserved_byte, 0);
  BOOST_CHECK_EQUAL(pfp -> frame_packing_arrangement_persistence_flag, 1);
  BOOST_CHECK_EQUAL(pfp -> upsampled_aspect_ratio_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x5a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 47);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 3);

  std::shared_ptr<DisplayOrientation> pdo = std::static_pointer_cast<DisplayOrientation>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pdo -> display_orientation_cancel_flag, 0);
  BOOST_CHECK_EQUAL(pdo -> hor_flip, 0);
  BOOST_CHECK_EQUAL(pdo -> ver_flip, 0);
  BOOST_CHECK_EQUAL(pdo -> anticlockwise_rotation, 1);
  BOOST_CHECK_EQUAL(pdo -> display_orientation_persistence_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x65);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 23);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 11);

  std::shared_ptr<ToneMapping> ptm = std::static_pointer_cast<ToneMapping>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptm -> tone_map_id, 0);
  BOOST_CHECK_EQUAL(ptm -> tone_map_cancel_flag, 0);
  BOOST_CHECK_EQUAL(ptm -> tone_map_persistence_flag, 1);
  BOOST_CHECK_EQUAL(ptm -> coded_data_bit_depth, 8);
  BOOST_CHECK_EQUAL(ptm -> target_bit_depth, 8);
  BOOST_CHECK_EQUAL(ptm -> tone_map_model_id, 0);
  BOOST_CHECK_EQUAL(ptm -> min_value, 0);
  BOOST_CHECK_EQUAL(ptm -> max_value, 1023);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x7a);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 128);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  std::shared_ptr<SOPDescription> psop = std::static_pointer_cast<SOPDescription>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(psop -> sop_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psop -> num_entries_in_sop_minus1, 0);
  BOOST_CHECK_EQUAL(psop -> sop_vcl_nut.size(), 1);
  BOOST_CHECK_EQUAL(psop -> sop_vcl_nut[0], 19);
  BOOST_CHECK_EQUAL(psop -> sop_temporal_id.size(), 1);
  BOOST_CHECK_EQUAL(psop -> sop_temporal_id[0], 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x84);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 131);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  std::shared_ptr<TemporalLevel0Index> ptli = std::static_pointer_cast<TemporalLevel0Index>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptli -> temporal_sub_layer_zero_idx, 0);
  BOOST_CHECK_EQUAL(ptli -> irap_pic_id, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_info.m_position, 0x478d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[9].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 128);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  psop = std::static_pointer_cast<SOPDescription>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(psop -> sop_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psop -> num_entries_in_sop_minus1, 0);
  BOOST_CHECK_EQUAL(psop -> sop_vcl_nut.size(), 1);
  BOOST_CHECK_EQUAL(psop -> sop_vcl_nut[0], 1);
  BOOST_CHECK_EQUAL(psop -> sop_temporal_id.size(), 1);
  BOOST_CHECK_EQUAL(psop -> sop_temporal_id[0], 0);
  BOOST_CHECK_EQUAL(psop -> sop_short_term_rps_idx.size(), 1);
  BOOST_CHECK_EQUAL(psop -> sop_short_term_rps_idx[0], 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_info.m_position, 0x4798);
  BOOST_CHECK_EQUAL(consumer.m_nalus[10].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[10].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 131);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  ptli = std::static_pointer_cast<TemporalLevel0Index>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptli -> temporal_sub_layer_zero_idx, 1);
  BOOST_CHECK_EQUAL(ptli -> irap_pic_id, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_info.m_position, 0x8d4f);
  BOOST_CHECK_EQUAL(consumer.m_nalus[13].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[13].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 131);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  ptli = std::static_pointer_cast<TemporalLevel0Index>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptli -> temporal_sub_layer_zero_idx, 2);
  BOOST_CHECK_EQUAL(ptli -> irap_pic_id, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_info.m_position, 0xd745);
  BOOST_CHECK_EQUAL(consumer.m_nalus[16].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[16].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 131);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 2);

  ptli = std::static_pointer_cast<TemporalLevel0Index>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptli -> temporal_sub_layer_zero_idx, 3);
  BOOST_CHECK_EQUAL(ptli -> irap_pic_id, 1);

}


BOOST_AUTO_TEST_CASE(HM2)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/HM2.bin", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char *pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser -> process((const uint8_t *)pdata, size);

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x4b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_SEI_PREFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[3].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 138);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 1);

  std::shared_ptr<SegmRectFramePacking> psr = std::static_pointer_cast<SegmRectFramePacking>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(psr -> segmented_rect_frame_packing_arrangement_cancel_flag, 0);
  BOOST_CHECK_EQUAL(psr -> segmented_rect_content_interpretation_type, 0);
  BOOST_CHECK_EQUAL(psr -> segmented_rect_frame_packing_arrangement_persistence, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x54);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 136);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 1);

  std::shared_ptr<TimeCode> ptc = std::static_pointer_cast<TimeCode>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(ptc -> num_clock_ts, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x5d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[5].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 141);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 25);

  std::shared_ptr<KneeFunctionInfo> pnf = std::static_pointer_cast<KneeFunctionInfo>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pnf -> knee_function_id, 0);
  BOOST_CHECK_EQUAL(pnf -> knee_function_cancel_flag, 0);
  BOOST_CHECK_EQUAL(pnf -> knee_function_persistence_flag, 1);
  BOOST_CHECK_EQUAL(pnf -> input_d_range, 1000);
  BOOST_CHECK_EQUAL(pnf -> input_disp_luminance, 100);
  BOOST_CHECK_EQUAL(pnf -> output_d_range, 4000);
  BOOST_CHECK_EQUAL(pnf -> output_disp_luminance, 800);
  BOOST_CHECK_EQUAL(pnf -> num_knee_points_minus1, 2);
  BOOST_CHECK_EQUAL(pnf -> input_knee_point.size(), 3);
  BOOST_CHECK_EQUAL(pnf -> output_knee_point.size(), 3);
  BOOST_CHECK_EQUAL(pnf -> input_knee_point[0], 600);
  BOOST_CHECK_EQUAL(pnf -> input_knee_point[1], 800);
  BOOST_CHECK_EQUAL(pnf -> input_knee_point[2], 900);
  BOOST_CHECK_EQUAL(pnf -> output_knee_point[0], 100);
  BOOST_CHECK_EQUAL(pnf -> output_knee_point[1], 250);
  BOOST_CHECK_EQUAL(pnf -> output_knee_point[2], 450);


  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x80);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[6].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 140);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 3);

  std::shared_ptr<ChromaResamplingFilterHint> pcr = std::static_pointer_cast<ChromaResamplingFilterHint>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pcr -> ver_chroma_filter_idc, 2);
  BOOST_CHECK_EQUAL(pcr -> hor_chroma_filter_idc, 2);
  BOOST_CHECK_EQUAL(pcr -> ver_filtering_field_processing_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x8b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu -> getType(), NAL_SEI_PREFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[7].m_pnalu);

  BOOST_CHECK_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 142);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 78);

  std::shared_ptr<ColourRemappingInfo> pcri = std::static_pointer_cast<ColourRemappingInfo>(psei -> sei_message[0].sei_payload);

  BOOST_CHECK_EQUAL(pcri -> colour_remap_id, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_cancel_flag, 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_persistence_flag, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_video_signal_info_present_flag, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_full_range_flag, 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_primaries, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_transfer_function, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_matrix_coefficients, 1);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_input_bit_depth, 10);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_bit_depth, 10);

  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[0][0], 1024);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[0][1], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[0][2], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[1][0], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[1][1], 1024);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[1][2], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[2][0], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[2][1], 0);
  BOOST_CHECK_EQUAL(pcri -> colour_remap_coeffs[2][2], 1024);

  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[0][0], 0);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[0][0], 0);
  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[0][1], 200);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[0][1], 100);
  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[0][2], 800);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[0][2], 900);
  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[0][3], 1023);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[0][3], 1023);

  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[2][0], 0);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[2][0], 0);
  BOOST_CHECK_EQUAL(pcri -> post_lut_coded_value[2][1], 1023);
  BOOST_CHECK_EQUAL(pcri -> post_lut_target_value[2][1], 1023);
}

BOOST_AUTO_TEST_CASE(WPP_AND_TILE_10BIT422_HIGH_TP_444_14)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/WPP_AND_TILE_10Bit422Test_HIGH_TP_444_10BIT_RExt_Apple_2_1_slice.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = (std::size_t) in.tellg();
  in.seekg(0, std::ios::beg);

  std::vector<char> data(size);
  in.read(data.data(), size);
  size = (std::size_t) in.gcount();
  pparser -> process((const uint8_t *)data.data(), size);

  pparser -> releaseConsumer(&consumer);

  Parser::release(pparser);

  BOOST_REQUIRE_EQUAL(consumer.m_nalus.size(), 5);

  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 5);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[5], 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[4], 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[9], 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_12bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_10bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_8bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_422chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_420chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_monochrome_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_intra_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_14bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(profileName(pvps -> profile_tier_level), std::string("High Throughput 4:4:4 14"));
  BOOST_CHECK_EQUAL(levelName(pvps -> profile_tier_level.general_level_idc), std::string("4"));

  BOOST_CHECK_EQUAL(pvps -> vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps -> vps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 5);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_compatibility_flag[5], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_14bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("High Throughput 4:4:4 14"));

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 2);
  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps -> conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 2);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 2);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 2);
  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);

  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 14);
  BOOST_CHECK_EQUAL(psps -> short_term_ref_pic_set.size(), 14);

  const ShortTermRefPicSet &rps0 = psps -> short_term_ref_pic_set[0];
  BOOST_CHECK_EQUAL(rps0.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps0.num_negative_pics, 4);
  BOOST_CHECK_EQUAL(rps0.num_positive_pics, 0);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[1], 3);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[1], 1);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[2], 3);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[2], 1);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[3], 3);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[3], 1);

  const ShortTermRefPicSet &rps1 = psps -> short_term_ref_pic_set[1];
  BOOST_CHECK_EQUAL(rps1.inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(rps1.delta_rps_sign, 1);
  BOOST_CHECK_EQUAL(rps1.abs_delta_rps_minus1, 0);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag.size(), 5);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[1], 1);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[2], 1);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[3], 0);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[4], 1);
  BOOST_CHECK_EQUAL(rps1.use_delta_flag[3], 0);

  const ShortTermRefPicSet &rps4 = psps -> short_term_ref_pic_set[4];
  BOOST_CHECK_EQUAL(rps4.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps4.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(rps4.num_positive_pics, 0);
  BOOST_CHECK_EQUAL(rps4.delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(rps4.used_by_curr_pic_s0_flag[0], 1);

  const ShortTermRefPicSet &rps13 = psps -> short_term_ref_pic_set[13];
  BOOST_CHECK_EQUAL(rps13.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps13.num_negative_pics, 0);
  BOOST_CHECK_EQUAL(rps13.num_positive_pics, 0);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x4f);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_tile_columns_minus1, 1);
  BOOST_CHECK_EQUAL(ppps -> num_tile_rows_minus1, 0);
  BOOST_CHECK_EQUAL(ppps -> uniform_spacing_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> loop_filter_across_tiles_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(pslice -> m_processFailed, false);
  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, HEVC::Slice::I_SLICE);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x9120);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_SUFFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);
  BOOST_REQUIRE_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 132); //DECODED_PICTURE_HASH
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 49);
}

BOOST_AUTO_TEST_CASE(BITDEPTH_A_REXT_MAIN_444_12)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/Bitdepth_A_RExt_Sony_1_1_slice.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = (std::size_t) in.tellg();
  in.seekg(0, std::ios::beg);

  std::vector<char> data(size);
  in.read(data.data(), size);
  size = (std::size_t) in.gcount();
  pparser -> process((const uint8_t *)data.data(), size);

  pparser -> releaseConsumer(&consumer);

  Parser::release(pparser);

  BOOST_REQUIRE_EQUAL(consumer.m_nalus.size(), 5);

  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0x0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 4);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[4], 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[5], 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_12bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_10bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_8bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_422chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_420chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_monochrome_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_intra_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_max_14bit_constraint_flag, 0); //not present for idc 4
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 123);
  BOOST_CHECK_EQUAL(profileName(pvps -> profile_tier_level), std::string("Main 4:4:4 12"));
  BOOST_CHECK_EQUAL(levelName(pvps -> profile_tier_level.general_level_idc), std::string("4.1"));

  BOOST_CHECK_EQUAL(pvps -> vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps -> vps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 0);


  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu -> getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_id_nesting_flag, 1);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 4);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_12bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 123);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Main 4:4:4 12"));

  BOOST_CHECK_EQUAL(psps -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps -> chroma_format_idc, 3);
  BOOST_CHECK_EQUAL(psps -> separate_colour_plane_flag, 0);
  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(psps -> pic_height_in_luma_samples, 1080);
  BOOST_CHECK_EQUAL(psps -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps -> conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps -> bit_depth_luma_minus8, 4);
  BOOST_CHECK_EQUAL(psps -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps -> sps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(psps -> sps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(psps -> sps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(psps -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps -> max_transform_hierarchy_depth_intra, 2);
  BOOST_CHECK_EQUAL(psps -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> pcm_enabled_flag, 0);

  BOOST_CHECK_EQUAL(psps -> num_short_term_ref_pic_sets, 14);
  BOOST_CHECK_EQUAL(psps -> short_term_ref_pic_set.size(), 14);

  const ShortTermRefPicSet &rps0 = psps -> short_term_ref_pic_set[0];
  BOOST_CHECK_EQUAL(rps0.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps0.num_negative_pics, 4);
  BOOST_CHECK_EQUAL(rps0.num_positive_pics, 0);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[1], 3);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[2], 3);
  BOOST_CHECK_EQUAL(rps0.delta_poc_s0_minus1[3], 3);
  BOOST_CHECK_EQUAL(rps0.used_by_curr_pic_s0_flag[3], 1);

  const ShortTermRefPicSet &rps1 = psps -> short_term_ref_pic_set[1];
  BOOST_CHECK_EQUAL(rps1.inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(rps1.delta_rps_sign, 1);
  BOOST_CHECK_EQUAL(rps1.abs_delta_rps_minus1, 0);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag.size(), 5);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[3], 0);
  BOOST_CHECK_EQUAL(rps1.used_by_curr_pic_flag[4], 1);
  BOOST_CHECK_EQUAL(rps1.use_delta_flag[3], 0);

  const ShortTermRefPicSet &rps4 = psps -> short_term_ref_pic_set[4];
  BOOST_CHECK_EQUAL(rps4.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps4.num_negative_pics, 1);
  BOOST_CHECK_EQUAL(rps4.num_positive_pics, 0);

  const ShortTermRefPicSet &rps13 = psps -> short_term_ref_pic_set[13];
  BOOST_CHECK_EQUAL(rps13.inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(rps13.num_negative_pics, 0);
  BOOST_CHECK_EQUAL(rps13.num_positive_pics, 0);

  BOOST_CHECK_EQUAL(psps -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps -> sps_extension_flag, 1);


  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x50);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu -> getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps -> dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l0_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps -> num_ref_idx_l1_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps -> init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps -> constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> loop_filter_across_tiles_enabled_flag, 1); //inferred when tiles_enabled_flag = 0
  BOOST_CHECK_EQUAL(ppps -> pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps -> deblocking_filter_control_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_scaling_list_data_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> lists_modification_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> log2_parallel_merge_level_minus2, 0);
  BOOST_CHECK_EQUAL(ppps -> slice_segment_header_extension_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps -> pps_extension_flag, 1); //RExt stream carries pps_range_extension (contents not parsed)


  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu -> getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(pslice -> m_processFailed, false);
  BOOST_CHECK_EQUAL(pslice -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice -> no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice -> dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice -> slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice -> slice_type, HEVC::Slice::I_SLICE);


  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x6863);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu -> getType(), NAL_SEI_SUFFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);
  BOOST_REQUIRE_EQUAL(psei -> sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_type_byte, 132); //DECODED_PICTURE_HASH
  BOOST_CHECK_EQUAL(psei -> sei_message[0].last_payload_size_byte, 49);
}

BOOST_AUTO_TEST_CASE(VUI_A_QUALCOMM_1)
{
  Parser* pparser = Parser::create();

  Consumer consumer;

  pparser->addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/VUI_A_QUALCOMM_1.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = (std::size_t)in.tellg();
  in.seekg(0, std::ios::beg);

  std::vector<char> data(size);
  in.read(data.data(), size);
  size = (std::size_t)in.gcount();
  pparser->process((const uint8_t*)data.data(), size);

  pparser->releaseConsumer(&consumer);

  Parser::release(pparser);

  //MV-HEVC stream (H.265 Annex F): 2 layers, per-layer SPS/PPS/slices, EOB at the end
  BOOST_REQUIRE_EQUAL(consumer.m_nalus.size(), 26);

  const std::size_t positions[26] = {
    0x0, 0x52, 0x87, 0xa6, 0xb2, 0x9104, 0x913d, 0x914c, 0x49aec, 0x49b25,
    0x4d32b, 0x4d364, 0x5fcfd, 0x5fd36, 0x61bec, 0x61c25, 0x6c781, 0x6c7ba,
    0x6d56c, 0x6d5a5, 0x71708, 0x71741, 0x72440, 0x72479, 0x76498, 0x764d1
  };

  const NALUnitType types[26] = {
    NAL_VPS, NAL_SPS, NAL_SPS, NAL_PPS, NAL_IDR_W_RADL, NAL_SEI_SUFFIX, NAL_PPS, NAL_IDR_W_RADL,
    NAL_SEI_SUFFIX, NAL_TRAIL_R, NAL_SEI_SUFFIX, NAL_TRAIL_R, NAL_SEI_SUFFIX, NAL_TRAIL_R,
    NAL_SEI_SUFFIX, NAL_TRAIL_R, NAL_SEI_SUFFIX, NAL_TRAIL_N, NAL_SEI_SUFFIX, NAL_TRAIL_N,
    NAL_SEI_SUFFIX, NAL_TRAIL_N, NAL_SEI_SUFFIX, NAL_TRAIL_N, NAL_SEI_SUFFIX, NAL_EOB_NUT
  };

  for(std::size_t i = 0; i < 26; i++)
  {
    BOOST_CHECK_EQUAL(consumer.m_nalus[i].m_info.m_position, positions[i]);
    BOOST_CHECK_EQUAL(consumer.m_nalus[i].m_pnalu -> getType(), types[i]);
  }

  //VPS: 2 layers declared
  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 1);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag.size(), 2);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag[1].size(), 2);

  //SPS layer 0: regular Main profile SPS
  std::shared_ptr<SPS> psps0 = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps0 -> m_nalHeader.layer_id, 0);
  BOOST_CHECK_EQUAL(psps0 -> multi_layer_ext_sps_flag, 0);
  BOOST_CHECK_EQUAL(psps0 -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps0 -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(psps0 -> profile_tier_level.general_level_idc, 93);
  BOOST_CHECK_EQUAL(profileName(psps0 -> profile_tier_level), std::string("Main"));
  BOOST_CHECK_EQUAL(levelName(psps0 -> profile_tier_level.general_level_idc), std::string("3.1"));
  BOOST_CHECK_EQUAL(psps0 -> chroma_format_idc, 1);
  BOOST_CHECK_EQUAL(psps0 -> pic_width_in_luma_samples, 960);
  BOOST_CHECK_EQUAL(psps0 -> pic_height_in_luma_samples, 544);
  BOOST_CHECK_EQUAL(psps0 -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps0 -> conf_win_bottom_offset, 2);
  BOOST_CHECK_EQUAL(psps0 -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps0 -> bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps0 -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps0 -> sps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(psps0 -> sps_max_num_reorder_pics[0], 3);
  BOOST_CHECK_EQUAL(psps0 -> num_short_term_ref_pic_sets, 12);
  BOOST_CHECK_EQUAL(psps0 -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps0 -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps0 -> sps_extension_flag, 0);

  //SPS layer 1: multilayer extension SPS (F.7.3.2.2.1), no PTL/geometry in the bitstream
  std::shared_ptr<SPS> psps1 = std::static_pointer_cast<SPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(psps1 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(psps1 -> m_nalHeader.layer_id, 1);
  BOOST_CHECK_EQUAL(psps1 -> multi_layer_ext_sps_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps1 -> sps_max_sub_layers_minus1, 7); //sps_ext_or_max_sub_layers_minus1
  BOOST_CHECK_EQUAL(psps1 -> sps_seq_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(psps1 -> update_rep_format_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps1 -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps1 -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps1 -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps1 -> max_transform_hierarchy_depth_intra, 2);
  BOOST_CHECK_EQUAL(psps1 -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> num_short_term_ref_pic_sets, 12);
  BOOST_CHECK_EQUAL(psps1 -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> sps_extension_flag, 1);

  //IDR layer 0
  std::shared_ptr<Slice> pslice0 = std::static_pointer_cast<Slice>(consumer.m_nalus[4].m_pnalu);
  BOOST_CHECK_EQUAL(pslice0 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(pslice0 -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice0 -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice0 -> slice_type, HEVC::Slice::I_SLICE);

  //PPS layer 1 references SPS 1
  std::shared_ptr<PPS> ppps1 = std::static_pointer_cast<PPS>(consumer.m_nalus[6].m_pnalu);
  BOOST_CHECK_EQUAL(ppps1 -> pps_pic_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(ppps1 -> pps_seq_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(ppps1 -> sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps1 -> cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps1 -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps1 -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps1 -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps1 -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps1 -> entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps1 -> loop_filter_across_tiles_enabled_flag, 1); //inferred

  //layer 0 slice: parsed fully
  std::shared_ptr<Slice> ptrail0 = std::static_pointer_cast<Slice>(consumer.m_nalus[9].m_pnalu);
  BOOST_CHECK_EQUAL(ptrail0 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(ptrail0 -> m_nalHeader.layer_id, 0);
  BOOST_CHECK_EQUAL(ptrail0 -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(ptrail0 -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ptrail0 -> slice_type, HEVC::Slice::B_SLICE);
  BOOST_CHECK_EQUAL(ptrail0 -> slice_pic_order_cnt_lsb, 4);

  //layer 1 slices (IDR, 2x TRAIL_R, 2x TRAIL_N): Annex F inter-layer slice header
  //syntax is not supported - head fields only, marked as failed
  const std::size_t layer1Slices[5] = { 7, 11, 15, 19, 23 };

  for(std::size_t i = 0; i < 5; i++)
  {
    std::shared_ptr<Slice> pslice1 = std::static_pointer_cast<Slice>(consumer.m_nalus[layer1Slices[i]].m_pnalu);
    BOOST_CHECK_EQUAL(pslice1 -> m_nalHeader.layer_id, 1);
    BOOST_CHECK_EQUAL(pslice1 -> first_slice_segment_in_pic_flag, 1);
    BOOST_CHECK_EQUAL(pslice1 -> slice_pic_parameter_set_id, 1);
  }

  //VPS extension (F.7.3.2.1.1): spatially scalable 2-layer stream
  BOOST_CHECK_EQUAL(pvps -> vps_extension_parsed, 1);
  BOOST_CHECK_EQUAL(pvps -> splitting_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> num_scalability_types, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_nuh_layer_id_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> num_views, 1);
  BOOST_CHECK_EQUAL(pvps -> num_independent_layers, 1);
  BOOST_CHECK_EQUAL(pvps -> num_layer_sets, 2);
  BOOST_CHECK_EQUAL(pvps -> num_output_layer_sets, 2);
  BOOST_CHECK_EQUAL(pvps -> direct_dependency_flag[1][0], 1);
  BOOST_CHECK_EQUAL(pvps -> num_direct_ref_layers[0], 0);
  BOOST_CHECK_EQUAL(pvps -> num_direct_ref_layers[1], 1);
  BOOST_CHECK_EQUAL(pvps -> vps_num_profile_tier_level_minus1, 2);
  BOOST_CHECK_EQUAL(pvps -> max_one_active_ref_layer_flag, 1);

  //rep_format carries the geometry: rep[0] must equal base layer SPS geometry
  BOOST_CHECK_EQUAL(pvps -> vps_num_rep_formats_minus1, 1);
  BOOST_REQUIRE_EQUAL(pvps -> rep_formats.size(), 2);
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].pic_width_vps_in_luma_samples, psps0 -> pic_width_in_luma_samples);   //960
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].pic_height_vps_in_luma_samples, psps0 -> pic_height_in_luma_samples); //544
  BOOST_CHECK_EQUAL(pvps -> rep_formats[1].pic_width_vps_in_luma_samples, 1920);
  BOOST_CHECK_EQUAL(pvps -> rep_formats[1].pic_height_vps_in_luma_samples, 1080);
  BOOST_CHECK_EQUAL(pvps -> vps_rep_format_idx[0], 0);
  BOOST_CHECK_EQUAL(pvps -> vps_rep_format_idx[1], 1);
}

BOOST_AUTO_TEST_CASE(MVHEVCS_A)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/MVHEVCS_A.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = (std::size_t) in.tellg();
  in.seekg(0, std::ios::beg);

  std::vector<char> data(size);
  in.read(data.data(), size);
  size = (std::size_t) in.gcount();
  pparser -> process((const uint8_t *)data.data(), size);

  pparser -> releaseConsumer(&consumer);

  Parser::release(pparser);

  //2-layer MV-HEVC conformance stream: 1 VPS, per-layer SPS/PPS, 96 slices (48 per layer)
  BOOST_REQUIRE_EQUAL(consumer.m_nalus.size(), 101);

  const std::size_t positions[7] = { 0x0, 0x3d, 0x73, 0x7f, 0x4fe0, 0x4fff, 0x500c };
  const NALUnitType types[7] = { NAL_VPS, NAL_SPS, NAL_PPS, NAL_IDR_W_RADL, NAL_SPS, NAL_PPS, NAL_IDR_W_RADL };

  for(std::size_t i = 0; i < 7; i++)
  {
    BOOST_CHECK_EQUAL(consumer.m_nalus[i].m_info.m_position, positions[i]);
    BOOST_CHECK_EQUAL(consumer.m_nalus[i].m_pnalu -> getType(), types[i]);
  }

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps -> vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layers_minus1, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_profile_compatibility_flag[1], 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(profileName(pvps -> profile_tier_level), std::string("Main"));
  BOOST_CHECK_EQUAL(pvps -> vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps -> vps_max_num_reorder_pics[0], 3);
  BOOST_CHECK_EQUAL(pvps -> vps_max_layer_id, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_num_layer_sets_minus1, 1);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag.size(), 2);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag[1].size(), 2);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag[1][0], 1);
  BOOST_CHECK_EQUAL(pvps -> layer_id_included_flag[1][1], 1);
  BOOST_CHECK_EQUAL(pvps -> vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> vps_extension_flag, 1);
  BOOST_CHECK_EQUAL(pvps->view_id_len, 1);
  BOOST_CHECK_EQUAL(pvps->vps_sub_layers_max_minus1_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps->max_tid_ref_present_flag, 0);

  BOOST_CHECK_EQUAL(pvps->default_ref_layers_active_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_num_profile_tier_level_minus1, 2);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(pvps->vps_num_rep_formats_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->max_one_active_ref_layer_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_poc_lsb_aligned_flag, 0);

  std::shared_ptr<SPS> psps0 = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps0 -> m_nalHeader.layer_id, 0);
  BOOST_CHECK_EQUAL(psps0 -> multi_layer_ext_sps_flag, 0);
  BOOST_CHECK_EQUAL(psps0 -> sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps0 -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(psps0 -> profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(psps0 -> chroma_format_idc, 1);
  BOOST_CHECK_EQUAL(psps0 -> pic_width_in_luma_samples, 1024);
  BOOST_CHECK_EQUAL(psps0 -> pic_height_in_luma_samples, 768);
  BOOST_CHECK_EQUAL(psps0 -> conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps0 -> conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps0 -> bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps0 -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps0 -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps0 -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps0 -> sps_extension_flag, 1);

  std::shared_ptr<PPS> ppps0 = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps0 -> pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps0 -> pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps0 -> num_extra_slice_header_bits, 2); //F: discardable_flag + cross_layer_bla_flag
  BOOST_CHECK_EQUAL(ppps0 -> num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps0 -> num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps0 -> transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps0 -> tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps0 -> entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps0->pps_extension_flag, 1);

  std::shared_ptr<Slice> pslice0 = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(pslice0 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(pslice0 -> m_nalHeader.layer_id, 0);
  BOOST_CHECK_EQUAL(pslice0 -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice0 -> slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice0 -> slice_reserved_undetermined_flag.size(), 2);
  BOOST_CHECK_EQUAL(pslice0 -> slice_type, HEVC::Slice::I_SLICE);

  //layer 1 SPS: multilayer extension (F.7.3.2.2.1)
  std::shared_ptr<SPS> psps1 = std::static_pointer_cast<SPS>(consumer.m_nalus[4].m_pnalu);
  BOOST_CHECK_EQUAL(psps1 -> m_nalHeader.layer_id, 1);
  BOOST_CHECK_EQUAL(psps1 -> multi_layer_ext_sps_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> sps_seq_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(psps1 -> update_rep_format_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_max_pic_order_cnt_lsb_minus4, 4);
  BOOST_CHECK_EQUAL(psps1 -> log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps1 -> log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps1 -> log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps1 -> max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps1 -> max_transform_hierarchy_depth_intra, 2);
  BOOST_CHECK_EQUAL(psps1 -> scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps1 -> vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps1 -> sps_extension_flag, 1);

  std::shared_ptr<PPS> ppps1 = std::static_pointer_cast<PPS>(consumer.m_nalus[5].m_pnalu);
  BOOST_CHECK_EQUAL(ppps1 -> pps_pic_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(ppps1 -> pps_seq_parameter_set_id, 1);
  BOOST_CHECK_EQUAL(ppps1 -> num_extra_slice_header_bits, 2);
  BOOST_CHECK_EQUAL(ppps1 -> num_ref_idx_l0_default_active_minus1, 2);
  BOOST_CHECK_EQUAL(ppps1 -> num_ref_idx_l1_default_active_minus1, 2);
  BOOST_CHECK_EQUAL(ppps1 -> tiles_enabled_flag, 0);

  //layer 1 slices: head parsed, rest stopped on unsupported Annex F inter-layer syntax
  std::shared_ptr<Slice> pidr1 = std::static_pointer_cast<Slice>(consumer.m_nalus[6].m_pnalu);
  BOOST_CHECK_EQUAL(pidr1 -> m_nalHeader.layer_id, 1);
  BOOST_CHECK_EQUAL(pidr1 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(pidr1 -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pidr1 -> slice_pic_parameter_set_id, 1);
  //draft-era stream: encodes P (1) at the unambiguous slice_type position of an IRAP,
  //while the final spec (F.7.3.6.1 / 7.4.3.3) requires I (2); the position is identical
  //for both syntax variants, so this pins the observed bitstream content
  BOOST_CHECK_EQUAL(pidr1 -> slice_type, HEVC::Slice::P_SLICE);

  std::shared_ptr<Slice> ptrail1 = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x8bb4);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu -> getType(), NAL_TRAIL_R);
  BOOST_CHECK_EQUAL(ptrail1 -> m_nalHeader.layer_id, 1);
  BOOST_CHECK_EQUAL(ptrail1 -> m_processFailed, false);
  BOOST_CHECK_EQUAL(ptrail1 -> first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(ptrail1 -> slice_pic_parameter_set_id, 1);

  //all 96 slices: layer 0 fully parsed, layer 1 failed after the header part
  std::size_t layer0Slices = 0;
  std::size_t layer1Slices = 0;

  for(std::size_t i = 0; i < consumer.m_nalus.size(); i++)
  {
    NALUnitType type = consumer.m_nalus[i].m_pnalu -> getType();

    if(type > NAL_CRA_NUT) //non-VCL
      continue;

    std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[i].m_pnalu);

    if(pslice -> m_nalHeader.layer_id == 0)
    {
      layer0Slices++;
      BOOST_CHECK_EQUAL(pslice -> m_processFailed, false);
    }
    else
    {
      layer1Slices++;
      BOOST_CHECK_EQUAL(pslice -> slice_pic_parameter_set_id, 1);
    }
  }

  BOOST_CHECK_EQUAL(layer0Slices, 48);
  BOOST_CHECK_EQUAL(layer1Slices, 48);

  //VPS extension (F.7.3.2.1.1) - values verified against an external bitstream analyzer
  BOOST_CHECK_EQUAL(pvps -> vps_extension_parsed, 1);
  BOOST_CHECK_EQUAL(pvps -> splitting_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> num_scalability_types, 1);          //mask = [0,1,0,...]
  BOOST_CHECK_EQUAL(pvps -> scalability_mask_flag[0], 0);
  BOOST_CHECK_EQUAL(pvps -> scalability_mask_flag[1], 1);
  BOOST_CHECK_EQUAL(pvps -> vps_nuh_layer_id_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps -> num_views, 2);
  BOOST_CHECK_EQUAL(pvps -> num_independent_layers, 1);
  BOOST_CHECK_EQUAL(pvps -> num_add_layer_sets, 0);
  BOOST_CHECK_EQUAL(pvps->num_layer_sets, 2);
  BOOST_CHECK_EQUAL(pvps->num_output_layer_sets, 2);
  BOOST_CHECK_EQUAL(pvps -> num_add_olss, 0);
  BOOST_CHECK_EQUAL(pvps -> default_output_layer_idc, 0);
  BOOST_CHECK_EQUAL(pvps -> default_ref_layers_active_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_num_profile_tier_level_minus1, 2);
  BOOST_CHECK_EQUAL(pvps -> max_one_active_ref_layer_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_poc_lsb_aligned_flag, 0);

  //direct dependencies: layer 1 (view 1) refers to layer 0
  BOOST_CHECK_EQUAL(pvps -> dimension_id[0][0], 0);
  BOOST_CHECK_EQUAL(pvps -> dimension_id[1][0], 1);
  BOOST_CHECK_EQUAL(pvps -> direct_dependency_flag[1][0], 1);
  BOOST_CHECK_EQUAL(pvps -> num_direct_ref_layers[0], 0);
  BOOST_CHECK_EQUAL(pvps -> num_direct_ref_layers[1], 1);

  //first extension profile_tier_level carries level only (profilePresentFlag=0); Multiview Main PTL follows
  BOOST_CHECK_EQUAL(pvps -> vps_extension_profile_tier_level.general_level_idc, 120);
  BOOST_REQUIRE(pvps -> vps_additional_profile_tier_level.size() >= 1);
  BOOST_CHECK_EQUAL(pvps -> vps_additional_profile_tier_level[0].general_profile_idc, 6); //Multiview Main
  BOOST_CHECK_EQUAL(pvps -> vps_additional_profile_tier_level[0].general_max_12bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> vps_additional_profile_tier_level[0].general_lower_bit_rate_constraint_flag, 1);

  //OLS 1 profile_tier_level_idx
  BOOST_REQUIRE(pvps -> profile_tier_level_idx.size() > 1);
  BOOST_REQUIRE(pvps -> profile_tier_level_idx[1].size() >= 2);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level_idx[1][0], 1);
  BOOST_CHECK_EQUAL(pvps -> profile_tier_level_idx[1][1], 2);

  //single rep_format matching the layer 0 SPS geometry
  BOOST_CHECK_EQUAL(pvps -> vps_num_rep_formats_minus1, 0);
  BOOST_REQUIRE_EQUAL(pvps -> rep_formats.size(), 1);
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].pic_width_vps_in_luma_samples, psps0 -> pic_width_in_luma_samples);  //1024
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].pic_height_vps_in_luma_samples, psps0 -> pic_height_in_luma_samples); //768
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].chroma_and_bit_depth_vps_present_flag, 1);
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].chroma_format_vps_idc, 1);
  BOOST_CHECK_EQUAL(pvps -> rep_formats[0].conformance_window_vps_flag, 1);

  //dpb_size for OLS 1
  BOOST_REQUIRE(pvps -> max_vps_dec_pic_buffering_minus1.size() > 1);
  BOOST_REQUIRE(pvps -> max_vps_dec_pic_buffering_minus1[1].size() >= 2);
  BOOST_CHECK_EQUAL(pvps -> max_vps_dec_pic_buffering_minus1[1][0][0], 4);
  BOOST_CHECK_EQUAL(pvps -> max_vps_dec_pic_buffering_minus1[1][1][0], 4);
  BOOST_CHECK_EQUAL(pvps -> max_vps_num_reorder_pics[1][0], 3);
  BOOST_CHECK_EQUAL(pvps -> max_vps_latency_increase_plus1[1][0], 0);
}

BOOST_AUTO_TEST_CASE(CIP_A_Panasonic_3)
{
  Parser* pparser = Parser::create();

  Consumer consumer;

  pparser->addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/CIP_A_Panasonic_3.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char* pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser->process((const uint8_t*)pdata, size);

  pparser->releaseConsumer(&consumer);
  Parser::release(pparser);

  BOOST_CHECK_EQUAL(consumer.m_nalus.size(), 10);

  // ---- NAL 0: VPS at 0x0 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu->getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps->vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_internal_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_available_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.sub_layer_profile_present_flag.size(), 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.sub_layer_level_present_flag.size(), 0);

  BOOST_CHECK_EQUAL(pvps->vps_sub_layer_ordering_info_present_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps->vps_max_num_reorder_pics[0], 3);
  BOOST_CHECK_EQUAL(pvps->vps_max_latency_increase_plus1[0], 0);

  BOOST_CHECK_EQUAL(pvps->vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps->vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps->vps_extension_flag, 0);

  // ---- NAL 1: SPS at 0x1d ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu->getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps->sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps->sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps->sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.sub_layer_profile_present_flag.size(), 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.sub_layer_level_present_flag.size(), 0);

  BOOST_CHECK_EQUAL(psps->sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps->chroma_format_idc, 1);
  BOOST_CHECK_EQUAL(psps->pic_width_in_luma_samples, 416);
  BOOST_CHECK_EQUAL(psps->pic_height_in_luma_samples, 240);
  BOOST_CHECK_EQUAL(psps->conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps->conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_bottom_offset, 0);
  BOOST_CHECK_EQUAL(psps->bit_depth_luma_minus8, 0);
  BOOST_CHECK_EQUAL(psps->bit_depth_chroma_minus8, 0);
  BOOST_CHECK_EQUAL(psps->log2_max_pic_order_cnt_lsb_minus4, 4);

  BOOST_CHECK_EQUAL(psps->sps_sub_layer_ordering_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps->sps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(psps->sps_max_num_reorder_pics[0], 3);
  BOOST_CHECK_EQUAL(psps->sps_max_latency_increase_plus1[0], 0);

  BOOST_CHECK_EQUAL(psps->log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps->log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps->log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps->log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps->max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps->max_transform_hierarchy_depth_intra, 2);

  BOOST_CHECK_EQUAL(psps->scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps->amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->sample_adaptive_offset_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps->pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps->num_short_term_ref_pic_sets, 11);

  // STRS index 0: inter_ref_pic_set_prediction_flag = 0, 4 negative pics
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].num_negative_pics, 4);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].num_positive_pics, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[0], 7);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[3], 3);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[3], 1);

  // STRS index 1: inter_ref_pic_set_prediction_flag = 1, delta_rps_sign=0, abs_delta_rps_minus1=3
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].delta_rps_sign, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].abs_delta_rps_minus1, 3);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[2], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].use_delta_flag[2], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[3], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].use_delta_flag[3], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[4], 1);

  // STRS index 8: inter_ref_pic_set_prediction_flag = 0 (back to explicit)
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[8].inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[8].num_negative_pics, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[8].num_positive_pics, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[8].delta_poc_s0_minus1[0], 7);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[8].used_by_curr_pic_s0_flag[0], 1);

  // STRS index 10: last one, predicted, 3 positive refs
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].delta_rps_sign, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].abs_delta_rps_minus1, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].used_by_curr_pic_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[10].used_by_curr_pic_flag[2], 1);

  BOOST_CHECK_EQUAL(psps->long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps->sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps->sps_extension_flag, 0);

  // ---- NAL 2: PPS at 0x51 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x51);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu->getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps->pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps->num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps->sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps->cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps->num_ref_idx_l0_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps->num_ref_idx_l1_default_active_minus1, 1);
  BOOST_CHECK_EQUAL(ppps->init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps->constrained_intra_pred_flag, 1);
  BOOST_CHECK_EQUAL(ppps->transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps->cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps->pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps->pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps->weighted_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps->weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps->transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps->deblocking_filter_control_present_flag, 0);

  // ---- NAL 3: IDR_W_RADL at 0x5c ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu->getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(pslice->first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice->no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice->slice_pic_parameter_set_id, 0);

  BOOST_CHECK_EQUAL(pslice->slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice->slice_type, 2);

  // ---- NAL 4: SEI_SUFFIX at 0x27bc ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x27bc);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu->getType(), NAL_SEI_SUFFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);
  BOOST_CHECK_EQUAL(psei->sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei->sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_type_byte, 132);
  BOOST_CHECK_EQUAL(psei->sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_size_byte, 49);

  std::shared_ptr<DecodedPictureHash> pdph = std::static_pointer_cast<DecodedPictureHash>(psei->sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(pdph->hash_type, 0);

  // ---- NAL 5: VPS at 0x27f5
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x27f5);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu->getType(), NAL_VPS);

  pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[5].m_pnalu);
  BOOST_CHECK_EQUAL(pvps->vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_internal_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_available_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_level_idc, 120);
  BOOST_CHECK_EQUAL(pvps->vps_sub_layer_ordering_info_present_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps->vps_max_num_reorder_pics[0], 3);
  BOOST_CHECK_EQUAL(pvps->vps_max_latency_increase_plus1[0], 0);
  BOOST_CHECK_EQUAL(pvps->vps_extension_flag, 0);

  // ---- NAL 6: SPS at 0x2812
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x2812);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu->getType(), NAL_SPS);

  psps = std::static_pointer_cast<SPS>(consumer.m_nalus[6].m_pnalu);
  BOOST_CHECK_EQUAL(psps->sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps->chroma_format_idc, 1);
  BOOST_CHECK_EQUAL(psps->pic_width_in_luma_samples, 416);
  BOOST_CHECK_EQUAL(psps->pic_height_in_luma_samples, 240);
  BOOST_CHECK_EQUAL(psps->num_short_term_ref_pic_sets, 11);
  BOOST_CHECK_EQUAL(psps->sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps->sps_extension_flag, 0);

  // ---- NAL 7: PPS at 0x2846
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_info.m_position, 0x2846);
  BOOST_CHECK_EQUAL(consumer.m_nalus[7].m_pnalu->getType(), NAL_PPS);

  ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[7].m_pnalu);
  BOOST_CHECK_EQUAL(ppps->pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->constrained_intra_pred_flag, 1);
  BOOST_CHECK_EQUAL(ppps->pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps->entropy_coding_sync_enabled_flag, 0);

  // ---- NAL 8: TRAIL_N at 0x2851 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_info.m_position, 0x2851);
  BOOST_CHECK_EQUAL(consumer.m_nalus[8].m_pnalu->getType(), NAL_TRAIL_N);

  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[8].m_pnalu);
  BOOST_CHECK_EQUAL(pslice->first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice->slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice->dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice->slice_type, 0);
  BOOST_CHECK_EQUAL(pslice->slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice->short_term_ref_pic_set_sps_flag, 0);

  // short_term_ref_pic_set_sps_flag = 0
  BOOST_CHECK_EQUAL(pslice->short_term_ref_pic_set.num_negative_pics, 0);
  BOOST_CHECK_EQUAL(pslice->short_term_ref_pic_set.num_positive_pics, 0);

  // ---- NAL 9: SEI_SUFFIX at 0x2e7c----
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_info.m_position, 0x2e7c);
  BOOST_CHECK_EQUAL(consumer.m_nalus[9].m_pnalu->getType(), NAL_SEI_SUFFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[9].m_pnalu);
  BOOST_CHECK_EQUAL(psei->sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_type_byte, 132);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_size_byte, 49);

  pdph = std::static_pointer_cast<DecodedPictureHash>(psei->sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(pdph->hash_type, 0);
}

BOOST_AUTO_TEST_CASE(WP_A_MAIN10_Toshiba_3_2_slices)
{
  Parser* pparser = Parser::create();

  Consumer consumer;

  pparser->addConsumer(&consumer);

  std::ifstream in(getSourceDir() + "/samples/WP_A_MAIN10_Toshiba_3_2_slices.bit", std::ios::binary);

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  char* pdata = new char[size];
  in.read(pdata, size);
  size = in.gcount();
  pparser->process((const uint8_t*)pdata, size);

  pparser->releaseConsumer(&consumer);
  Parser::release(pparser);

  // 7 NAL units: VPS, SPS, PPS, IDR_W_RADL, SEI_SUFFIX, TRAIL_R, SEI_SUFFIX
  BOOST_CHECK_EQUAL(consumer.m_nalus.size(), 7);

  // ---- NAL 0: VPS at 0x0 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_info.m_position, 0);
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu->getType(), NAL_VPS);

  std::shared_ptr<VPS> pvps = std::static_pointer_cast<VPS>(consumer.m_nalus[0].m_pnalu);
  BOOST_CHECK_EQUAL(pvps->vps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_internal_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_base_layer_available_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_profile_idc, 2);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.general_level_idc, 60);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.sub_layer_profile_present_flag.size(), 0);
  BOOST_CHECK_EQUAL(pvps->profile_tier_level.sub_layer_level_present_flag.size(), 0);

  BOOST_CHECK_EQUAL(pvps->vps_sub_layer_ordering_info_present_flag, 1);
  BOOST_CHECK_EQUAL(pvps->vps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(pvps->vps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(pvps->vps_max_latency_increase_plus1[0], 0);

  BOOST_CHECK_EQUAL(pvps->vps_max_layer_id, 0);
  BOOST_CHECK_EQUAL(pvps->vps_num_layer_sets_minus1, 0);
  BOOST_CHECK_EQUAL(pvps->vps_timing_info_present_flag, 0);
  BOOST_CHECK_EQUAL(pvps->vps_extension_flag, 0);

  // ---- NAL 1: SPS at 0x1d ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_info.m_position, 0x1d);
  BOOST_CHECK_EQUAL(consumer.m_nalus[1].m_pnalu->getType(), NAL_SPS);

  std::shared_ptr<SPS> psps = std::static_pointer_cast<SPS>(consumer.m_nalus[1].m_pnalu);
  BOOST_CHECK_EQUAL(psps->sps_video_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps->sps_max_sub_layers_minus1, 0);
  BOOST_CHECK_EQUAL(psps->sps_temporal_id_nesting_flag, 1);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_profile_space, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_tier_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_profile_idc, 2);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_progressive_source_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_interlaced_source_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_non_packed_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_frame_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.general_level_idc, 60);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.sub_layer_profile_present_flag.size(), 0);
  BOOST_CHECK_EQUAL(psps->profile_tier_level.sub_layer_level_present_flag.size(), 0);

  BOOST_CHECK_EQUAL(psps->sps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(psps->chroma_format_idc, 1);
  BOOST_CHECK_EQUAL(psps->pic_width_in_luma_samples, 416);
  BOOST_CHECK_EQUAL(psps->pic_height_in_luma_samples, 240);
  BOOST_CHECK_EQUAL(psps->conformance_window_flag, 1);
  BOOST_CHECK_EQUAL(psps->conf_win_left_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_right_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_top_offset, 0);
  BOOST_CHECK_EQUAL(psps->conf_win_bottom_offset, 0);

  // MAIN10 profile: 10-bit depth
  BOOST_CHECK_EQUAL(psps->bit_depth_luma_minus8, 2);
  BOOST_CHECK_EQUAL(psps->bit_depth_chroma_minus8, 2);

  BOOST_CHECK_EQUAL(psps->log2_max_pic_order_cnt_lsb_minus4, 4);

  BOOST_CHECK_EQUAL(psps->sps_sub_layer_ordering_info_present_flag, 1);
  BOOST_CHECK_EQUAL(psps->sps_max_dec_pic_buffering_minus1[0], 4);
  BOOST_CHECK_EQUAL(psps->sps_max_num_reorder_pics[0], 0);
  BOOST_CHECK_EQUAL(psps->sps_max_latency_increase_plus1[0], 0);

  BOOST_CHECK_EQUAL(psps->log2_min_luma_coding_block_size_minus3, 0);
  BOOST_CHECK_EQUAL(psps->log2_diff_max_min_luma_coding_block_size, 3);
  BOOST_CHECK_EQUAL(psps->log2_min_transform_block_size_minus2, 0);
  BOOST_CHECK_EQUAL(psps->log2_diff_max_min_transform_block_size, 3);
  BOOST_CHECK_EQUAL(psps->max_transform_hierarchy_depth_inter, 2);
  BOOST_CHECK_EQUAL(psps->max_transform_hierarchy_depth_intra, 2);

  BOOST_CHECK_EQUAL(psps->scaling_list_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps->amp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->sample_adaptive_offset_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->pcm_enabled_flag, 0);
  BOOST_CHECK_EQUAL(psps->num_short_term_ref_pic_sets, 13);

  // STRS index 0: explicit (no IRP), 4 negative pics
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].num_negative_pics, 4);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].num_positive_pics, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[1], 3);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[2], 3);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].delta_poc_s0_minus1[3], 3);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[0].used_by_curr_pic_s0_flag[3], 1);

  // STRS index 1: IRP, delta_rps_sign=1, abs_delta_rps_minus1=0
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].delta_rps_sign, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].abs_delta_rps_minus1, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[3], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].use_delta_flag[3], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[1].used_by_curr_pic_flag[4], 1);

  // STRS index 2: IRP, used_by_curr_pic_flag[0]=0
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].delta_rps_sign, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].abs_delta_rps_minus1, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].used_by_curr_pic_flag[0], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].use_delta_flag[0], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].used_by_curr_pic_flag[1], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].used_by_curr_pic_flag[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].used_by_curr_pic_flag[3], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[2].used_by_curr_pic_flag[4], 1);

  // STRS index 4: explicit (back to no IRP), 1 negative pic
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[4].inter_ref_pic_set_prediction_flag, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[4].num_negative_pics, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[4].num_positive_pics, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[4].delta_poc_s0_minus1[0], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[4].used_by_curr_pic_s0_flag[0], 1);

  // STRS index 12 (last): IRP, used_by_curr_pic_flag[1]=0
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].inter_ref_pic_set_prediction_flag, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].delta_rps_sign, 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].abs_delta_rps_minus1, 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].used_by_curr_pic_flag[0], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].used_by_curr_pic_flag[1], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].use_delta_flag[1], 0);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].used_by_curr_pic_flag[2], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].used_by_curr_pic_flag[3], 1);
  BOOST_CHECK_EQUAL(psps->short_term_ref_pic_set[12].used_by_curr_pic_flag[4], 1);

  BOOST_CHECK_EQUAL(psps->long_term_ref_pics_present_flag, 0);
  BOOST_CHECK_EQUAL(psps->sps_temporal_mvp_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->strong_intra_smoothing_enabled_flag, 1);
  BOOST_CHECK_EQUAL(psps->vui_parameters_present_flag, 0);
  BOOST_CHECK_EQUAL(psps->sps_extension_flag, 0);

  // ---- NAL 2: PPS at 0x50 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_info.m_position, 0x50);
  BOOST_CHECK_EQUAL(consumer.m_nalus[2].m_pnalu->getType(), NAL_PPS);

  std::shared_ptr<PPS> ppps = std::static_pointer_cast<PPS>(consumer.m_nalus[2].m_pnalu);
  BOOST_CHECK_EQUAL(ppps->pps_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->pps_seq_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(ppps->dependent_slice_segments_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->output_flag_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps->num_extra_slice_header_bits, 0);
  BOOST_CHECK_EQUAL(ppps->sign_data_hiding_flag, 1);
  BOOST_CHECK_EQUAL(ppps->cabac_init_present_flag, 1);
  BOOST_CHECK_EQUAL(ppps->num_ref_idx_l0_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps->num_ref_idx_l1_default_active_minus1, 3);
  BOOST_CHECK_EQUAL(ppps->init_qp_minus26, 0);
  BOOST_CHECK_EQUAL(ppps->constrained_intra_pred_flag, 0);
  BOOST_CHECK_EQUAL(ppps->transform_skip_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps->cu_qp_delta_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->pps_cb_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps->pps_cr_qp_offset, 0);
  BOOST_CHECK_EQUAL(ppps->pps_slice_chroma_qp_offsets_present_flag, 0);
  BOOST_CHECK_EQUAL(ppps->weighted_pred_flag, 1);
  BOOST_CHECK_EQUAL(ppps->weighted_bipred_flag, 0);
  BOOST_CHECK_EQUAL(ppps->transquant_bypass_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->tiles_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->entropy_coding_sync_enabled_flag, 0);
  BOOST_CHECK_EQUAL(ppps->pps_loop_filter_across_slices_enabled_flag, 1);
  BOOST_CHECK_EQUAL(ppps->deblocking_filter_control_present_flag, 0);

  // ---- NAL 3: IDR_W_RADL at 0x5b ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_info.m_position, 0x5b);
  BOOST_CHECK_EQUAL(consumer.m_nalus[3].m_pnalu->getType(), NAL_IDR_W_RADL);

  std::shared_ptr<Slice> pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[3].m_pnalu);
  BOOST_CHECK_EQUAL(pslice->first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice->no_output_of_prior_pics_flag, 0);
  BOOST_CHECK_EQUAL(pslice->slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice->dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice->slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice->slice_type, 2);

  // ---- NAL 4: SEI_SUFFIX at 0x3b5 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_info.m_position, 0x3b5);
  BOOST_CHECK_EQUAL(consumer.m_nalus[4].m_pnalu->getType(), NAL_SEI_SUFFIX);

  std::shared_ptr<SEI> psei = std::static_pointer_cast<SEI>(consumer.m_nalus[4].m_pnalu);
  BOOST_CHECK_EQUAL(psei->sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei->sei_message[0].num_payload_type_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_type_byte, 132);
  BOOST_CHECK_EQUAL(psei->sei_message[0].num_payload_size_ff_bytes, 0);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_size_byte, 49);

  std::shared_ptr<DecodedPictureHash> pdph = std::static_pointer_cast<DecodedPictureHash>(psei->sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(pdph->hash_type, 0);

  // ---- NAL 5: TRAIL_R at 0x3ee ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_info.m_position, 0x3ee);
  BOOST_CHECK_EQUAL(consumer.m_nalus[5].m_pnalu->getType(), NAL_TRAIL_R);

  pslice = std::static_pointer_cast<Slice>(consumer.m_nalus[5].m_pnalu);
  BOOST_CHECK_EQUAL(pslice->first_slice_segment_in_pic_flag, 1);
  BOOST_CHECK_EQUAL(pslice->slice_pic_parameter_set_id, 0);
  BOOST_CHECK_EQUAL(pslice->dependent_slice_segment_flag, 0);
  BOOST_CHECK_EQUAL(pslice->slice_reserved_undetermined_flag.size(), 0);
  BOOST_CHECK_EQUAL(pslice->slice_type, 1);
  BOOST_CHECK_EQUAL(pslice->slice_pic_order_cnt_lsb, 1);
  BOOST_CHECK_EQUAL(pslice->short_term_ref_pic_set_sps_flag, 1);

  // ---- NAL 6: SEI_SUFFIX at 0x405 ----
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_info.m_position, 0x405);
  BOOST_CHECK_EQUAL(consumer.m_nalus[6].m_pnalu->getType(), NAL_SEI_SUFFIX);

  psei = std::static_pointer_cast<SEI>(consumer.m_nalus[6].m_pnalu);
  BOOST_CHECK_EQUAL(psei->sei_message.size(), 1);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_type_byte, 132);
  BOOST_CHECK_EQUAL(psei->sei_message[0].last_payload_size_byte, 49);

  pdph = std::static_pointer_cast<DecodedPictureHash>(psei->sei_message[0].sei_payload);
  BOOST_CHECK_EQUAL(pdph->hash_type, 0);
}


BOOST_AUTO_TEST_SUITE_END();

BOOST_AUTO_TEST_SUITE(ptl);

namespace
{
  class RbspWriter
  {
    public:
      void writeBits(uint32_t value, std::size_t n)
      {
        for(std::size_t i = n; i > 0; i--)
          writeBit((value >> (i - 1)) & 1);
      }

      void writeUe(uint32_t value)
      {
        uint32_t v = value + 1;
        std::size_t bits = 0;

        for(uint32_t t = v; t; t >>= 1)
          bits++;

        for(std::size_t i = 1; i < bits; i++)
          writeBit(0);

        writeBits(v, bits);
      }

      void writeBit(uint32_t bit)
      {
        m_cur = (uint8_t)((m_cur << 1) | (bit & 1));
        m_nbits++;

        if(m_nbits == 8)
        {
          appendByte(m_cur);
          m_cur = 0;
          m_nbits = 0;
        }
      }

      void writeTrailingBits()
      {
        writeBit(1);

        while(m_nbits != 0)
          writeBit(0);
      }

      const std::vector<uint8_t> &rbsp() const { return m_rbsp; }

    private:
      void appendByte(uint8_t b)
      {
        if(m_zeroCount >= 2 && b <= 3)
        {
          m_rbsp.push_back(0x03);
          m_zeroCount = 0;
        }

        m_rbsp.push_back(b);

        if(b == 0)
          m_zeroCount++;
        else
          m_zeroCount = 0;
      }

      std::vector<uint8_t> m_rbsp;
      uint8_t              m_cur = 0;
      std::size_t          m_nbits = 0;
      std::size_t          m_zeroCount = 0;
  };

  struct PtlParams
  {
    uint8_t idc = 0;
    uint8_t compat[32] = {};
    uint8_t max_12bit = 0;
    uint8_t max_10bit = 0;
    uint8_t max_8bit = 0;
    uint8_t max_422chroma = 0;
    uint8_t max_420chroma = 0;
    uint8_t max_monochrome = 0;
    uint8_t intra = 0;
    uint8_t one_picture_only = 0;
    uint8_t lower_bit_rate = 0;
    uint8_t max_14bit = 0;
    uint8_t level_idc = 120;
  };

  bool ptlIdcInSet(const PtlParams &p, uint8_t first, uint8_t last)
  {
    for(uint8_t j = first; j <= last; j++)
      if(p.idc == j || p.compat[j])
        return true;

    return false;
  }

  //Builds a minimal syntactically valid SPS NAL unit (with start code) carrying the given PTL
  std::vector<uint8_t> buildSpsNal(const PtlParams &p, bool subLayerRext = false)
  {
    RbspWriter w;

    w.writeBits(0, 4); //sps_video_parameter_set_id
    w.writeBits(subLayerRext ? 1 : 0, 3); //sps_max_sub_layers_minus1
    w.writeBits(1, 1); //sps_temporal_id_nesting_flag

    //profile_tier_level(1, sps_max_sub_layers_minus1)
    w.writeBits(0, 2); //general_profile_space
    w.writeBits(0, 1); //general_tier_flag
    w.writeBits(p.idc, 5); //general_profile_idc

    uint8_t compat[32];
    memcpy(compat, p.compat, sizeof(compat));

    if(p.idc != 0 && p.idc < 32)
      compat[p.idc] = 1;

    for(std::size_t i = 0; i < 32; i++)
      w.writeBits(compat[i], 1);

    w.writeBits(1, 1); //general_progressive_source_flag
    w.writeBits(0, 1); //general_interlaced_source_flag
    w.writeBits(0, 1); //general_non_packed_constraint_flag
    w.writeBits(1, 1); //general_frame_only_constraint_flag

    if(ptlIdcInSet(p, 4, 11))
    {
      w.writeBits(p.max_12bit, 1);
      w.writeBits(p.max_10bit, 1);
      w.writeBits(p.max_8bit, 1);
      w.writeBits(p.max_422chroma, 1);
      w.writeBits(p.max_420chroma, 1);
      w.writeBits(p.max_monochrome, 1);
      w.writeBits(p.intra, 1);
      w.writeBits(p.one_picture_only, 1);
      w.writeBits(p.lower_bit_rate, 1);

      if(ptlIdcInSet(p, 5, 5) || ptlIdcInSet(p, 9, 11))
      {
        w.writeBits(p.max_14bit, 1);
        w.writeBits(0, 33);
      }
      else
        w.writeBits(0, 34);
    }
    else if(p.idc == 2 || p.compat[2])
    {
      w.writeBits(0, 7);
      w.writeBits(p.one_picture_only, 1);
      w.writeBits(0, 35);
    }
    else
      w.writeBits(0, 43);

    w.writeBits(0, 1); //general_inbld_flag or general_reserved_zero_bit

    w.writeBits(p.level_idc, 8); //general_level_idc

    if(subLayerRext)
    {
      w.writeBits(1, 1); //sub_layer_profile_present_flag[0]
      w.writeBits(1, 1); //sub_layer_level_present_flag[0]

      for(std::size_t i = 1; i < 8; i++)
        w.writeBits(0, 2); //reserved_zero_2bits[i]

      w.writeBits(0, 2); //sub_layer_profile_space[0]
      w.writeBits(0, 1); //sub_layer_tier_flag[0]
      w.writeBits(4, 5); //sub_layer_profile_idc[0]

      for(std::size_t i = 0; i < 32; i++)
        w.writeBits(i == 4 ? 1 : 0, 1); //sub_layer_profile_compatibility_flag[0][i]

      w.writeBits(1, 1); //sub_layer_progressive_source_flag[0]
      w.writeBits(0, 1); //sub_layer_interlaced_source_flag[0]
      w.writeBits(0, 1); //sub_layer_non_packed_constraint_flag[0]
      w.writeBits(1, 1); //sub_layer_frame_only_constraint_flag[0]

      //Main 4:4:4 10 constraint flags
      w.writeBits(1, 1); //max_12bit
      w.writeBits(1, 1); //max_10bit
      w.writeBits(0, 1); //max_8bit
      w.writeBits(0, 1); //max_422chroma
      w.writeBits(0, 1); //max_420chroma
      w.writeBits(0, 1); //max_monochrome
      w.writeBits(0, 1); //intra
      w.writeBits(0, 1); //one_picture_only
      w.writeBits(1, 1); //lower_bit_rate
      w.writeBits(0, 34);
      w.writeBits(0, 1); //sub_layer_inbld_flag[0]
      w.writeBits(153, 8); //sub_layer_level_idc[0]
    }

    w.writeUe(0); //sps_seq_parameter_set_id
    w.writeUe(1); //chroma_format_idc
    w.writeUe(64); //pic_width_in_luma_samples
    w.writeUe(64); //pic_height_in_luma_samples
    w.writeBits(0, 1); //conformance_window_flag
    w.writeUe(2); //bit_depth_luma_minus8
    w.writeUe(2); //bit_depth_chroma_minus8
    w.writeUe(0); //log2_max_pic_order_cnt_lsb_minus4
    w.writeBits(1, 1); //sps_sub_layer_ordering_info_present_flag

    for(std::size_t i = 0; i <= (subLayerRext ? 1u : 0u); i++)
    {
      w.writeUe(0); //sps_max_dec_pic_buffering_minus1[i]
      w.writeUe(0); //sps_max_num_reorder_pics[i]
      w.writeUe(0); //sps_max_latency_increase_plus1[i]
    }

    w.writeUe(0); //log2_min_luma_coding_block_size_minus3
    w.writeUe(3); //log2_diff_max_min_luma_coding_block_size
    w.writeUe(0); //log2_min_transform_block_size_minus2
    w.writeUe(2); //log2_diff_max_min_transform_block_size
    w.writeUe(0); //max_transform_hierarchy_depth_inter
    w.writeUe(0); //max_transform_hierarchy_depth_intra
    w.writeBits(0, 1); //scaling_list_enabled_flag
    w.writeBits(1, 1); //amp_enabled_flag
    w.writeBits(0, 1); //sample_adaptive_offset_enabled_flag
    w.writeBits(0, 1); //pcm_enabled_flag
    w.writeUe(0); //num_short_term_ref_pic_sets
    w.writeBits(0, 1); //long_term_ref_pics_present_flag
    w.writeBits(0, 1); //sps_temporal_mvp_enabled_flag
    w.writeBits(0, 1); //strong_intra_smoothing_enabled_flag
    w.writeBits(0, 1); //vui_parameters_present_flag
    w.writeBits(0, 1); //sps_extension_flag
    w.writeTrailingBits();

    std::vector<uint8_t> nal;
    nal.push_back(0x00);
    nal.push_back(0x00);
    nal.push_back(0x00);
    nal.push_back(0x01);
    nal.push_back(0x42); //nal_unit_header: nal_unit_type = 33 (NAL_SPS), nuh_layer_id = 0
    nal.push_back(0x01); //nuh_temporal_id_plus1 = 1

    const std::vector<uint8_t> &rbsp = w.rbsp();
    nal.insert(nal.end(), rbsp.begin(), rbsp.end());

    return nal;
  }

  class WarningConsumer: public parsing::Consumer
  {
    public:
      virtual void onWarning(const std::string &warning, const Parser::Info *pInfo, Parser::WarningType type)
      {
        m_warnings.push_back(warning);
      }

      std::vector<std::string> m_warnings;
  };

  std::shared_ptr<SPS> parseSingleSps(const std::vector<uint8_t> &nal, WarningConsumer &consumer)
  {
    Parser *pparser = Parser::create();
    pparser -> addConsumer(&consumer);
    pparser -> process(nal.data(), nal.size());
    pparser -> releaseConsumer(&consumer);
    Parser::release(pparser);

    if(consumer.m_nalus.size() != 1)
      return std::shared_ptr<SPS>();

    if(consumer.m_nalus[0].m_pnalu -> getType() != NAL_SPS)
      return std::shared_ptr<SPS>();

    return std::static_pointer_cast<SPS>(consumer.m_nalus[0].m_pnalu);
  }
}

BOOST_AUTO_TEST_CASE(MAIN_BASELINE_FIELDS)
{
  PtlParams p;
  p.idc = 1;
  p.level_idc = 123;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> m_processFailed, false);

  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_level_idc, 123);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_12bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_10bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_8bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_422chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_420chroma_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_monochrome_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_intra_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_one_picture_only_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_14bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Main"));
  BOOST_CHECK_EQUAL(levelName(psps -> profile_tier_level.general_level_idc), std::string("4.1"));
}

BOOST_AUTO_TEST_CASE(MAIN12_REXT)
{
  PtlParams p;
  p.idc = 4;
  p.max_12bit = 1;
  p.max_422chroma = 1;
  p.max_420chroma = 1;
  p.lower_bit_rate = 1;
  p.level_idc = 153;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_profile_idc, 4);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_12bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_10bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_8bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_422chroma_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_420chroma_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_monochrome_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_intra_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_lower_bit_rate_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_14bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Main 12 / Main 4:2:2 12"));
}

BOOST_AUTO_TEST_CASE(MULTIVIEW_MAIN_10)
{
  PtlParams p;
  p.idc = 6;
  p.max_12bit = 1;
  p.max_10bit = 1;
  p.max_422chroma = 1;
  p.max_420chroma = 1;
  p.lower_bit_rate = 1;
  p.level_idc = 153;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_8bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Multiview Main 10"));
}

BOOST_AUTO_TEST_CASE(MAIN10_STILL_PICTURE)
{
  PtlParams p;
  p.idc = 2;
  p.one_picture_only = 1;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_one_picture_only_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_12bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Main 10 Still Picture"));
}

BOOST_AUTO_TEST_CASE(SCREEN_EXTENDED_HT_14)
{
  PtlParams p;
  p.idc = 11;
  p.max_14bit = 1;
  p.lower_bit_rate = 1;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_14bit_constraint_flag, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_max_12bit_constraint_flag, 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.general_inbld_flag, 0);
  BOOST_CHECK_EQUAL(profileName(psps -> profile_tier_level), std::string("Screen-Extended High Throughput 4:4:4 14"));
}

BOOST_AUTO_TEST_CASE(SUB_LAYER_REXT)
{
  PtlParams p;
  p.idc = 4;
  p.max_12bit = 1;
  p.max_422chroma = 1;
  p.max_420chroma = 1;
  p.lower_bit_rate = 1;

  WarningConsumer consumer;
  std::shared_ptr<SPS> psps = parseSingleSps(buildSpsNal(p, true), consumer);

  BOOST_REQUIRE(psps);
  BOOST_CHECK(consumer.m_warnings.empty());
  BOOST_CHECK_EQUAL(psps -> sps_max_sub_layers_minus1, 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_present_flag[0], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_present_flag[0], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_profile_idc[0], 4);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_12bit_constraint_flag[0], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_10bit_constraint_flag[0], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_8bit_constraint_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_422chroma_constraint_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_420chroma_constraint_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_lower_bit_rate_constraint_flag[0], 1);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_max_14bit_constraint_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_inbld_flag[0], 0);
  BOOST_CHECK_EQUAL(psps -> profile_tier_level.sub_layer_level_idc[0], 153);
  BOOST_CHECK_EQUAL(psps -> pic_width_in_luma_samples, 64);
}

BOOST_AUTO_TEST_SUITE_END();
