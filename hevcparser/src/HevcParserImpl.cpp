#include "HevcParserImpl.h"
#include "HevcUtils.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include <sstream>

#include <assert.h>

using namespace HEVC;

#define SLICE_B 0
#define SLICE_P 1
#define SLICE_I 2

void HevcParserImpl::addConsumer(Consumer *pconsumer)
{
  m_consumers.push_back(pconsumer);
}


void HevcParserImpl::releaseConsumer(Consumer *pconsumer)
{
  m_consumers.remove(pconsumer);
}


void HevcParserImpl::onWarning(const std::string &warning, const Info *pInfo, WarningType type)
{
  std::list<Consumer *>::const_iterator itr = m_consumers.begin();
  for(; itr != m_consumers.end(); itr++)
    (*itr) -> onWarning(warning, pInfo, type);
}


std::size_t HevcParserImpl::process(const uint8_t *pdata, std::size_t size, std::size_t offset)
{
  std::size_t parsed = 0;
  bool parseFailed = false;
  for(std::size_t pos = 0; pos + 3 < size;)
  {
    std::size_t startOffset = 3;
    bool naluFinded = pdata[pos] == 0 && pdata[pos+1] == 0 && pdata[pos+2] == 1;

    if(!naluFinded)
    {
      if(size - pos >= 4 &&pdata[pos] == 0 && pdata[pos+1] == 0 && pdata[pos+2] == 0 && pdata[pos+3] == 1)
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
        break;
      }
      catch (std::bad_alloc &err)
      {
      }

      parsed = pos;
      pos += 3;
    }
    else
      pos++;
  }

  if(!parseFailed)
  {
    parsed = size;

    for(std::size_t i=0; i<3 && i<size; i++)
    {
      if(pdata[size - i - 1] == 0)
        parsed--;
      else
        break;
    }
  }

  return parsed;
}


void HevcParserImpl::processNALUnit(const uint8_t *pdata, std::size_t size, const Parser::Info &info)
{
  BitstreamReader bs(pdata, size);

  NALHeader header;
  processNALUnitHeader(bs, &header);

  std::shared_ptr<NALUnit> pnalU;

  switch(header.type)
  {
    case NAL_VPS:
    {
      std::shared_ptr<VPS> pvps(new VPS);
      pvps -> m_nalHeader = header;
      processVPS(pvps, bs, info);
      pnalU = pvps;
      m_vpsMap[pvps -> vps_video_parameter_set_id] = pvps;
      break;
    }

    case NAL_SPS:
    {
      std::shared_ptr<SPS> psps(new SPS);
      psps -> m_nalHeader = header;
      processSPS(psps, bs, info);
      pnalU = psps;
      m_spsMap[psps -> sps_seq_parameter_set_id] = psps;
      break;
    }

    case NAL_PPS:
    {

      std::shared_ptr<PPS> ppps(new PPS);
      ppps -> m_nalHeader = header;
      processPPS(ppps, bs, info);
      pnalU = ppps;
      m_ppsMap[ppps -> pps_pic_parameter_set_id] = ppps;
      break;
    }

    case NAL_TRAIL_R:
    case NAL_TRAIL_N:
    case NAL_TSA_N:
    case NAL_TSA_R:
    case NAL_STSA_N:
    case NAL_STSA_R:
    case NAL_BLA_W_LP:
    case NAL_BLA_W_RADL:
    case NAL_BLA_N_LP:
    case NAL_IDR_W_RADL:
    case NAL_IDR_N_LP:
    case NAL_CRA_NUT:
    case NAL_RADL_N:
    case NAL_RADL_R:
    case NAL_RASL_N:
    case NAL_RASL_R:
    {
      std::shared_ptr<Slice> pslice(new Slice(header));
      processSlice(pslice, bs, info);
      pnalU = pslice;
      m_lastSlice = pslice;
      break;
    }

    case NAL_AUD:
    {
      std::shared_ptr<AUD> paud(new AUD);
      processAUD(paud, bs, info);
      pnalU = paud;
      break;
    }

    case NAL_SEI_SUFFIX:
    case NAL_SEI_PREFIX:
    {
      std::shared_ptr<SEI> psei(new SEI(header));
      processSEI(psei, bs, info);
      pnalU = psei;
      break;
    }

    default:
      pnalU = std::shared_ptr<NALUnit>(new NALUnit(header));
  };

  std::list<Consumer *>::const_iterator itr = m_consumers.begin();

  for(; itr != m_consumers.end(); itr++)
    (*itr) -> onNALUnit(pnalU, &info);
}


void HevcParserImpl::processNALUnitHeader(BitstreamReader &bs, NALHeader *header)
{
  //forbidden_zero_bit
  bs.getBit();

  header->type = (NALUnitType)bs.getBits(6);

  //nuh_layer_id
  header->layer_id = bs.getBits(6);

  //nuh_temporal_id_plus1
  header->temporal_id_plus1 = bs.getBits(3);
}



void HevcParserImpl::processSlice(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info)
{
  processSliceHeader(pslice, bs, info);
  processSliceData(pslice, bs, info);
}


void HevcParserImpl::processSliceHeader(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info)
{
  pslice -> first_slice_segment_in_pic_flag = bs.getBits(1);

  if(pslice -> m_nalHeader.type >= NAL_BLA_W_LP && pslice -> m_nalHeader.type <= NAL_IRAP_VCL23)
    pslice -> no_output_of_prior_pics_flag = bs.getBits(1);

  pslice -> slice_pic_parameter_set_id = bs.getGolombU();

  std::shared_ptr<PPS> ppps = m_ppsMap[pslice -> slice_pic_parameter_set_id];
  if(!ppps)
  {
    std::stringstream ss;
    ss << "Slice: slice_pic_parameter_set_id = "
      << (int) pslice -> slice_pic_parameter_set_id
      << ", but PPS with this id not exists";

    onWarning(ss.str(), &info, Parser::REFERENCE_STRUCT_NOT_PRESENT);

    pslice -> m_processFailed = true;

    return;
  }

  int32_t spsId = ppps -> pps_seq_parameter_set_id;

  if(m_spsMap.find(spsId) == m_spsMap.end())
  {
    std::stringstream ss;
    ss << "Slice: pps_seq_parameter_set_id = "
      << (int) ppps -> pps_seq_parameter_set_id
      << ", but SPS with this id not exists";

    onWarning(ss.str(), &info, Parser::REFERENCE_STRUCT_NOT_PRESENT);

    pslice -> m_processFailed = true;

    return;
  }

  pslice -> dependent_slice_segment_flag = 0;
  if(!pslice -> first_slice_segment_in_pic_flag)
  {
    if(ppps -> dependent_slice_segments_enabled_flag)
      pslice -> dependent_slice_segment_flag = bs.getBits(1);
    else
      pslice -> dependent_slice_segment_flag = 0;

    //F.7.3.2.2.1: a multilayer extension SPS carries no picture geometry, it comes from the VPS rep_format
    uint32_t picWidthSlice = m_spsMap[spsId] -> pic_width_in_luma_samples;
    uint32_t picHeightSlice = m_spsMap[spsId] -> pic_height_in_luma_samples;

    if(m_spsMap[spsId] -> multi_layer_ext_sps_flag)
    {
      bool resolved = false;
      auto itVps = m_vpsMap.find(m_spsMap[spsId] -> sps_video_parameter_set_id);

      if(itVps != m_vpsMap.end() && itVps -> second -> vps_extension_parsed)
      {
        std::shared_ptr<VPS> pvps = itVps -> second;
        uint8_t lIdx = 0;
        for(std::size_t l = 0; l < pvps -> layer_id_in_nuh.size(); l++)
          if(pvps -> layer_id_in_nuh[l] == pslice -> m_nalHeader.layer_id)
            lIdx = (uint8_t) l;

        uint32_t repIdx;
        if(pvps -> rep_format_idx_present_flag && lIdx < pvps -> vps_rep_format_idx.size())
          repIdx = pvps -> vps_rep_format_idx[lIdx];
        else
          repIdx = lIdx < pvps -> vps_num_rep_formats_minus1 ? lIdx : pvps -> vps_num_rep_formats_minus1;

        if(repIdx < pvps -> rep_formats.size())
        {
          picWidthSlice = pvps -> rep_formats[repIdx].pic_width_vps_in_luma_samples;
          picHeightSlice = pvps -> rep_formats[repIdx].pic_height_vps_in_luma_samples;
          resolved = picWidthSlice > 0 && picHeightSlice > 0;
        }
      }

      if(!resolved)
      {
        onWarning("Slice: slice_segment_address cannot be derived for a multilayer extension SPS (no VPS rep_format)", &info, Parser::OUT_OF_RANGE);

        pslice->m_processFailed = true;

        return;
      }
    }

    int32_t CtbLog2SizeY = m_spsMap[spsId] -> log2_min_luma_coding_block_size_minus3 + 3 + m_spsMap[spsId] -> log2_diff_max_min_luma_coding_block_size;
    uint32_t CtbSizeY = 1 << CtbLog2SizeY;
    uint32_t PicWidthInCtbsY = picWidthSlice / CtbSizeY;
    if(picWidthSlice % CtbSizeY)
      PicWidthInCtbsY++;

    uint32_t PicHeightInCtbsY = picHeightSlice / CtbSizeY;
    if(picHeightSlice % CtbSizeY)
      PicHeightInCtbsY++;

    int32_t sliceAddrLength = HEVC::log2(PicHeightInCtbsY * PicWidthInCtbsY);
    if((1 << sliceAddrLength) < PicHeightInCtbsY * PicWidthInCtbsY)
      sliceAddrLength++;

     pslice -> slice_segment_address = bs.getBits(sliceAddrLength);
  }

  if(!pslice -> dependent_slice_segment_flag)
  {
    uint32_t num_extra_slice_header_bits = ppps -> num_extra_slice_header_bits;
    pslice -> slice_reserved_undetermined_flag.resize(num_extra_slice_header_bits, 0);
    for(std::size_t i=0; i<num_extra_slice_header_bits; i++)
      pslice -> slice_reserved_undetermined_flag[i] = bs.getBits(1);

    pslice -> slice_type = bs.getGolombU();

    if(ppps -> output_flag_present_flag)
      pslice -> pic_output_flag = bs.getBits(1);

    //F.7.3.6.1: nuh_layer_id > 0 fields depend on the VPS extension (poc_lsb_not_present_flag,
    //default_ref_layers_active_flag, NumDirectRefLayers, max_one_active_ref_layer_flag)
    bool interLayerSlice = pslice -> m_nalHeader.layer_id > 0;
    uint8_t layerIdx = 0;
    std::shared_ptr<VPS> pvpsExt;

    if(interLayerSlice)
    {
      auto itVpsExt = m_vpsMap.find(m_spsMap[spsId] -> sps_video_parameter_set_id);

      if(itVpsExt == m_vpsMap.end() || !itVpsExt -> second -> vps_extension_parsed)
      {
        onWarning("Slice: VPS extension is not parsed, inter-layer slice header fields cannot be derived for nuh_layer_id > 0", &info, Parser::REFERENCE_STRUCT_NOT_PRESENT);

        pslice -> m_processFailed = true;

        return;
      }

      pvpsExt = itVpsExt -> second;

      for(std::size_t l = 0; l < pvpsExt -> layer_id_in_nuh.size(); l++)
        if(pvpsExt -> layer_id_in_nuh[l] == pslice -> m_nalHeader.layer_id)
          layerIdx = (uint8_t) l;
    }

    if(m_spsMap[spsId] -> separate_colour_plane_flag)
      pslice -> colour_plane_id = bs.getBits(2);

    bool IdrPicFlag = pslice -> m_nalHeader.type == NAL_IDR_W_RADL || pslice -> m_nalHeader.type == NAL_IDR_N_LP;

    bool readPocLsb = !IdrPicFlag || (interLayerSlice && layerIdx < pvpsExt -> poc_lsb_not_present_flag.size() &&
                                      !pvpsExt -> poc_lsb_not_present_flag[layerIdx]);

    if(readPocLsb)
    {
      if(m_spsMap[spsId] -> log2_max_pic_order_cnt_lsb_minus4 + 4 >= 32)
      {
        onWarning("Slice: slice_pic_order_cnt_lsb size more then 32 bits", &info, Parser::OUT_OF_RANGE);

        pslice -> m_processFailed = true;

        return;
      }

      pslice -> slice_pic_order_cnt_lsb = bs.getBits(m_spsMap[spsId] -> log2_max_pic_order_cnt_lsb_minus4 + 4);
    }

    if(!IdrPicFlag)
    {
      pslice -> short_term_ref_pic_set_sps_flag = bs.getBits(1);

      if(!pslice -> short_term_ref_pic_set_sps_flag)
      {
        pslice -> short_term_ref_pic_set = processShortTermRefPicSet(m_spsMap[spsId] -> num_short_term_ref_pic_sets, m_spsMap[spsId] -> num_short_term_ref_pic_sets, m_spsMap[spsId] -> short_term_ref_pic_set, m_spsMap[spsId], bs, info);
      }
      else if(m_spsMap[spsId] -> num_short_term_ref_pic_sets > 1)
      {
        std::size_t numBits = HEVC::log2(m_spsMap[spsId] -> num_short_term_ref_pic_sets);
        if(1 << numBits < m_spsMap[spsId] -> num_short_term_ref_pic_sets)
          numBits++;

        if(numBits > 0)
          pslice -> short_term_ref_pic_set_idx = bs.getBits(numBits);
        else
          pslice -> short_term_ref_pic_set_idx = 0;
      }

      if(m_spsMap[spsId] -> long_term_ref_pics_present_flag)
      {
        pslice -> num_long_term_sps = 0;
        if(m_spsMap[spsId] -> num_long_term_ref_pics_sps > 0)
          pslice -> num_long_term_sps = bs.getGolombU();

        pslice -> num_long_term_pics = bs.getGolombU();

        std::size_t num_long_term = pslice -> num_long_term_sps + pslice -> num_long_term_pics;

        pslice -> lt_idx_sps.resize(num_long_term);
        pslice -> poc_lsb_lt.resize(num_long_term);
        pslice -> used_by_curr_pic_lt_flag.resize(num_long_term);
        pslice -> delta_poc_msb_present_flag.resize(num_long_term);
        pslice -> delta_poc_msb_cycle_lt.resize(num_long_term);

        for(std::size_t i=0; i < num_long_term; i++)
        {
          if(i < pslice -> num_long_term_sps)
          {
            if(m_spsMap[spsId] -> num_long_term_ref_pics_sps > 1)
            {
              int32_t ltIdxSpsLength = HEVC::log2(m_spsMap[spsId] -> num_long_term_ref_pics_sps);
              pslice -> lt_idx_sps[i] = bs.getBits(ltIdxSpsLength);
            }
          }
          else
          {
            pslice -> poc_lsb_lt[i] = bs.getBits(m_spsMap[spsId] -> log2_max_pic_order_cnt_lsb_minus4 + 4);
            pslice -> used_by_curr_pic_lt_flag[i] = bs.getBits(1);
          }

          pslice -> delta_poc_msb_present_flag[i] = bs.getBits(1);
          if(pslice -> delta_poc_msb_present_flag[i])
            pslice -> delta_poc_msb_cycle_lt[i] = bs.getGolombU();

        }
      }

      if(m_spsMap[spsId] -> sps_temporal_mvp_enabled_flag)
        pslice -> slice_temporal_mvp_enabled_flag = bs.getBits(1);
    }

    //F.7.3.6.1: inter-layer prediction signaling for layers with direct reference layers
    if(interLayerSlice && !pvpsExt -> default_ref_layers_active_flag &&
       pslice -> m_nalHeader.layer_id < pvpsExt -> num_direct_ref_layers.size() &&
       pvpsExt -> num_direct_ref_layers[pslice -> m_nalHeader.layer_id] > 0)
    {
      uint32_t numDirect = pvpsExt -> num_direct_ref_layers[pslice -> m_nalHeader.layer_id];
      uint8_t interLayerPredEnabled = bs.getBits(1); //F.7.3.6.1 inter_layer_pred_enabled_flag, not stored yet
      (void) interLayerPredEnabled;

      if(interLayerPredEnabled && numDirect > 1)
      {
        uint32_t idcLen = 0;
        while((1u << idcLen) < numDirect)
          idcLen++;

        uint32_t numActive = 1;
        if(!pvpsExt -> max_one_active_ref_layer_flag)
          numActive = bs.getBits(idcLen) + 1; //num_inter_layer_ref_pics_minus1

        if(numActive != numDirect)
          for(uint32_t l = 0; l < numActive; l++)
            bs.getBits(idcLen); //inter_layer_pred_layer_idc[l]
      }
    }

    if(m_spsMap[spsId] -> sample_adaptive_offset_enabled_flag)
    {
      pslice -> slice_sao_luma_flag = bs.getBits(1);
      pslice -> slice_sao_chroma_flag = bs.getBits(1);
    }

    pslice -> num_ref_idx_l0_active_minus1 = ppps -> num_ref_idx_l0_default_active_minus1;
    pslice -> num_ref_idx_l1_active_minus1 = ppps -> num_ref_idx_l1_default_active_minus1;

    if(pslice -> slice_type == SLICE_B || pslice -> slice_type == SLICE_P)
    {
      pslice -> num_ref_idx_active_override_flag = bs.getBits(1);
      if(pslice -> num_ref_idx_active_override_flag)
      {
        pslice -> num_ref_idx_l0_active_minus1 = bs.getGolombU();

        if(pslice -> slice_type == SLICE_B)
          pslice -> num_ref_idx_l1_active_minus1 = bs.getGolombU();
      }

      if(ppps -> lists_modification_present_flag)
      {
        std::size_t NumPocTotalCurr = calcNumPocTotalCurr(pslice, m_spsMap[spsId]);
        if(NumPocTotalCurr > 1)
          pslice -> ref_pic_lists_modification = processRefPicListModification(bs, pslice);
      }

      if(pslice -> slice_type == SLICE_B)
        pslice -> mvd_l1_zero_flag = bs.getBits(1);

      if(ppps -> cabac_init_present_flag)
        pslice -> cabac_init_flag = bs.getBits(1);

      if(pslice -> slice_temporal_mvp_enabled_flag)
      {
        if(pslice -> slice_type == SLICE_B)
          pslice -> collocated_from_l0_flag = bs.getBits(1);

        if(pslice -> collocated_from_l0_flag && pslice -> num_ref_idx_l0_active_minus1 ||
            !pslice -> collocated_from_l0_flag && pslice -> num_ref_idx_l1_active_minus1)
        {
          pslice -> collocated_ref_idx = bs.getGolombU();
        }
      }

      if(ppps -> weighted_pred_flag && pslice -> slice_type == SLICE_P ||
        ppps -> weighted_bipred_flag && pslice -> slice_type == SLICE_B)
      {
        pslice -> pred_weight_table = processPredWeightTable(bs, pslice);

        if(pslice -> pred_weight_table.luma_log2_weight_denom > 7)
        {
          std::stringstream ss;
          ss << "pred_weight_table.luma_log2_weight_denom = "
            << (int) pslice -> pred_weight_table.luma_log2_weight_denom
            << ", but must be in range (0-7)";

          onWarning(ss.str(), &info, Parser::OUT_OF_RANGE);
        }
      }

      pslice -> five_minus_max_num_merge_cand = bs.getGolombU();
    }
    pslice -> slice_qp_delta = bs.getGolombS();

    if(ppps -> pps_slice_chroma_qp_offsets_present_flag)
    {
      pslice -> slice_cb_qp_offset = bs.getGolombS();
      pslice -> slice_cr_qp_offset = bs.getGolombS();
    }

    if(ppps -> deblocking_filter_override_enabled_flag)
      pslice -> deblocking_filter_override_flag = bs.getBits(1);

    if(pslice -> deblocking_filter_override_flag)
    {
      pslice -> slice_deblocking_filter_disabled_flag = bs.getBits(1);
      if(!pslice -> slice_deblocking_filter_disabled_flag)
      {
        pslice -> slice_beta_offset_div2 = bs.getGolombS();
        pslice -> slice_tc_offset_div2 = bs.getGolombS();
      }
    }
    else
    {
      pslice -> slice_deblocking_filter_disabled_flag = ppps -> pps_deblocking_filter_disabled_flag;
    }

    if(ppps -> pps_loop_filter_across_slices_enabled_flag &&
      (pslice -> slice_sao_luma_flag || pslice -> slice_sao_chroma_flag || !pslice -> slice_deblocking_filter_disabled_flag))
    {
      pslice -> slice_loop_filter_across_slices_enabled_flag = bs.getBits(1);
    }
  }

  if(ppps -> tiles_enabled_flag || ppps -> entropy_coding_sync_enabled_flag)
  {
    pslice -> num_entry_point_offsets = bs.getGolombU();
    if(pslice -> num_entry_point_offsets > 0)
    {
      pslice -> offset_len_minus1 = bs.getGolombU();
      pslice -> entry_point_offset_minus1.resize(pslice -> num_entry_point_offsets);

      if(pslice -> offset_len_minus1 > 31)
      {
        std::stringstream ss;
        ss << "offset_len_minus1 = "
          << (int) pslice -> offset_len_minus1
          << ", but must be in range (0-31)";

        onWarning(ss.str(), &info, Parser::OUT_OF_RANGE);

        pslice -> m_processFailed = true;

        return;
      }
      for(std::size_t i=0; i<pslice -> num_entry_point_offsets; i++)
        pslice -> entry_point_offset_minus1[i] = bs.getBits(pslice -> offset_len_minus1 + 1);
    }
  }

  if(ppps -> slice_segment_header_extension_present_flag)
  {
    pslice -> slice_segment_header_extension_length = bs.getGolombU();
    pslice -> slice_segment_header_extension_data_byte.resize(pslice -> slice_segment_header_extension_length);
    for(std::size_t i=0; i<pslice -> slice_segment_header_extension_length; i++)
      pslice -> slice_segment_header_extension_data_byte[i] = bs.getBits(8);
  }
}


void HevcParserImpl::processSliceData(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info)
{
}


void HevcParserImpl::processVPS(std::shared_ptr<VPS> pvps, BitstreamReader &bs, const Parser::Info &info)
{
  pvps -> vps_video_parameter_set_id = bs.getBits(4);
  pvps -> vps_base_layer_internal_flag = bs.getBits(1);
  pvps -> vps_base_layer_available_flag = bs.getBits(1);
  pvps -> vps_max_layers_minus1 = bs.getBits(6);
  pvps -> vps_max_sub_layers_minus1 = bs.getBits(3);
  pvps -> vps_temporal_id_nesting_flag = bs.getBits(1);
  bs.getBits(16);

  pvps -> profile_tier_level = processProfileTierLevel(pvps -> vps_max_sub_layers_minus1, bs, info);

  pvps -> vps_sub_layer_ordering_info_present_flag = bs.getBits(1);

  pvps -> vps_max_dec_pic_buffering_minus1.resize(pvps -> vps_max_sub_layers_minus1 + 1, 0);
  pvps -> vps_max_num_reorder_pics.resize(pvps -> vps_max_sub_layers_minus1 + 1, 0);
  pvps -> vps_max_latency_increase_plus1.resize(pvps -> vps_max_sub_layers_minus1 + 1, 0);


  for(std::size_t i = (pvps -> vps_sub_layer_ordering_info_present_flag ? 0 : pvps -> vps_max_sub_layers_minus1); i <= pvps -> vps_max_sub_layers_minus1; i++)
  {
    pvps -> vps_max_dec_pic_buffering_minus1[i] = bs.getGolombU();
    pvps -> vps_max_num_reorder_pics[i] = bs.getGolombU();
    pvps -> vps_max_latency_increase_plus1[i] = bs.getGolombU();
  }

  pvps -> vps_max_layer_id = bs.getBits(6);
  pvps -> vps_num_layer_sets_minus1 = bs.getGolombU();

  pvps -> layer_id_included_flag.resize(pvps -> vps_num_layer_sets_minus1+1);

  for(std::size_t i=1; i<=pvps -> vps_num_layer_sets_minus1; i++)
  {
    pvps -> layer_id_included_flag[i].resize(pvps -> vps_max_layer_id+1);
    for(std::size_t j=0; j<=pvps -> vps_max_layer_id; j++)
    {
      (pvps -> layer_id_included_flag[i])[j] = bs.getBits(1);
    }
  }

  pvps -> vps_timing_info_present_flag = bs.getBits(1);
  if(pvps -> vps_timing_info_present_flag)
  {
    pvps -> vps_num_units_in_tick = bs.getBits(32);
    pvps -> vps_time_scale = bs.getBits(32);
    pvps -> vps_poc_proportional_to_timing_flag = bs.getBits(1);

    if(pvps -> vps_poc_proportional_to_timing_flag)
    {
      pvps -> vps_num_ticks_poc_diff_one_minus1 = bs.getGolombU();
    }
    pvps -> vps_num_hrd_parameters = bs.getGolombU();

    if(pvps -> vps_num_hrd_parameters > 0)
    {
      pvps -> hrd_layer_set_idx.resize(pvps -> vps_num_hrd_parameters);
      pvps -> cprms_present_flag.resize(pvps -> vps_num_hrd_parameters);
      pvps -> cprms_present_flag[0] = 1;

      for(std::size_t i=0; i<pvps -> vps_num_hrd_parameters; i++)
      {
        pvps -> hrd_layer_set_idx[i] = bs.getGolombU();

        if(i > 0)
          pvps -> cprms_present_flag[i] = bs.getBits(1);
        pvps -> hrd_parameters.push_back(processHrdParameters(pvps -> cprms_present_flag[i], pvps -> vps_max_sub_layers_minus1, bs));
      }
    }
  }

  pvps -> vps_extension_flag = bs.getBits(1);

  //F.7.3.2.1: for MaxLayersMinus1 > 0 (Annex F streams) the extension is aligned and structured
  if(pvps -> vps_extension_flag && pvps -> vps_max_layers_minus1 > 0)
  {
    while(!bs.isByteAligned())
      bs.getBits(1); //vps_extension_alignment_bit_equal_to_one

    processVpsExtension(bs, *pvps, info);
  }
}


static uint32_t cceilLog2(uint32_t x)
{
  uint32_t n = 0;

  while((1u << n) < x)
    n++;

  return n;
}


//F.7.3.2.1.1 vps_extension(): parsed up to and including dpb_size();
//direct_dependency_type, vps_non_vui_extension and vps_vui() beyond that point are not parsed
void HevcParserImpl::processVpsExtension(BitstreamReader &bs, VPS &vps, const Parser::Info &info)
{
  const std::size_t MaxLayersMinus1 = vps.vps_max_layers_minus1;

  if(MaxLayersMinus1 > 63)
  {
    onWarning("VpsExtension: vps_max_layers_minus1 is too large", &info, Parser::OUT_OF_RANGE);
    return;
  }

  //profile_tier_level( 0, vps_max_sub_layers_minus1 )
  vps.vps_extension_profile_tier_level = processProfileTierLevel(vps.vps_max_sub_layers_minus1, bs, info, 0);

  vps.splitting_flag = bs.getBits(1);

  int numScalabilityTypes = 0;
  for(std::size_t i = 0; i < 16; i++)
  {
    vps.scalability_mask_flag[i] = bs.getBits(1);
    numScalabilityTypes += vps.scalability_mask_flag[i];
  }
  vps.num_scalability_types = numScalabilityTypes;

  int numDimIdLens = numScalabilityTypes - (int) vps.splitting_flag;
  vps.dimension_id_len_minus1.resize(numDimIdLens > 0 ? numDimIdLens : 0);
  for(int j = 0; j < numDimIdLens; j++)
    vps.dimension_id_len_minus1[j] = bs.getBits(3);

  vps.vps_nuh_layer_id_present_flag = bs.getBits(1);

  vps.layer_id_in_nuh.resize(MaxLayersMinus1 + 1);
  vps.layer_id_in_nuh[0] = 0;
  vps.dimension_id.assign(MaxLayersMinus1 + 1, std::vector<uint8_t>(numScalabilityTypes > 0 ? numScalabilityTypes : 0, 0));

  for(std::size_t i = 1; i <= MaxLayersMinus1; i++)
  {
    if(vps.vps_nuh_layer_id_present_flag)
      vps.layer_id_in_nuh[i] = bs.getBits(6);
    else
      vps.layer_id_in_nuh[i] = (uint8_t) i;

    if(!vps.splitting_flag)
      for(int j = 0; j < numScalabilityTypes; j++)
        vps.dimension_id[i][j] = (uint8_t) bs.getBits(vps.dimension_id_len_minus1[j] + 1);
  }

  //F.7.4.3.2.1: when splitting_flag == 1, dimension_id_len_minus1[ NumScalabilityTypes - 1 ] is inferred
  //(last field spans the remaining bits of the 6-bit nuh_layer_id) and dimension_id[i][j] is inferred
  uint8_t dimLen[16] = {};
  for(int j = 0; j < numScalabilityTypes - (int) vps.splitting_flag; j++)
    dimLen[j] = vps.dimension_id_len_minus1[j];

  if(vps.splitting_flag)
  {
    uint8_t dimBitOffset[16] = {};
    for(int j = 1; j < numScalabilityTypes; j++)
      dimBitOffset[j] = (uint8_t)(dimBitOffset[j - 1] + dimLen[j - 1] + 1);

    if(numScalabilityTypes > 0)
      dimLen[numScalabilityTypes - 1] = (uint8_t)(5 - dimBitOffset[numScalabilityTypes - 1]);

    for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
    {
      uint8_t dimOff = 0;
      for(int j = 0; j < numScalabilityTypes; j++)
      {
        uint8_t len = (uint8_t)(dimLen[j] + 1);
        vps.dimension_id[i][j] = (uint8_t)((vps.layer_id_in_nuh[i] & ((1u << (dimOff + len)) - 1)) >> dimOff);
        dimOff += len;
      }
    }
  }
  else
    for(int j = 0; j < numScalabilityTypes; j++)
      vps.dimension_id[0][j] = 0; //splitting_flag == 0: dimension_id[0][j] inferred to 0

  //ViewOrderIdx[lId] = ScalabilityId[i][1] = dimension_id[i][j(1)] where j(1) is the field position of mask bit 1
  int viewOrderFieldIdx = -1;
  for(int smIdx = 0, j = 0; smIdx < 16; smIdx++)
  {
    if(vps.scalability_mask_flag[smIdx])
    {
      if(smIdx == 1)
      {
        viewOrderFieldIdx = j;
        break;
      }
      j++;
    }
  }

  uint8_t viewOrderIdx[64] = {};
  for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
    if(viewOrderFieldIdx >= 0)
      viewOrderIdx[i] = vps.dimension_id[i][viewOrderFieldIdx];

  vps.num_views = 1;
  for(std::size_t i = 1; i <= MaxLayersMinus1; i++)
  {
    bool newView = true;
    for(std::size_t j = 0; j < i; j++)
      if(viewOrderIdx[i] == viewOrderIdx[j])
        newView = false;

    if(newView)
      vps.num_views++;
  }

  vps.view_id_len = bs.getBits(4);
  vps.view_id_val.resize(vps.view_id_len > 0 ? vps.num_views : 0);
  for(uint32_t i = 0; i < vps.view_id_val.size(); i++)
    vps.view_id_val[i] = bs.getBits(vps.view_id_len);

  //direct_dependency_flag and derived dependency (F-4, F-5)
  vps.direct_dependency_flag.assign(MaxLayersMinus1 + 1, std::vector<uint8_t>(MaxLayersMinus1 + 1, 0));

  for(std::size_t i = 1; i <= MaxLayersMinus1; i++)
    for(std::size_t j = 0; j < i; j++)
      vps.direct_dependency_flag[i][j] = bs.getBits(1);

  uint8_t dependencyFlag[64][64] = {};
  for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
    for(std::size_t j = 0; j <= MaxLayersMinus1; j++)
    {
      dependencyFlag[i][j] = vps.direct_dependency_flag[i][j];
      for(std::size_t k = 0; k < i; k++)
        if(vps.direct_dependency_flag[i][k] && dependencyFlag[k][j])
          dependencyFlag[i][j] = 1;
    }

  vps.num_direct_ref_layers.assign(64, 0);
  for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
  {
    uint8_t cnt = 0;
    for(std::size_t j = 0; j <= MaxLayersMinus1; j++)
      cnt += vps.direct_dependency_flag[i][j];

    vps.num_direct_ref_layers[vps.layer_id_in_nuh[i]] = cnt;
  }

  //NumIndependentLayers, TreePartitionLayerIdList, NumLayersInTreePartition (F-6)
  //IdPredictedLayer / NumPredictedLayers are indexed by nuh_layer_id (F-5)
  uint8_t numPredictedLayers[64] = {};
  uint8_t idPredictedLayer[64][64] = {};
  for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
  {
    uint8_t iNuhLId = vps.layer_id_in_nuh[i];
    for(std::size_t j = 0; j <= MaxLayersMinus1; j++)
      if(dependencyFlag[j][i])
        idPredictedLayer[iNuhLId][numPredictedLayers[iNuhLId]++] = vps.layer_id_in_nuh[j];
  }

  uint8_t layerIdInListFlag[64] = {};
  uint8_t numLayersInTreePartition[64] = {};
  std::vector<std::vector<uint8_t> > treePartitionLayerIdList;

  for(std::size_t i = 0, k = 0; i <= MaxLayersMinus1; i++)
  {
    uint8_t iNuhLId = vps.layer_id_in_nuh[i];
    if(vps.num_direct_ref_layers[iNuhLId] != 0)
      continue;

    treePartitionLayerIdList.push_back(std::vector<uint8_t>());
    treePartitionLayerIdList[k].push_back(iNuhLId);
    uint8_t h = 1;

    for(uint8_t j = 0; j < numPredictedLayers[iNuhLId]; j++)
    {
      uint8_t predLId = idPredictedLayer[iNuhLId][j];
      if(!layerIdInListFlag[predLId])
      {
        treePartitionLayerIdList[k].push_back(predLId);
        layerIdInListFlag[predLId] = 1;
        h++;
      }
    }

    numLayersInTreePartition[k++] = h;
  }

  vps.num_independent_layers = (uint32_t) treePartitionLayerIdList.size();

  //num_add_layer_sets (F-7..F-9)
  vps.num_add_layer_sets = 0;
  if(vps.num_independent_layers > 1)
  {
    vps.num_add_layer_sets = bs.getGolombU();

    if(vps.num_add_layer_sets > 1023)
    {
      onWarning("VpsExtension: num_add_layer_sets is too large", &info, Parser::OUT_OF_RANGE);
      return;
    }

    vps.highest_layer_idx_plus1.assign(vps.num_add_layer_sets, std::vector<uint8_t>());
    for(uint32_t i = 0; i < vps.num_add_layer_sets; i++)
    {
      vps.highest_layer_idx_plus1[i].resize(vps.num_independent_layers);
      for(std::size_t j = 1; j < vps.num_independent_layers; j++)
        vps.highest_layer_idx_plus1[i][j] = (uint8_t) bs.getBits(cceilLog2(numLayersInTreePartition[j] + 1));
    }
  }

  vps.vps_sub_layers_max_minus1_present_flag = bs.getBits(1);
  vps.sub_layers_vps_max_minus1.assign(MaxLayersMinus1 + 1, (uint8_t) vps.vps_max_sub_layers_minus1);
  if(vps.vps_sub_layers_max_minus1_present_flag)
    for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
      vps.sub_layers_vps_max_minus1[i] = (uint8_t) bs.getBits(3);

  vps.max_tid_ref_present_flag = bs.getBits(1);
  if(vps.max_tid_ref_present_flag)
  {
    vps.max_tid_il_ref_pics_plus1.assign(MaxLayersMinus1 + 1, std::vector<uint8_t>(MaxLayersMinus1 + 1, 7));
    for(std::size_t i = 0; i < MaxLayersMinus1; i++)
      for(std::size_t j = i + 1; j <= MaxLayersMinus1; j++)
        if(vps.direct_dependency_flag[j][i])
          vps.max_tid_il_ref_pics_plus1[i][j] = (uint8_t) bs.getBits(3);
  }

  vps.default_ref_layers_active_flag = bs.getBits(1);

  vps.vps_num_profile_tier_level_minus1 = bs.getGolombU();

  std::size_t start = vps.vps_base_layer_internal_flag ? 2 : 1;
  vps.vps_profile_present_flag.assign(vps.vps_num_profile_tier_level_minus1 > 0 ? vps.vps_num_profile_tier_level_minus1 : 0, 0);
  vps.vps_additional_profile_tier_level.clear();

  for(uint32_t i = (uint32_t) start; i <= vps.vps_num_profile_tier_level_minus1; i++)
  {
    uint8_t profilePresent = bs.getBits(1);
    vps.vps_additional_profile_tier_level.push_back(processProfileTierLevel(vps.vps_max_sub_layers_minus1, bs, info, profilePresent));

    if(i - start < vps.vps_profile_present_flag.size())
      vps.vps_profile_present_flag[i - start] = profilePresent;
  }

  vps.num_layer_sets = vps.vps_num_layer_sets_minus1 + 1 + vps.num_add_layer_sets;

  //LayerSetLayerIdList: sets 0..vps_num_layer_sets_minus1 from layer_id_included_flag, additional sets from F-9
  vps.layer_set_layer_id_list.assign(vps.num_layer_sets, std::vector<uint8_t>());
  vps.num_layers_in_id_list.assign(vps.num_layer_sets, 0);

  for(std::size_t j = 0; j <= MaxLayersMinus1; j++)
    vps.layer_set_layer_id_list[0].push_back(vps.layer_id_in_nuh[j]);
  vps.num_layers_in_id_list[0] = (uint32_t) vps.layer_set_layer_id_list[0].size();

  for(uint32_t lsIdx = 1; lsIdx <= vps.vps_num_layer_sets_minus1 && lsIdx < vps.num_layer_sets; lsIdx++)
  {
    for(uint8_t j = 0; j <= vps.vps_max_layer_id; j++)
      if(vps.layer_id_included_flag.size() > lsIdx && vps.layer_id_included_flag[lsIdx].size() > j && vps.layer_id_included_flag[lsIdx][j])
        vps.layer_set_layer_id_list[lsIdx].push_back(j);

    vps.num_layers_in_id_list[lsIdx] = (uint32_t) vps.layer_set_layer_id_list[lsIdx].size();
  }

  for(uint32_t i = 0; i < vps.num_add_layer_sets; i++)
  {
    uint32_t lsIdx = vps.vps_num_layer_sets_minus1 + 1 + i;
    if(lsIdx >= vps.num_layer_sets)
      break;

    for(std::size_t treeIdx = 1; treeIdx < vps.num_independent_layers; treeIdx++)
      for(uint8_t layerCnt = 0; layerCnt < vps.highest_layer_idx_plus1[i][treeIdx]; layerCnt++)
        vps.layer_set_layer_id_list[lsIdx].push_back(treePartitionLayerIdList[treeIdx][layerCnt]);

    vps.num_layers_in_id_list[lsIdx] = (uint32_t) vps.layer_set_layer_id_list[lsIdx].size();
  }

  //LayerIdxInVps lookup by nuh_layer_id
  uint8_t layerIdxInVps[64] = {};
  for(std::size_t i = 0; i <= MaxLayersMinus1; i++)
    if(vps.layer_id_in_nuh[i] < 64)
      layerIdxInVps[vps.layer_id_in_nuh[i]] = (uint8_t) i;

  //MaxSubLayersInLayerSetMinus1 (F-10)
  vps.max_sub_layers_in_layer_set_minus1.assign(vps.num_layer_sets, 0);
  for(uint32_t i = 0; i < vps.num_layer_sets; i++)
  {
    uint8_t maxSl = 0;
    for(uint32_t k = 0; k < vps.num_layers_in_id_list[i]; k++)
    {
      uint8_t lId = vps.layer_set_layer_id_list[i][k];
      uint8_t sl = vps.sub_layers_vps_max_minus1[layerIdxInVps[lId < 64 ? lId : 0]];
      if(sl > maxSl)
        maxSl = sl;
    }
    vps.max_sub_layers_in_layer_set_minus1[i] = maxSl;
  }

  //OLS (F-11..F-13)
  if(vps.num_layer_sets > 1)
  {
    vps.num_add_olss = bs.getGolombU();
    vps.default_output_layer_idc = bs.getBits(2);

    if(vps.num_add_olss > 1023)
    {
      onWarning("VpsExtension: num_add_olss is too large", &info, Parser::OUT_OF_RANGE);
      return;
    }
  }

  uint8_t defaultOutputLayerIdc = vps.default_output_layer_idc > 2 ? 2 : vps.default_output_layer_idc;
  vps.num_output_layer_sets = vps.num_add_olss + vps.num_layer_sets;
  vps.ols_idx_to_ls_idx.assign(vps.num_output_layer_sets, 0);
  vps.layer_set_idx_for_ols_minus1.assign(vps.num_output_layer_sets, 0);
  vps.output_layer_flag.assign(vps.num_output_layer_sets, std::vector<uint8_t>());
  vps.output_layer_flag_derived.assign(vps.num_output_layer_sets, std::vector<uint8_t>());
  vps.profile_tier_level_idx.assign(vps.num_output_layer_sets, std::vector<uint8_t>());
  vps.necessary_layer_flag.assign(vps.num_output_layer_sets, std::vector<uint8_t>());
  vps.alt_output_layer_flag.assign(vps.num_output_layer_sets, 0);

  for(uint32_t i = 1; i < vps.num_output_layer_sets; i++)
  {
    if(vps.num_layer_sets > 2 && i >= vps.num_layer_sets)
      vps.layer_set_idx_for_ols_minus1[i] = bs.getBits(cceilLog2(vps.num_layer_sets - 1));

    vps.ols_idx_to_ls_idx[i] = (i < vps.num_layer_sets) ? i : vps.layer_set_idx_for_ols_minus1[i] + 1;

    if(i > vps.vps_num_layer_sets_minus1 || defaultOutputLayerIdc == 2)
    {
      vps.output_layer_flag[i].resize(vps.num_layers_in_id_list[vps.ols_idx_to_ls_idx[i]]);
      for(uint32_t j = 0; j < vps.num_layers_in_id_list[vps.ols_idx_to_ls_idx[i]]; j++)
        vps.output_layer_flag[i][j] = bs.getBits(1);
    }

    //OutputLayerFlag derivation + NumOutputLayersInOutputLayerSet, OlsHighestOutputLayerId (F-12)
    uint32_t lsIdx = vps.ols_idx_to_ls_idx[i];
    uint32_t numLayers = vps.num_layers_in_id_list[lsIdx];
    vps.output_layer_flag_derived[i].assign(numLayers, 0);
    uint32_t numOut = 0;
    uint8_t highestOutId = 0;

    for(uint32_t j = 0; j < numLayers; j++)
    {
      if(i <= vps.vps_num_layer_sets_minus1 && defaultOutputLayerIdc != 2)
      {
        if(defaultOutputLayerIdc == 0)
          vps.output_layer_flag_derived[i][j] = 1;
        else //idc 1: only the highest nuh_layer_id
        {
          uint8_t highest = 0;
          for(uint32_t k = 0; k < numLayers; k++)
            if(vps.layer_set_layer_id_list[lsIdx][k] > highest)
              highest = vps.layer_set_layer_id_list[lsIdx][k];
          vps.output_layer_flag_derived[i][j] = (vps.layer_set_layer_id_list[lsIdx][j] == highest) ? 1 : 0;
        }
      }
      else if(j < vps.output_layer_flag[i].size())
        vps.output_layer_flag_derived[i][j] = vps.output_layer_flag[i][j];

      if(vps.output_layer_flag_derived[i][j])
      {
        numOut++;
        highestOutId = vps.layer_set_layer_id_list[lsIdx][j];
      }
    }

    //NecessaryLayerFlag (F-13)
    vps.necessary_layer_flag[i].assign(numLayers, 0);
    for(uint32_t j = 0; j < numLayers; j++)
    {
      if(!vps.output_layer_flag_derived[i][j])
        continue;

      vps.necessary_layer_flag[i][j] = 1;
      uint8_t currLayerId = vps.layer_set_layer_id_list[lsIdx][j];
      for(uint32_t r = 0; r < j; r++)
      {
        uint8_t refLayerId = vps.layer_set_layer_id_list[lsIdx][r];
        if(dependencyFlag[layerIdxInVps[currLayerId]][layerIdxInVps[refLayerId]])
          vps.necessary_layer_flag[i][r] = 1;
      }
    }

    vps.profile_tier_level_idx[i].assign(numLayers, 0);
    for(uint32_t j = 0; j < numLayers; j++)
      if(vps.necessary_layer_flag[i][j] && vps.vps_num_profile_tier_level_minus1 > 0)
        vps.profile_tier_level_idx[i][j] = (uint8_t) bs.getBits(cceilLog2(vps.vps_num_profile_tier_level_minus1 + 1));

    if(numOut == 1 && highestOutId < vps.num_direct_ref_layers.size() && vps.num_direct_ref_layers[highestOutId] > 0)
      vps.alt_output_layer_flag[i] = bs.getBits(1);
  }

  if(vps.num_output_layer_sets > 0 && vps.num_layers_in_id_list.size() > 0)
  {
    //OLS 0 defaults: layer set 0, all layers output unless derived otherwise
    uint32_t numLayers0 = vps.num_layers_in_id_list[0];
    vps.ols_idx_to_ls_idx[0] = 0;
    vps.output_layer_flag_derived[0].assign(numLayers0, 1);
    vps.necessary_layer_flag[0].assign(numLayers0, 1);
    vps.profile_tier_level_idx[0].assign(numLayers0, 0);
  }

  vps.vps_num_rep_formats_minus1 = bs.getGolombU();

  if(vps.vps_num_rep_formats_minus1 > 255)
  {
    onWarning("VpsExtension: vps_num_rep_formats_minus1 is too large", &info, Parser::OUT_OF_RANGE);
    return;
  }

  vps.rep_formats.resize(vps.vps_num_rep_formats_minus1 + 1);
  for(uint32_t i = 0; i <= vps.vps_num_rep_formats_minus1; i++)
  {
    RepFormat &rf = vps.rep_formats[i];
    rf.toDefault();
    rf.pic_width_vps_in_luma_samples = (uint16_t) bs.getBits(16);
    rf.pic_height_vps_in_luma_samples = (uint16_t) bs.getBits(16);

    rf.chroma_and_bit_depth_vps_present_flag = bs.getBits(1);
    if(rf.chroma_and_bit_depth_vps_present_flag)
    {
      rf.chroma_format_vps_idc = (uint8_t) bs.getBits(2);
      if(rf.chroma_format_vps_idc == 3)
        rf.separate_colour_plane_vps_flag = bs.getBits(1);
      rf.bit_depth_vps_luma_minus8 = (uint8_t) bs.getBits(4);
      rf.bit_depth_vps_chroma_minus8 = (uint8_t) bs.getBits(4);
    }

    rf.conformance_window_vps_flag = bs.getBits(1);
    if(rf.conformance_window_vps_flag)
    {
      rf.conf_win_vps_left_offset = bs.getGolombU();
      rf.conf_win_vps_right_offset = bs.getGolombU();
      rf.conf_win_vps_top_offset = bs.getGolombU();
      rf.conf_win_vps_bottom_offset = bs.getGolombU();
    }
  }

  if(vps.vps_num_rep_formats_minus1 > 0)
  {
    vps.rep_format_idx_present_flag = bs.getBits(1);

    if(vps.rep_format_idx_present_flag)
    {
      std::size_t startIdx = vps.vps_base_layer_internal_flag ? 1 : 0;
      vps.vps_rep_format_idx.assign(MaxLayersMinus1 + 1, 0);
      for(std::size_t i = startIdx; i <= MaxLayersMinus1; i++)
        vps.vps_rep_format_idx[i] = (uint8_t) bs.getBits(cceilLog2(vps.vps_num_rep_formats_minus1 + 1));
    }
  }

  vps.max_one_active_ref_layer_flag = bs.getBits(1);
  vps.vps_poc_lsb_aligned_flag = bs.getBits(1);

  vps.poc_lsb_not_present_flag.assign(MaxLayersMinus1 + 1, 0);
  for(std::size_t i = 1; i <= MaxLayersMinus1; i++)
    if(vps.layer_id_in_nuh[i] < vps.num_direct_ref_layers.size() && vps.num_direct_ref_layers[vps.layer_id_in_nuh[i]] == 0)
      vps.poc_lsb_not_present_flag[i] = bs.getBits(1);

  //dpb_size (F.7.3.2.1.3)
  vps.sub_layer_flag_info_present_flag.assign(vps.num_output_layer_sets, 0);
  vps.sub_layer_dpb_info_present_flag.assign(vps.num_output_layer_sets, std::vector<uint8_t>());
  vps.max_vps_dec_pic_buffering_minus1.assign(vps.num_output_layer_sets, std::vector<std::vector<uint32_t> >());
  vps.max_vps_num_reorder_pics.assign(vps.num_output_layer_sets, std::vector<uint32_t>());
  vps.max_vps_latency_increase_plus1.assign(vps.num_output_layer_sets, std::vector<uint32_t>());

  for(uint32_t i = 1; i < vps.num_output_layer_sets; i++)
  {
    uint32_t currLsIdx = vps.ols_idx_to_ls_idx[i];
    vps.sub_layer_flag_info_present_flag[i] = bs.getBits(1);

    uint32_t maxSl = vps.max_sub_layers_in_layer_set_minus1[currLsIdx];
    uint32_t numLayers = vps.num_layers_in_id_list[currLsIdx];

    vps.sub_layer_dpb_info_present_flag[i].assign(maxSl + 1, 1);
    vps.max_vps_num_reorder_pics[i].assign(maxSl + 1, 0);
    vps.max_vps_latency_increase_plus1[i].assign(maxSl + 1, 0);
    vps.max_vps_dec_pic_buffering_minus1[i].assign(numLayers, std::vector<uint32_t>(maxSl + 1, 0));

    for(uint32_t j = 0; j <= maxSl; j++)
    {
      if(j > 0 && vps.sub_layer_flag_info_present_flag[i])
        vps.sub_layer_dpb_info_present_flag[i][j] = bs.getBits(1);

      if(!vps.sub_layer_dpb_info_present_flag[i][j])
        continue;

      for(uint32_t k = 0; k < numLayers; k++)
        if(k < vps.necessary_layer_flag[i].size() && vps.necessary_layer_flag[i][k] &&
           (vps.vps_base_layer_internal_flag || vps.layer_set_layer_id_list[currLsIdx][k] != 0))
          vps.max_vps_dec_pic_buffering_minus1[i][k][j] = bs.getGolombU();

      vps.max_vps_num_reorder_pics[i][j] = bs.getGolombU();
      vps.max_vps_latency_increase_plus1[i][j] = bs.getGolombU();
    }
  }

  vps.vps_extension_parsed = 1;
}


void HevcParserImpl::processSPS(std::shared_ptr<SPS> psps, BitstreamReader &bs, const Parser::Info &info)
{
  psps -> sps_video_parameter_set_id = bs.getBits(4);
  psps -> sps_max_sub_layers_minus1 = bs.getBits(3); //sps_ext_or_max_sub_layers_minus1 when nuh_layer_id != 0 (F.7.3.2.2.1)

  psps -> multi_layer_ext_sps_flag = (psps -> m_nalHeader.layer_id != 0 && psps -> sps_max_sub_layers_minus1 == 7) ? 1 : 0;

  if(!psps -> multi_layer_ext_sps_flag)
  {
    psps -> sps_temporal_id_nesting_flag = bs.getBits(1);
    psps -> profile_tier_level = processProfileTierLevel(psps -> sps_max_sub_layers_minus1, bs, info);
  }

  psps -> sps_seq_parameter_set_id = bs.getGolombU();

  if(psps -> multi_layer_ext_sps_flag)
  {
    psps -> update_rep_format_flag = bs.getBits(1);

    if(psps -> update_rep_format_flag)
      psps -> sps_rep_format_idx = bs.getBits(8);
  }
  else
  {
    psps -> chroma_format_idc = bs.getGolombU();

    if(psps -> chroma_format_idc == 3)
      psps -> separate_colour_plane_flag = bs.getBits(1);
    else
      psps -> separate_colour_plane_flag = 0;

    psps -> pic_width_in_luma_samples = bs.getGolombU();
    psps -> pic_height_in_luma_samples = bs.getGolombU();
    psps -> conformance_window_flag = bs.getBits(1);

    if(psps -> conformance_window_flag)
    {
      psps -> conf_win_left_offset = bs.getGolombU();
      psps -> conf_win_right_offset = bs.getGolombU();
      psps -> conf_win_top_offset = bs.getGolombU();
      psps -> conf_win_bottom_offset = bs.getGolombU();
    }

    psps -> bit_depth_luma_minus8 = bs.getGolombU();
    psps -> bit_depth_chroma_minus8 = bs.getGolombU();
  }

  psps -> log2_max_pic_order_cnt_lsb_minus4 = bs.getGolombU();

  psps -> sps_max_dec_pic_buffering_minus1.resize(psps -> sps_max_sub_layers_minus1 + 1, 0);
  psps -> sps_max_num_reorder_pics.resize(psps -> sps_max_sub_layers_minus1 + 1, 0);
  psps -> sps_max_latency_increase_plus1.resize(psps -> sps_max_sub_layers_minus1 + 1, 0);

  if(!psps -> multi_layer_ext_sps_flag)
  {
    psps -> sps_sub_layer_ordering_info_present_flag = bs.getBits(1);

    for(std::size_t i=(psps -> sps_sub_layer_ordering_info_present_flag ? 0 : psps -> sps_max_sub_layers_minus1);
        i<=psps -> sps_max_sub_layers_minus1;
        i++)
    {
      psps -> sps_max_dec_pic_buffering_minus1[i] = bs.getGolombU();
      psps -> sps_max_num_reorder_pics[i] = bs.getGolombU();
      psps -> sps_max_latency_increase_plus1[i] = bs.getGolombU();
    }
  }

  psps -> log2_min_luma_coding_block_size_minus3 = bs.getGolombU();
  psps -> log2_diff_max_min_luma_coding_block_size = bs.getGolombU();
  psps -> log2_min_transform_block_size_minus2 = bs.getGolombU();
  psps -> log2_diff_max_min_transform_block_size = bs.getGolombU();
  psps -> max_transform_hierarchy_depth_inter = bs.getGolombU();
  psps -> max_transform_hierarchy_depth_intra = bs.getGolombU();

  psps -> scaling_list_enabled_flag = bs.getBits(1);
  if(psps -> scaling_list_enabled_flag)
  {
    if(psps -> multi_layer_ext_sps_flag)
      psps -> sps_infer_scaling_list_flag = bs.getBits(1);

    if(psps -> sps_infer_scaling_list_flag)
      psps -> sps_scaling_list_ref_layer_id = bs.getBits(6);
    else
    {
      psps -> sps_scaling_list_data_present_flag = bs.getBits(1);
      if(psps -> sps_scaling_list_data_present_flag)
      {
        psps -> scaling_list_data = processScalingListData(bs);
      }
    }
  }

  psps -> amp_enabled_flag = bs.getBits(1);
  psps -> sample_adaptive_offset_enabled_flag = bs.getBits(1);
  psps -> pcm_enabled_flag = bs.getBits(1);

  if(psps -> pcm_enabled_flag)
  {
    psps -> pcm_sample_bit_depth_luma_minus1 = bs.getBits(4);
    psps -> pcm_sample_bit_depth_chroma_minus1 = bs.getBits(4);
    psps -> log2_min_pcm_luma_coding_block_size_minus3 = bs.getGolombU();
    psps -> log2_diff_max_min_pcm_luma_coding_block_size = bs.getGolombU();
    psps -> pcm_loop_filter_disabled_flag = bs.getBits(1);
  }

  psps -> num_short_term_ref_pic_sets = bs.getGolombU();

  psps -> short_term_ref_pic_set.resize(psps -> num_short_term_ref_pic_sets);
  for(std::size_t i=0; i<psps -> num_short_term_ref_pic_sets; i++)
    psps -> short_term_ref_pic_set[i] = processShortTermRefPicSet(i, psps -> num_short_term_ref_pic_sets, psps -> short_term_ref_pic_set, psps, bs, info);

  psps -> long_term_ref_pics_present_flag = bs.getBits(1);
  if(psps -> long_term_ref_pics_present_flag)
  {
    psps -> num_long_term_ref_pics_sps = bs.getGolombU();
    psps -> lt_ref_pic_poc_lsb_sps.resize(psps -> num_long_term_ref_pics_sps);
    psps -> used_by_curr_pic_lt_sps_flag.resize(psps -> num_long_term_ref_pics_sps);

    for(std::size_t i = 0; i<psps -> num_long_term_ref_pics_sps; i++)
    {
      psps -> lt_ref_pic_poc_lsb_sps[i] = bs.getBits(psps -> log2_max_pic_order_cnt_lsb_minus4 + 4);
      psps -> used_by_curr_pic_lt_sps_flag[i] = bs.getBits(1);
    }
  }

  psps -> sps_temporal_mvp_enabled_flag = bs.getBits(1);
  psps -> strong_intra_smoothing_enabled_flag = bs.getBits(1);
  psps -> vui_parameters_present_flag = bs.getBits(1);

  if(psps -> vui_parameters_present_flag)
  {
    psps -> vui_parameters = processVuiParameters(psps -> sps_max_sub_layers_minus1, bs);
  }

  psps -> sps_extension_flag = bs.getBits(1);
}



void HevcParserImpl::processAUD(std::shared_ptr<AUD> paud, BitstreamReader &bs, const Parser::Info &info)
{
  paud -> pic_type = bs.getBits(3);
}

#include <iostream>
void HevcParserImpl::processSEI(std::shared_ptr<SEI> psei, BitstreamReader &bs, const Parser::Info &info)
{
  psei -> toDefault();

  do
  {
    SeiMessage msg;
    msg.toDefault();
    std::size_t payloadType = 0;
    msg.last_payload_type_byte = bs.getBits(8);
    while(msg.last_payload_type_byte == 0xff)
    {
      msg.num_payload_type_ff_bytes++;
      msg.last_payload_type_byte = bs.getBits(8);
      payloadType += 255;
    }
    payloadType += msg.last_payload_type_byte;

    msg.last_payload_size_byte = bs.getBits(8);
    std::size_t payloadSize = 0;
    while(msg.last_payload_size_byte == 0xff)
    {
      msg.num_payload_size_ff_bytes++;
      payloadSize += 255;
      msg.last_payload_size_byte = bs.getBits(8);
    }
    payloadSize += msg.last_payload_size_byte;

    if(payloadSize * 8 > bs.availableInNalU())
    {
      std::stringstream ss;
      ss << "SEI: sei message payload size more then nal unit size (payloadSize="
          << payloadSize
          <<")";

      onWarning(ss.str(), &info, Parser::OUT_OF_RANGE);
      break;
    }

    switch(payloadType)
    {
      case SeiMessage::DECODED_PICTURE_HASH:
      {
        std::shared_ptr<DecodedPictureHash> pdecPicHash(new DecodedPictureHash);
        BitstreamReader tmpBs = bs;
        processDecodedPictureHash(pdecPicHash, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pdecPicHash);
        break;
      }

      case SeiMessage::BUFFERING_PERIOD:
      {
        std::shared_ptr<BufferingPeriod> pseiPayload(new BufferingPeriod);
        pseiPayload->toDefault();
        BitstreamReader tmpBs = bs;
        processBufferingPeriod(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::FILLER_PAYLOAD:
      {
        std::shared_ptr<FillerPayload> pseiPayload(new FillerPayload);
        pseiPayload->toDefault();
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::PICTURE_TIMING:
      {
        std::shared_ptr<PicTiming> pseiPayload(new PicTiming);
        pseiPayload->toDefault();
        BitstreamReader tmpBs = bs;
        processPicTiming(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::USER_DATA_UNREGISTERED:
      {
        std::shared_ptr<UserDataUnregistered> pseiPayload(new UserDataUnregistered);
        BitstreamReader tmpBs = bs;
        processUserDataUnregistered(pseiPayload, tmpBs, payloadSize);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::SCENE_INFO:
      {
        std::shared_ptr<SceneInfo> pseiPayload(new SceneInfo);
        BitstreamReader tmpBs = bs;
        processSceneInfo(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::FULL_FRAME_SNAPSHOT:
      {
        std::shared_ptr<FullFrameSnapshot> pseiPayload(new FullFrameSnapshot);
        BitstreamReader tmpBs = bs;
        processFullFrameSnapshot(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::PROGRESSIVE_REFINEMENT_SEGMENT_START:
      {
        std::shared_ptr<ProgressiveRefinementSegmentStart> pseiPayload(new ProgressiveRefinementSegmentStart);
        BitstreamReader tmpBs = bs;
        processProgressiveRefinementSegmentStart(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::PROGRESSIVE_REFINEMENT_SEGMENT_END:
      {
        std::shared_ptr<ProgressiveRefinementSegmentEnd> pseiPayload(new ProgressiveRefinementSegmentEnd);
        BitstreamReader tmpBs = bs;
        processProgressiveRefinementSegmentEnd(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::RECOVERY_POINT:
      {
        std::shared_ptr<RecoveryPoint> pseiPayload(new RecoveryPoint);
        BitstreamReader tmpBs = bs;
        processRecoveryPoint(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::TONE_MAPPING_INFO:
      {
        std::shared_ptr<ToneMapping> pseiPayload(new ToneMapping);
        BitstreamReader tmpBs = bs;
        processToneMapping(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::FRAME_PACKING:
      {
        std::shared_ptr<FramePacking> pseiPayload(new FramePacking);
        BitstreamReader tmpBs = bs;
        processFramePacking(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::DISPLAY_ORIENTATION:
      {
        std::shared_ptr<DisplayOrientation> pseiPayload(new DisplayOrientation);
        BitstreamReader tmpBs = bs;
        processDisplayOrientation(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::SOP_DESCRIPTION:
      {
        std::shared_ptr<SOPDescription> pseiPayload(new SOPDescription);
        BitstreamReader tmpBs = bs;
        processSOPDescription(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::ACTIVE_PARAMETER_SETS:
      {
        std::shared_ptr<ActiveParameterSets> pseiPayload(new ActiveParameterSets);
        BitstreamReader tmpBs = bs;
        processActiveParameterSets(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::TEMPORAL_LEVEL0_INDEX:
      {
        std::shared_ptr<TemporalLevel0Index> pseiPayload(new TemporalLevel0Index);
        BitstreamReader tmpBs = bs;
        processTemporalLevel0Index(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::REGION_REFRESH_INFO:
      {
        std::shared_ptr<RegionRefreshInfo> pseiPayload(new RegionRefreshInfo);
        BitstreamReader tmpBs = bs;
        processRegionRefreshInfo(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::TIME_CODE:
      {
        std::shared_ptr<TimeCode> psei(new TimeCode);
        BitstreamReader tmpBs = bs;
        processTimeCode(psei, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(psei);
        break;
      }

      case SeiMessage::MASTERING_DISPLAY_INFO:
      {
        std::shared_ptr<MasteringDisplayInfo> psei(new MasteringDisplayInfo);
        BitstreamReader tmpBs = bs;
        processMasteringDisplayInfo(psei, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(psei);
        break;
      }

      case SeiMessage::SEGM_RECT_FRAME_PACKING:
      {
        std::shared_ptr<SegmRectFramePacking> psei(new SegmRectFramePacking);
        BitstreamReader tmpBs = bs;
        processSegmRectFramePacking(psei, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(psei);
        break;
      }

      case SeiMessage::KNEE_FUNCTION_INFO:
      {
        std::shared_ptr<KneeFunctionInfo> psei(new KneeFunctionInfo);
        BitstreamReader tmpBs = bs;
        processKneeFunctionInfo(psei, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(psei);
        break;
      }

      case SeiMessage::CHROMA_RESAMPLING_FILTER_HINT:
      {
        std::shared_ptr<ChromaResamplingFilterHint> psei(new ChromaResamplingFilterHint);
        BitstreamReader tmpBs = bs;
        processChromaResamplingFilterHint(psei, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(psei);
        break;
      }

      case SeiMessage::COLOUR_REMAPPING_INFO:
      {
        std::shared_ptr<ColourRemappingInfo> pseiPayload(new ColourRemappingInfo);
        BitstreamReader tmpBs = bs;
        processColourRemappingInfo(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }

      case SeiMessage::CONTENT_LIGHT_LEVEL_INFO:
      {
        std::shared_ptr<ContentLightLevelInfo> pseiPayload(new ContentLightLevelInfo);
        BitstreamReader tmpBs = bs;
        processContentLightLevelInfo(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }
      case SeiMessage::ALTERNATIVE_TRANSFER_CHARACTERISTICS:
      {
        std::shared_ptr<AlternativeTransferCharacteristics> pseiPayload(new AlternativeTransferCharacteristics);
        BitstreamReader tmpBs = bs;
        processAlternativeTransferCharacteristics(pseiPayload, tmpBs);
        msg.sei_payload = std::dynamic_pointer_cast<SeiPayload>(pseiPayload);
        break;
      }
    }

    bs.skipBits(payloadSize * 8);

    psei -> sei_message.push_back(msg);
  }
  while(bs.availableInNalU() > 8 && bs.showBits(8) != 0x80);

}


ProfileTierLevel HevcParserImpl::processProfileTierLevel(std::size_t max_sub_layers_minus1, BitstreamReader &bs, const Parser::Info &info, uint8_t profile_present_flag)
{
  ProfileTierLevel ptl;

  ptl.toDefault();

  if(profile_present_flag)
  {
    ptl.general_profile_space = bs.getBits(2);
    ptl.general_tier_flag = bs.getBits(1);
    ptl.general_profile_idc = bs.getBits(5);

    for(std::size_t i=0; i<32; i++)
      ptl.general_profile_compatibility_flag[i] = bs.getBits(1);

    ptl.general_progressive_source_flag = bs.getBits(1);
    ptl.general_interlaced_source_flag = bs.getBits(1);
    ptl.general_non_packed_constraint_flag = bs.getBits(1);
    ptl.general_frame_only_constraint_flag = bs.getBits(1);

    //ITU-T H.265 7.3.3: the 44 bits below have a fixed total length for every profile
    if(ptlExtensionPresent(ptl.general_profile_idc, ptl.general_profile_compatibility_flag))
    {
      ptl.general_max_12bit_constraint_flag = bs.getBits(1);
      ptl.general_max_10bit_constraint_flag = bs.getBits(1);
      ptl.general_max_8bit_constraint_flag = bs.getBits(1);
      ptl.general_max_422chroma_constraint_flag = bs.getBits(1);
      ptl.general_max_420chroma_constraint_flag = bs.getBits(1);
      ptl.general_max_monochrome_constraint_flag = bs.getBits(1);
      ptl.general_intra_constraint_flag = bs.getBits(1);
      ptl.general_one_picture_only_constraint_flag = bs.getBits(1);
      ptl.general_lower_bit_rate_constraint_flag = bs.getBits(1);

      if(ptlMax14bitConstraintPresent(ptl.general_profile_idc, ptl.general_profile_compatibility_flag))
      {
        ptl.general_max_14bit_constraint_flag = bs.getBits(1);
        //getBits() is used instead of skipBits() below: skipBits() handles emulation prevention bytes inconsistently (docs/known-issues.md)
        bs.getBits(32);
        bs.getBits(1); //general_reserved_zero_33bits
      }
      else
      {
        bs.getBits(32);
        bs.getBits(2); //general_reserved_zero_34bits
      }
    }
    else if(ptl.general_profile_idc == 2 || ptl.general_profile_compatibility_flag[2])
    {
      bs.getBits(7); //general_reserved_zero_7bits
      ptl.general_one_picture_only_constraint_flag = bs.getBits(1);
      bs.getBits(32);
      bs.getBits(3); //general_reserved_zero_35bits
    }
    else
    {
      bs.getBits(32);
      bs.getBits(11); //general_reserved_zero_43bits
    }

    if(ptlInbldFlagPresent(ptl.general_profile_idc, ptl.general_profile_compatibility_flag))
      ptl.general_inbld_flag = bs.getBits(1);
    else
      bs.getBits(1); //general_reserved_zero_bit

  }

  ptl.general_level_idc = bs.getBits(8);

  ptl.sub_layer_profile_present_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_level_present_flag.resize(max_sub_layers_minus1);

  for(std::size_t i=0; i<max_sub_layers_minus1; i++)
  {
    ptl.sub_layer_profile_present_flag[i] = bs.getBits(1);
    ptl.sub_layer_level_present_flag[i] = bs.getBits(1);
  }


  if(max_sub_layers_minus1 > 0)
  {
    for(std::size_t i=max_sub_layers_minus1; i<8; i++)
      bs.getBits(2);
  }

  ptl.sub_layer_profile_space.resize(max_sub_layers_minus1);
  ptl.sub_layer_tier_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_profile_idc.resize(max_sub_layers_minus1);
  ptl.sub_layer_profile_compatibility_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_progressive_source_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_interlaced_source_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_non_packed_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_frame_only_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_12bit_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_10bit_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_8bit_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_422chroma_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_420chroma_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_monochrome_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_intra_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_one_picture_only_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_lower_bit_rate_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_max_14bit_constraint_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_inbld_flag.resize(max_sub_layers_minus1);
  ptl.sub_layer_level_idc.resize(max_sub_layers_minus1);

  for(std::size_t i=0; i<max_sub_layers_minus1; i++)
  {
    if(ptl.sub_layer_profile_present_flag[i])
    {
      ptl.sub_layer_profile_space[i] = bs.getBits(2);
      ptl.sub_layer_tier_flag[i] = bs.getBits(1);
      ptl.sub_layer_profile_idc[i] = bs.getBits(5);
      ptl.sub_layer_profile_compatibility_flag[i].resize(32);

      for(std::size_t j=0; j<32; j++)
        ptl.sub_layer_profile_compatibility_flag[i][j] = bs.getBits(1);

      ptl.sub_layer_progressive_source_flag[i] = bs.getBits(1);
      ptl.sub_layer_interlaced_source_flag[i] = bs.getBits(1);
      ptl.sub_layer_non_packed_constraint_flag[i] = bs.getBits(1);
      ptl.sub_layer_frame_only_constraint_flag[i] = bs.getBits(1);

      const uint8_t *psubCompat = ptl.sub_layer_profile_compatibility_flag[i].data();

      if(ptlExtensionPresent(ptl.sub_layer_profile_idc[i], psubCompat))
      {
        ptl.sub_layer_max_12bit_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_max_10bit_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_max_8bit_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_max_422chroma_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_max_420chroma_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_max_monochrome_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_intra_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_one_picture_only_constraint_flag[i] = bs.getBits(1);
        ptl.sub_layer_lower_bit_rate_constraint_flag[i] = bs.getBits(1);

        if(ptlMax14bitConstraintPresent(ptl.sub_layer_profile_idc[i], psubCompat))
        {
          ptl.sub_layer_max_14bit_constraint_flag[i] = bs.getBits(1);
          bs.getBits(32);
          bs.getBits(1); //sub_layer_reserved_zero_33bits[i]
        }
        else
        {
          bs.getBits(32);
          bs.getBits(2); //sub_layer_reserved_zero_34bits[i]
        }
      }
      else if(ptl.sub_layer_profile_idc[i] == 2 || psubCompat[2])
      {
        bs.getBits(7); //sub_layer_reserved_zero_7bits[i]
        ptl.sub_layer_one_picture_only_constraint_flag[i] = bs.getBits(1);
        bs.getBits(32);
        bs.getBits(3); //sub_layer_reserved_zero_35bits[i]
      }
      else
      {
        bs.getBits(32);
        bs.getBits(11); //sub_layer_reserved_zero_43bits[i]
      }

      if(ptlInbldFlagPresent(ptl.sub_layer_profile_idc[i], psubCompat))
        ptl.sub_layer_inbld_flag[i] = bs.getBits(1);
      else
        bs.getBits(1); //sub_layer_reserved_zero_bit[i]

    }

    if(ptl.sub_layer_level_present_flag[i])
    {
      ptl.sub_layer_level_idc[i] = bs.getBits(8);
    }
    else
      ptl.sub_layer_level_idc[i] = 1;

  }

  return ptl;
}


void HevcParserImpl::processPPS(std::shared_ptr<PPS> ppps, BitstreamReader &bs, const Parser::Info &info)
{
  ppps -> pps_pic_parameter_set_id = bs.getGolombU();
  ppps -> pps_seq_parameter_set_id  = bs.getGolombU();
  ppps -> dependent_slice_segments_enabled_flag = bs.getBits(1);

  ppps -> output_flag_present_flag = bs.getBits(1);
  ppps -> num_extra_slice_header_bits = bs.getBits(3);
  ppps -> sign_data_hiding_flag = bs.getBits(1);
  ppps -> cabac_init_present_flag = bs.getBits(1);
  ppps -> num_ref_idx_l0_default_active_minus1 = bs.getGolombU();
  ppps -> num_ref_idx_l1_default_active_minus1 = bs.getGolombU();
  ppps -> init_qp_minus26  = bs.getGolombS();
  ppps -> constrained_intra_pred_flag = bs.getBits(1);
  ppps -> transform_skip_enabled_flag = bs.getBits(1);
  ppps -> cu_qp_delta_enabled_flag = bs.getBits(1);

  if(ppps -> cu_qp_delta_enabled_flag)
    ppps -> diff_cu_qp_delta_depth = bs.getGolombU();
  else
    ppps -> diff_cu_qp_delta_depth = 0;

  ppps -> pps_cb_qp_offset = bs.getGolombS();
  ppps -> pps_cr_qp_offset = bs.getGolombS();
  ppps -> pps_slice_chroma_qp_offsets_present_flag = bs.getBits(1);
  ppps -> weighted_pred_flag = bs.getBits(1);
  ppps -> weighted_bipred_flag = bs.getBits(1);
  ppps -> transquant_bypass_enabled_flag = bs.getBits(1);
  ppps -> tiles_enabled_flag = bs.getBits(1);
  ppps -> entropy_coding_sync_enabled_flag = bs.getBits(1);

  if(ppps -> tiles_enabled_flag)
  {
    ppps -> num_tile_columns_minus1 = bs.getGolombU();
    ppps -> num_tile_rows_minus1 = bs.getGolombU();
    ppps -> uniform_spacing_flag = bs.getBits(1);

    if(!ppps -> uniform_spacing_flag)
    {
      ppps -> column_width_minus1.resize(ppps -> num_tile_columns_minus1);
      for(std::size_t i=0; i<ppps -> num_tile_columns_minus1; i++)
        ppps -> column_width_minus1[i] = bs.getGolombU();

      ppps -> row_height_minus1.resize(ppps -> num_tile_rows_minus1);
      for(std::size_t i=0; i<ppps -> num_tile_rows_minus1; i++)
        ppps -> row_height_minus1[i] = bs.getGolombU();
    }
    ppps -> loop_filter_across_tiles_enabled_flag = bs.getBits(1);
  }
  else
  {
    ppps -> num_tile_columns_minus1 = 0;
    ppps -> num_tile_rows_minus1 = 0;
    ppps -> uniform_spacing_flag = 1;
    ppps -> loop_filter_across_tiles_enabled_flag = 1;
  }

  ppps -> pps_loop_filter_across_slices_enabled_flag = bs.getBits(1);
  ppps -> deblocking_filter_control_present_flag = bs.getBits(1);

  if(ppps -> deblocking_filter_control_present_flag)
  {
    ppps -> deblocking_filter_override_enabled_flag = bs.getBits(1);
    ppps -> pps_deblocking_filter_disabled_flag = bs.getBits(1);

    if(!ppps -> pps_deblocking_filter_disabled_flag)
    {
      ppps -> pps_beta_offset_div2 = bs.getGolombS();
      ppps -> pps_tc_offset_div2 = bs.getGolombS();
    }
    else
    {
      ppps -> pps_beta_offset_div2 = 0;
      ppps -> pps_tc_offset_div2 = 0;
    }
  }
  else
  {
    ppps -> deblocking_filter_override_enabled_flag = 0;
    ppps -> pps_deblocking_filter_disabled_flag = 0;
  }

  ppps -> pps_scaling_list_data_present_flag = bs.getBits(1);
  if(ppps -> pps_scaling_list_data_present_flag)
  {
    ppps -> scaling_list_data = processScalingListData(bs);
  }

  ppps -> lists_modification_present_flag = bs.getBits(1);
  ppps -> log2_parallel_merge_level_minus2 = bs.getGolombU();
  ppps -> slice_segment_header_extension_present_flag = bs.getBits(1);
  ppps -> pps_extension_flag = bs.getBits(1);
}



HrdParameters HevcParserImpl::processHrdParameters(uint8_t commonInfPresentFlag, std::size_t maxNumSubLayersMinus1, BitstreamReader &bs)
{
  HrdParameters hrd;

  hrd.toDefault();

  hrd.nal_hrd_parameters_present_flag = 0;
  hrd.vcl_hrd_parameters_present_flag = 0;
  hrd.sub_pic_hrd_params_present_flag = 0;
  hrd.sub_pic_cpb_params_in_pic_timing_sei_flag = 0;
  if(commonInfPresentFlag)
  {
    hrd.nal_hrd_parameters_present_flag = bs.getBits(1);
    hrd.vcl_hrd_parameters_present_flag = bs.getBits(1);

    if(hrd.nal_hrd_parameters_present_flag || hrd.vcl_hrd_parameters_present_flag)
    {
      hrd.sub_pic_hrd_params_present_flag = bs.getBits(1);
      if(hrd.sub_pic_hrd_params_present_flag)
      {
        hrd.tick_divisor_minus2 = bs.getBits(8);
        hrd.du_cpb_removal_delay_increment_length_minus1 = bs.getBits(5);
        hrd.sub_pic_cpb_params_in_pic_timing_sei_flag = bs.getBits(1);
        hrd.dpb_output_delay_du_length_minus1 = bs.getBits(5);
      }
      hrd.bit_rate_scale = bs.getBits(4);
      hrd.cpb_size_scale = bs.getBits(4);

      if(hrd.sub_pic_hrd_params_present_flag)
        hrd.cpb_size_du_scale = bs.getBits(4);

      hrd.initial_cpb_removal_delay_length_minus1 = bs.getBits(5);
      hrd.au_cpb_removal_delay_length_minus1 = bs.getBits(5);
      hrd.dpb_output_delay_length_minus1 = bs.getBits(5);
    }
  }

  hrd.fixed_pic_rate_general_flag.resize(maxNumSubLayersMinus1 + 1);
  hrd.fixed_pic_rate_within_cvs_flag.resize(maxNumSubLayersMinus1 + 1);
  hrd.elemental_duration_in_tc_minus1.resize(maxNumSubLayersMinus1 + 1);
  hrd.low_delay_hrd_flag.resize(maxNumSubLayersMinus1 + 1, 0);
  hrd.cpb_cnt_minus1.resize(maxNumSubLayersMinus1 + 1, 0);

  if(hrd.nal_hrd_parameters_present_flag)
    hrd.nal_sub_layer_hrd_parameters.resize(maxNumSubLayersMinus1 + 1);
  if(hrd.vcl_hrd_parameters_present_flag)
    hrd.vcl_sub_layer_hrd_parameters.resize(maxNumSubLayersMinus1 + 1);

  for(std::size_t i = 0; i <= maxNumSubLayersMinus1; i++ )
  {
    hrd.fixed_pic_rate_general_flag[i] = bs.getBits(1);

    if(hrd.fixed_pic_rate_general_flag[i])
      hrd.fixed_pic_rate_within_cvs_flag[i] = 1;

    if(!hrd.fixed_pic_rate_general_flag[i])
       hrd.fixed_pic_rate_within_cvs_flag[i] = bs.getBits(1);

    if(hrd.fixed_pic_rate_within_cvs_flag[i])
      hrd.elemental_duration_in_tc_minus1[i] = bs.getGolombU();
    else
      hrd.low_delay_hrd_flag[i] = bs.getBits(1);

    if(!hrd.low_delay_hrd_flag[i])
      hrd.cpb_cnt_minus1[i] = bs.getGolombU();

    if(hrd.nal_hrd_parameters_present_flag)
      hrd.nal_sub_layer_hrd_parameters[i] = processSubLayerHrdParameters(hrd.sub_pic_hrd_params_present_flag, hrd.cpb_cnt_minus1[i], bs);
    if(hrd.vcl_hrd_parameters_present_flag)
      hrd.vcl_sub_layer_hrd_parameters[i] = processSubLayerHrdParameters(hrd.sub_pic_hrd_params_present_flag, hrd.cpb_cnt_minus1[i], bs);
  }

  return hrd;
}


SubLayerHrdParameters HevcParserImpl::processSubLayerHrdParameters(uint8_t sub_pic_hrd_params_present_flag, std::size_t CpbCnt, BitstreamReader &bs)
{
  SubLayerHrdParameters slhrd;

  slhrd.toDefault();
  slhrd.bit_rate_value_minus1.resize(CpbCnt + 1);
  slhrd.cpb_size_value_minus1.resize(CpbCnt + 1);
  slhrd.cpb_size_du_value_minus1.resize(CpbCnt + 1);
  slhrd.bit_rate_du_value_minus1.resize(CpbCnt + 1);
  slhrd.cbr_flag.resize(CpbCnt + 1);

  for(std::size_t i=0; i<=CpbCnt; i++)
  {
    slhrd.bit_rate_value_minus1[i] = bs.getGolombU();
    slhrd.cpb_size_value_minus1[i] = bs.getGolombU();

    if(sub_pic_hrd_params_present_flag)
    {
      slhrd.cpb_size_du_value_minus1[i] = bs.getGolombU();
      slhrd.bit_rate_du_value_minus1[i] = bs.getGolombU();
    }

    slhrd.cbr_flag[i] = bs.getBits(1);
  }

  return slhrd;
}



ShortTermRefPicSet HevcParserImpl::processShortTermRefPicSet(std::size_t stRpsIdx, std::size_t num_short_term_ref_pic_sets, const std::vector<ShortTermRefPicSet> &refPicSets, std::shared_ptr<SPS> psps, BitstreamReader &bs, const Parser::Info &info)
{
  ShortTermRefPicSet rpset;

  rpset.toDefault();

  rpset.inter_ref_pic_set_prediction_flag = 0;
  rpset.delta_idx_minus1 = 0;
  if(stRpsIdx)
  {
    rpset.inter_ref_pic_set_prediction_flag = bs.getBits(1);
  }

  if(rpset.inter_ref_pic_set_prediction_flag)
  {
    if(stRpsIdx == num_short_term_ref_pic_sets)
      rpset.delta_idx_minus1 = bs.getGolombU();

    rpset.delta_rps_sign = bs.getBits(1);
    rpset.abs_delta_rps_minus1 = bs.getGolombU();

    std::size_t RefRpsIdx = stRpsIdx - (rpset.delta_idx_minus1 + 1);
    std::size_t NumDeltaPocs = 0;

    if(refPicSets[RefRpsIdx].inter_ref_pic_set_prediction_flag)
    {
      for(std::size_t i=0; i<refPicSets[RefRpsIdx].used_by_curr_pic_flag.size(); i++)
        if(refPicSets[RefRpsIdx].used_by_curr_pic_flag[i] || refPicSets[RefRpsIdx].use_delta_flag[i])
          NumDeltaPocs++;
    }
    else
      NumDeltaPocs = refPicSets[RefRpsIdx].num_negative_pics + refPicSets[RefRpsIdx].num_positive_pics;

    rpset.used_by_curr_pic_flag.resize(NumDeltaPocs + 1);
    rpset.use_delta_flag.resize(NumDeltaPocs + 1, 1);

    for(std::size_t i=0; i<=NumDeltaPocs; i++ )
    {
      rpset.used_by_curr_pic_flag[i] = bs.getBits(1);
      if(!rpset.used_by_curr_pic_flag[i])
        rpset.use_delta_flag[i] = bs.getBits(1);
    }
  }
  else
  {
    rpset.num_negative_pics = bs.getGolombU();
    rpset.num_positive_pics = bs.getGolombU();

    //F.7.3.2.2.1: a multilayer extension SPS carries no sub-layer ordering info, so the buffering checks are not applicable
    if(!psps -> multi_layer_ext_sps_flag && rpset.num_negative_pics > psps -> sps_max_dec_pic_buffering_minus1[psps -> sps_max_sub_layers_minus1])
    {
      onWarning("ShortTermRefPicSet: num_negative_pics > sps_max_dec_pic_buffering_minus1", &info, Parser::OUT_OF_RANGE);
      return rpset;
    }

    if(!psps -> multi_layer_ext_sps_flag && rpset.num_positive_pics > psps -> sps_max_dec_pic_buffering_minus1[psps -> sps_max_sub_layers_minus1])
    {
      onWarning("ShortTermRefPicSet: num_positive_pics > sps_max_dec_pic_buffering_minus1", &info, Parser::OUT_OF_RANGE);
      return rpset;
    }

    rpset.delta_poc_s0_minus1.resize(rpset.num_negative_pics);
    rpset.used_by_curr_pic_s0_flag.resize(rpset.num_negative_pics);

    for(std::size_t i=0; i<rpset.num_negative_pics; i++)
    {
      rpset.delta_poc_s0_minus1[i] = bs.getGolombU();
      rpset.used_by_curr_pic_s0_flag[i] = bs.getBits(1);
    }

    rpset.delta_poc_s1_minus1.resize(rpset.num_positive_pics);
    rpset.used_by_curr_pic_s1_flag.resize(rpset.num_positive_pics);
    for(std::size_t i=0; i<rpset.num_positive_pics; i++)
    {
      rpset.delta_poc_s1_minus1[i] = bs.getGolombU();
      rpset.used_by_curr_pic_s1_flag[i] = bs.getBits(1);
    }

  }

  return rpset;
}


VuiParameters HevcParserImpl::processVuiParameters(std::size_t sps_max_sub_layers_minus1, BitstreamReader &bs)
{
  VuiParameters vui;

  vui.toDefault();

  vui.aspect_ratio_idc = 0;
  vui.sar_width = 0;
  vui.sar_height = 0;


  vui.aspect_ratio_info_present_flag = bs.getBits(1);

  if(vui.aspect_ratio_info_present_flag)
  {
    vui.aspect_ratio_idc = bs.getBits(8);

    if(vui.aspect_ratio_idc == 255) //EXTENDED_SAR
    {
      vui.sar_width = bs.getBits(16);
      vui.sar_height = bs.getBits(16);
    }
  }


  vui.overscan_info_present_flag = bs.getBits(1);
  if(vui.overscan_info_present_flag)
    vui.overscan_appropriate_flag = bs.getBits(1);

  vui.video_format = 5;
  vui.video_full_range_flag = 0;
  vui.colour_primaries = 2;
  vui.transfer_characteristics = 2;
  vui.matrix_coeffs = 2;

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
      vui.matrix_coeffs = bs.getBits(8);
    }

  }

  vui.chroma_sample_loc_type_top_field = 0;
  vui.chroma_sample_loc_type_bottom_field = 0;

  vui.chroma_loc_info_present_flag = bs.getBits(1);
  if(vui.chroma_loc_info_present_flag)
  {
    vui.chroma_sample_loc_type_top_field = bs.getGolombU();
    vui.chroma_sample_loc_type_bottom_field = bs.getGolombU();
  }


  vui.neutral_chroma_indication_flag = bs.getBits(1);
  vui.field_seq_flag = bs.getBits(1);
  vui.frame_field_info_present_flag = bs.getBits(1);
  vui.default_display_window_flag = bs.getBits(1);

  vui.def_disp_win_left_offset = 0;
  vui.def_disp_win_right_offset = 0;
  vui.def_disp_win_right_offset = 0;
  vui.def_disp_win_bottom_offset = 0;

  if(vui.default_display_window_flag)
  {
    vui.def_disp_win_left_offset = bs.getGolombU();
    vui.def_disp_win_right_offset = bs.getGolombU();
    vui.def_disp_win_top_offset = bs.getGolombU();
    vui.def_disp_win_bottom_offset = bs.getGolombU();
  }

  vui.vui_timing_info_present_flag = bs.getBits(1);

  if(vui.vui_timing_info_present_flag)
  {
    vui.vui_num_units_in_tick = bs.getBits(32);
    vui.vui_time_scale = bs.getBits(32);
    vui.vui_poc_proportional_to_timing_flag = bs.getBits(1);

    if(vui.vui_poc_proportional_to_timing_flag)
      vui.vui_num_ticks_poc_diff_one_minus1 = bs.getGolombU();

    vui.vui_hrd_parameters_present_flag = bs.getBits(1);

    if(vui.vui_hrd_parameters_present_flag)
      vui.hrd_parameters = processHrdParameters(1, sps_max_sub_layers_minus1, bs);
  }

  vui.bitstream_restriction_flag = bs.getBits(1);

  if(vui.bitstream_restriction_flag)
  {
    vui.tiles_fixed_structure_flag = bs.getBits(1);
    vui.motion_vectors_over_pic_boundaries_flag = bs.getBits(1);
    vui.restricted_ref_pic_lists_flag = bs.getBits(1);

    vui.min_spatial_segmentation_idc = bs.getGolombU();
    vui.max_bytes_per_pic_denom = bs.getGolombU();
    vui.max_bits_per_min_cu_denom = bs.getGolombU();
    vui.log2_max_mv_length_horizontal = bs.getGolombU();
    vui.log2_max_mv_length_vertical = bs.getGolombU();
  }

  return vui;
}


ScalingListData HevcParserImpl::processScalingListData(BitstreamReader &bs)
{
  ScalingListData sc;

  sc.scaling_list_pred_mode_flag.resize(4);
  sc.scaling_list_pred_matrix_id_delta.resize(4);
  sc.scaling_list_dc_coef_minus8.resize(2);
  sc.scaling_list_delta_coef.resize(4);

  for(std::size_t sizeId = 0; sizeId < 4; sizeId++)
  {
    if(sizeId == 3)
    {
      sc.scaling_list_pred_mode_flag[sizeId].resize(2);
      sc.scaling_list_pred_matrix_id_delta[sizeId].resize(2);
      sc.scaling_list_dc_coef_minus8[sizeId-2].resize(2);
      sc.scaling_list_delta_coef[sizeId].resize(2);
    }
    else
    {
      sc.scaling_list_pred_mode_flag[sizeId].resize(6);
      sc.scaling_list_pred_matrix_id_delta[sizeId].resize(6);
      sc.scaling_list_delta_coef[sizeId].resize(6);
      if(sizeId >= 2)
        sc.scaling_list_dc_coef_minus8[sizeId-2].resize(6);
    }

    for(std::size_t matrixId = 0; matrixId<((sizeId == 3)?2:6); matrixId++)
    {
      sc.scaling_list_pred_mode_flag[sizeId][matrixId] = bs.getBits(1);
      if(!sc.scaling_list_pred_mode_flag[sizeId][matrixId])
        sc.scaling_list_pred_matrix_id_delta[sizeId][matrixId] = bs.getGolombU();
      else
      {
        std::size_t nextCoef = 8;
        std::size_t coefNum = std::min(64, (1 << (4 + (sizeId << 1))));
        if(sizeId > 1)
          sc.scaling_list_dc_coef_minus8[sizeId-2][matrixId] = bs.getGolombS();

        sc.scaling_list_delta_coef[sizeId][matrixId].resize(coefNum);
        for(std::size_t i = 0; i < coefNum; i++)
          sc.scaling_list_delta_coef[sizeId][matrixId][i] = bs.getGolombS();
      }
    }
  }

  return sc;
}


RefPicListModification HevcParserImpl::processRefPicListModification(BitstreamReader &bs, std::shared_ptr<Slice> pslice)
{
  RefPicListModification res;
  res.toDefault();


  if(!m_ppsMap[pslice -> slice_pic_parameter_set_id])
  {
    assert(0);
    return res;
  }

  int32_t spsId = m_ppsMap[pslice -> slice_pic_parameter_set_id] -> pps_seq_parameter_set_id;

  if(!m_spsMap[spsId])
  {
    assert(0);
    return res;
  }

  std::size_t numPocTotalCurr = calcNumPocTotalCurr(pslice, m_spsMap[spsId]);
  int32_t listSize = HEVC::log2(numPocTotalCurr);

  if((1 << listSize) < numPocTotalCurr)
    listSize++;


  res.ref_pic_list_modification_flag_l0 = bs.getBits(1);

  if(res.ref_pic_list_modification_flag_l0)
  {
    res.list_entry_l0.resize(pslice -> num_ref_idx_l0_active_minus1);

    for(std::size_t i=0; i<pslice -> num_ref_idx_l0_active_minus1; i++)
      res.list_entry_l0[i] = bs.getBits(listSize);
  }

  res.ref_pic_list_modification_flag_l1 = bs.getBits(1);

  if(res.ref_pic_list_modification_flag_l1)
  {
    res.list_entry_l1.resize(pslice -> num_ref_idx_l1_active_minus1);

    for(std::size_t i=0; i<pslice -> num_ref_idx_l1_active_minus1; i++)
      res.list_entry_l1[i] = bs.getBits(listSize);
  }

  return res;
}



PredWeightTable HevcParserImpl::processPredWeightTable(BitstreamReader &bs, std::shared_ptr<Slice> pslice)
{
  PredWeightTable pwt;
  pwt.toDefault();

  std::shared_ptr<PPS> ppps = m_ppsMap[pslice -> slice_pic_parameter_set_id];
  if(!ppps)
    return pwt;

  std::shared_ptr<SPS> psps = m_spsMap[ppps -> pps_seq_parameter_set_id];

  if(!psps)
    return pwt;

  pwt.luma_log2_weight_denom = bs.getGolombU();
  if(psps -> chroma_format_idc != 0)
    pwt.delta_chroma_log2_weight_denom = bs.getGolombS();

  pwt.luma_weight_l0_flag.resize(pslice -> num_ref_idx_l0_active_minus1 + 1);

  for(std::size_t i=0; i<=pslice -> num_ref_idx_l0_active_minus1; i++)
    pwt.luma_weight_l0_flag[i] = bs.getBits(1);

  pwt.chroma_weight_l0_flag.resize(pslice -> num_ref_idx_l0_active_minus1 + 1, 0);

  if(psps -> chroma_format_idc != 0)
  {
    for(std::size_t i=0; i<=pslice -> num_ref_idx_l0_active_minus1; i++)
      pwt.chroma_weight_l0_flag[i] = bs.getBits(1);
  }

  pwt.delta_luma_weight_l0.resize(pslice -> num_ref_idx_l0_active_minus1 + 1);
  pwt.luma_offset_l0.resize(pslice -> num_ref_idx_l0_active_minus1 + 1);

  pwt.delta_chroma_weight_l0.resize(pslice -> num_ref_idx_l0_active_minus1 + 1);
  pwt.delta_chroma_offset_l0.resize(pslice -> num_ref_idx_l0_active_minus1 + 1);

  for(std::size_t i=0; i<=pslice -> num_ref_idx_l0_active_minus1; i++)
  {
    if(pwt.luma_weight_l0_flag[i])
    {
      pwt.delta_luma_weight_l0[i] = bs.getGolombS();
      pwt.luma_offset_l0[i] = bs.getGolombS();
    }
    if(pwt.chroma_weight_l0_flag[i])
    {
      for(std::size_t j=0; j<2; j++)
      {
        pwt.delta_chroma_weight_l0[i][j] = bs.getGolombS();
        pwt.delta_chroma_offset_l0[i][j] = bs.getGolombS();
      }
    }
  }

  if(pslice -> slice_type == SLICE_B)
  {
    pwt.luma_weight_l1_flag.resize(pslice -> num_ref_idx_l1_active_minus1 + 1);

    for(std::size_t i=0; i<=pslice -> num_ref_idx_l1_active_minus1; i++)
      pwt.luma_weight_l1_flag[i] = bs.getBits(1);

    pwt.chroma_weight_l1_flag.resize(pslice -> num_ref_idx_l1_active_minus1 + 1, 0);

    if(psps -> chroma_format_idc != 0)
    {
      for(std::size_t i=0; i<=pslice -> num_ref_idx_l1_active_minus1; i++)
        pwt.chroma_weight_l1_flag[i] = bs.getBits(1);
    }

    pwt.delta_luma_weight_l1.resize(pslice -> num_ref_idx_l1_active_minus1 + 1);
    pwt.luma_offset_l1.resize(pslice -> num_ref_idx_l1_active_minus1 + 1);
    pwt.delta_chroma_weight_l1.resize(pslice -> num_ref_idx_l1_active_minus1 + 1);
    pwt.delta_chroma_offset_l1.resize(pslice -> num_ref_idx_l1_active_minus1 + 1);

    for(std::size_t i=0; i<=pslice -> num_ref_idx_l1_active_minus1; i++)
    {
      if(pwt.luma_weight_l1_flag[i])
      {
        pwt.delta_luma_weight_l1[i] = bs.getGolombS();
        pwt.luma_offset_l1[i] = bs.getGolombS();
      }
      if(pwt.chroma_weight_l1_flag[i])
      {
        for(std::size_t j=0; j<2; j++)
        {
          pwt.delta_chroma_weight_l1[i][j] = bs.getGolombS();
          pwt.delta_chroma_offset_l1[i][j] = bs.getGolombS();
        }
      }
    }
  }
  return pwt;
}


void HevcParserImpl::processDecodedPictureHash(std::shared_ptr<DecodedPictureHash> pdecPicHash, BitstreamReader &bs)
{
  if(!m_lastSlice)
    return;

  std::shared_ptr<PPS> ppps = m_ppsMap[m_lastSlice -> slice_pic_parameter_set_id];
  if(!ppps)
    return;

  int32_t spsId = ppps -> pps_seq_parameter_set_id;

  std::shared_ptr<SPS> psps = m_spsMap[spsId];

  if(!psps)
    return;

  pdecPicHash -> hash_type = bs.getBits(8);

  std::size_t cnt = psps -> chroma_format_idc == 0 ? 1:3;

  if(pdecPicHash -> hash_type == 0)
    pdecPicHash -> picture_md5.resize(cnt);
  else if(pdecPicHash -> hash_type == 1 )
    pdecPicHash -> picture_crc.resize(cnt);
  else if(pdecPicHash -> hash_type == 2 )
    pdecPicHash -> picture_checksum.resize(cnt);


  for(std::size_t i=0; i<cnt; i++)
  {
    if(pdecPicHash -> hash_type == 0)
    {
      for(std::size_t j=0; j<16; j++)
        pdecPicHash -> picture_md5[i][j] = bs.getBits(8);
    }
    else if(pdecPicHash -> hash_type == 1 )
      pdecPicHash -> picture_crc[i] = bs.getBits(16);
    else if(pdecPicHash -> hash_type == 2 )
      pdecPicHash -> picture_checksum[i] = bs.getBits(32);
  }
}

void HevcParserImpl::processMasteringDisplayInfo(std::shared_ptr<MasteringDisplayInfo> pcolourVolume, BitstreamReader &bs)
{
  for (uint32_t i = 0; i < 3; i++)
  {
    pcolourVolume -> display_primary_x[i] = bs.getBits(16);
    pcolourVolume -> display_primary_y[i] = bs.getBits(16);
  }

  pcolourVolume -> white_point_x = bs.getBits(16);
  pcolourVolume -> white_point_y =  bs.getBits(16);

  pcolourVolume -> max_display_mastering_luminance = bs.getBits(32);
  pcolourVolume -> min_display_mastering_luminance = bs.getBits(32);
}


void HevcParserImpl::processActiveParameterSets(std::shared_ptr<ActiveParameterSets> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> active_video_parameter_set_id = bs.getBits(4);
  pSeiPayload -> self_contained_cvs_flag = bs.getBits(1);
  pSeiPayload -> no_parameter_set_update_flag = bs.getBits(1);
  pSeiPayload -> num_sps_ids_minus1 = bs.getGolombU();

  pSeiPayload -> active_seq_parameter_set_id.resize(pSeiPayload -> num_sps_ids_minus1 + 1);

  for(uint32_t i = 0; i <= pSeiPayload -> num_sps_ids_minus1; i++)
    pSeiPayload -> active_seq_parameter_set_id[i] = bs.getGolombU();
}

void HevcParserImpl::processUserDataUnregistered(std::shared_ptr<UserDataUnregistered> pSeiPayload, BitstreamReader &bs, std::size_t payloadSize)
{
  if(payloadSize < 16)
    return;

  for(std::size_t i=0; i<16; i++)
    pSeiPayload -> uuid_iso_iec_11578[i] = bs.getBits(8);

  pSeiPayload -> user_data_payload_byte.resize(payloadSize - 16);
  for(std::size_t i=16; i<payloadSize; i++)
    pSeiPayload -> user_data_payload_byte[i-16] = bs.getBits(8);
}

void HevcParserImpl::processBufferingPeriod(std::shared_ptr<BufferingPeriod> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> bp_seq_parameter_set_id = bs.getGolombU();

  std::shared_ptr<SPS> psps = m_spsMap[pSeiPayload -> bp_seq_parameter_set_id];

  if(!psps)
    return;
  if(!psps->vui_parameters.hrd_parameters.sub_pic_hrd_params_present_flag)
    pSeiPayload -> irap_cpb_params_present_flag = bs.getBits(1);

  if(pSeiPayload -> irap_cpb_params_present_flag)
  {
    pSeiPayload -> cpb_delay_offset = bs.getBits(psps->vui_parameters.hrd_parameters.au_cpb_removal_delay_length_minus1 + 1);
    pSeiPayload -> dpb_delay_offset = bs.getBits(psps->vui_parameters.hrd_parameters.dpb_output_delay_length_minus1 + 1);
  }

  pSeiPayload -> concatenation_flag = bs.getBits(1);
  pSeiPayload -> au_cpb_removal_delay_delta_minus1 = bs.getBits(psps->vui_parameters.hrd_parameters.au_cpb_removal_delay_length_minus1 + 1);

  bool NalHrdBpPresentFlag = psps->vui_parameters.hrd_parameters.nal_hrd_parameters_present_flag;
  if(NalHrdBpPresentFlag)
  {
    std::size_t CpbCnt = psps->vui_parameters.hrd_parameters.cpb_cnt_minus1[0];
    pSeiPayload -> nal_initial_cpb_removal_delay.resize(CpbCnt + 1);
    pSeiPayload -> nal_initial_cpb_removal_offset.resize(CpbCnt + 1);
    pSeiPayload -> nal_initial_alt_cpb_removal_delay.resize(CpbCnt + 1);
    pSeiPayload -> nal_initial_alt_cpb_removal_offset.resize(CpbCnt + 1);
    for(std::size_t i=0; i<= CpbCnt; i++)
    {
      pSeiPayload -> nal_initial_cpb_removal_delay[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
      pSeiPayload -> nal_initial_cpb_removal_offset[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);

      if(psps->vui_parameters.hrd_parameters.sub_pic_hrd_params_present_flag || pSeiPayload->irap_cpb_params_present_flag)
      {
        pSeiPayload -> nal_initial_alt_cpb_removal_delay[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
        pSeiPayload -> nal_initial_alt_cpb_removal_offset[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
      }
    }
  }

  bool VclHrdBpPresentFlag = psps->vui_parameters.hrd_parameters.vcl_hrd_parameters_present_flag;
  if(VclHrdBpPresentFlag)
  {
    std::size_t CpbCnt = psps->vui_parameters.hrd_parameters.cpb_cnt_minus1[0];

    pSeiPayload -> vcl_initial_cpb_removal_delay.resize(CpbCnt + 1);
    pSeiPayload -> vcl_initial_cpb_removal_offset.resize(CpbCnt + 1);
    pSeiPayload -> vcl_initial_alt_cpb_removal_delay.resize(CpbCnt + 1);
    pSeiPayload -> vcl_initial_alt_cpb_removal_offset.resize(CpbCnt + 1);

    for(std::size_t i=0; i<= CpbCnt; i++)
    {
      pSeiPayload -> vcl_initial_cpb_removal_delay[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
      pSeiPayload -> vcl_initial_cpb_removal_offset[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);

      if(psps->vui_parameters.hrd_parameters.sub_pic_hrd_params_present_flag || pSeiPayload->irap_cpb_params_present_flag)
      {
        pSeiPayload -> vcl_initial_alt_cpb_removal_delay[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
        pSeiPayload -> vcl_initial_alt_cpb_removal_offset[i] = bs.getBits(psps->vui_parameters.hrd_parameters.initial_cpb_removal_delay_length_minus1 + 1);
      }
    }
  }
}


void HevcParserImpl::processPicTiming(std::shared_ptr<PicTiming> pSeiPayload, BitstreamReader &bs)
{
  std::shared_ptr<SPS> psps;

  if(m_spsMap.size())
    psps = m_spsMap.begin() -> second;

  if(!psps)
    return;

  if(psps->vui_parameters.frame_field_info_present_flag)
  {
    pSeiPayload -> pic_struct = bs.getBits(4);
    pSeiPayload -> source_scan_type = bs.getBits(2);
    pSeiPayload -> duplicate_flag = bs.getBits(1);
  }

  bool CpbDpbDelaysPresentFlag = psps->vui_parameters.hrd_parameters.nal_hrd_parameters_present_flag ||
                                  psps->vui_parameters.hrd_parameters.vcl_hrd_parameters_present_flag;

  if(CpbDpbDelaysPresentFlag)
  {
    pSeiPayload -> au_cpb_removal_delay_minus1 = bs.getBits(psps->vui_parameters.hrd_parameters.au_cpb_removal_delay_length_minus1 + 1);
    pSeiPayload -> pic_dpb_output_delay = bs.getBits(psps->vui_parameters.hrd_parameters.dpb_output_delay_length_minus1 + 1);

    if(psps->vui_parameters.hrd_parameters.sub_pic_hrd_params_present_flag)
    {
      pSeiPayload -> pic_dpb_output_du_delay = bs.getBits(psps->vui_parameters.hrd_parameters.dpb_output_delay_du_length_minus1 + 1);
    }

    if(psps->vui_parameters.hrd_parameters.sub_pic_hrd_params_present_flag &&
        psps->vui_parameters.hrd_parameters.sub_pic_cpb_params_in_pic_timing_sei_flag)
    {
      pSeiPayload -> num_decoding_units_minus1 = bs.getGolombU();
      pSeiPayload -> du_common_cpb_removal_delay_flag = bs.getBits(1);

      if(pSeiPayload -> du_common_cpb_removal_delay_flag)
        pSeiPayload -> du_common_cpb_removal_delay_increment_minus1 = bs.getBits(psps->vui_parameters.hrd_parameters.du_cpb_removal_delay_increment_length_minus1 + 1);

      pSeiPayload -> num_nalus_in_du_minus1.resize(pSeiPayload -> num_decoding_units_minus1 + 1);
      pSeiPayload -> du_cpb_removal_delay_increment_minus1.resize(pSeiPayload -> num_decoding_units_minus1 + 1);

      for(std::size_t i=0; i<=pSeiPayload -> num_decoding_units_minus1; i++)
      {
        pSeiPayload -> num_nalus_in_du_minus1[i] = bs.getGolombU();

        if(!pSeiPayload -> du_common_cpb_removal_delay_flag && i<pSeiPayload -> num_decoding_units_minus1)
        {
          pSeiPayload -> du_cpb_removal_delay_increment_minus1[i] = bs.getBits(psps->vui_parameters.hrd_parameters.du_cpb_removal_delay_increment_length_minus1 + 1);
        }
      }
    }
  }
}


void HevcParserImpl::processRecoveryPoint(std::shared_ptr<RecoveryPoint> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> recovery_poc_cnt = bs.getGolombS();
  pSeiPayload -> exact_match_flag = bs.getBits(1);
  pSeiPayload -> broken_link_flag = bs.getBits(1);
}

void HevcParserImpl::processContentLightLevelInfo(std::shared_ptr<ContentLightLevelInfo> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> max_content_light_level = bs.getBits(16);
  pSeiPayload -> max_pic_average_light_level = bs.getBits(16);
}

void HevcParserImpl::processAlternativeTransferCharacteristics(std::shared_ptr<AlternativeTransferCharacteristics> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> alternative_transfer_characteristics = bs.getBits(8);
}

void HevcParserImpl::processFramePacking(std::shared_ptr<FramePacking> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> frame_packing_arrangement_id = bs.getGolombU();
  pSeiPayload -> frame_packing_arrangement_cancel_flag = bs.getBits(1);

  if(!pSeiPayload -> frame_packing_arrangement_cancel_flag)
  {
    pSeiPayload -> frame_packing_arrangement_type = bs.getBits(7);
    pSeiPayload -> quincunx_sampling_flag = bs.getBits(1);
    pSeiPayload -> content_interpretation_type = bs.getBits(6);
    pSeiPayload -> spatial_flipping_flag = bs.getBits(1);
    pSeiPayload -> frame0_flipped_flag = bs.getBits(1);
    pSeiPayload -> field_views_flag = bs.getBits(1);
    pSeiPayload -> current_frame_is_frame0_flag = bs.getBits(1);
    pSeiPayload -> frame0_self_contained_flag = bs.getBits(1);
    pSeiPayload -> frame1_self_contained_flag = bs.getBits(1);

    if(!pSeiPayload -> quincunx_sampling_flag && pSeiPayload -> frame_packing_arrangement_type != 5)
    {
      pSeiPayload -> frame0_grid_position_x = bs.getBits(4);
      pSeiPayload -> frame0_grid_position_y = bs.getBits(4);
      pSeiPayload -> frame1_grid_position_x = bs.getBits(4);
      pSeiPayload -> frame1_grid_position_y = bs.getBits(4);


    }
    pSeiPayload -> frame_packing_arrangement_reserved_byte = bs.getBits(8);
    pSeiPayload -> frame_packing_arrangement_persistence_flag = bs.getBits(1);
  }

  pSeiPayload -> upsampled_aspect_ratio_flag = bs.getBits(1);
}

void HevcParserImpl::processDisplayOrientation(std::shared_ptr<DisplayOrientation> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> display_orientation_cancel_flag = bs.getBits(1);
  if(!pSeiPayload -> display_orientation_cancel_flag)
  {
    pSeiPayload -> hor_flip = bs.getBits(1);
    pSeiPayload -> ver_flip = bs.getBits(1);
    pSeiPayload -> anticlockwise_rotation = bs.getBits(16);
    pSeiPayload -> display_orientation_persistence_flag = bs.getBits(1);
  }
}


void HevcParserImpl::processToneMapping(std::shared_ptr<ToneMapping> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> tone_map_id = bs.getGolombU();
  pSeiPayload -> tone_map_cancel_flag = bs.getBits(1);

  if(!pSeiPayload -> tone_map_cancel_flag)
  {
    pSeiPayload -> tone_map_persistence_flag = bs.getBits(1);
    pSeiPayload -> coded_data_bit_depth = bs.getBits(8);
    pSeiPayload -> target_bit_depth = bs.getBits(8);
    pSeiPayload -> tone_map_model_id = bs.getGolombU();

    if(pSeiPayload -> tone_map_model_id == 0)
    {
      pSeiPayload -> min_value = bs.getBits(32);
      pSeiPayload -> max_value = bs.getBits(32);
    }
    else if(pSeiPayload -> tone_map_model_id == 1)
    {
      pSeiPayload -> sigmoid_midpoint = bs.getBits(32);
      pSeiPayload -> sigmoid_width = bs.getBits(32);
    }
    else if(pSeiPayload -> tone_map_model_id == 2)
    {
      std::size_t start_of_coded_interval_length = ((pSeiPayload->coded_data_bit_depth + 7)>>3)<<3;

      pSeiPayload -> start_of_coded_interval.resize(1 << pSeiPayload->target_bit_depth);
      for(std::size_t i = 0; i<(1 << pSeiPayload->target_bit_depth); i++)
      {
        pSeiPayload -> start_of_coded_interval[i] = bs.getBits(start_of_coded_interval_length);
      }
    }
    else if(pSeiPayload -> tone_map_model_id == 3)
    {
      pSeiPayload -> num_pivots = bs.getBits(16);

      pSeiPayload -> coded_pivot_value.resize(pSeiPayload -> num_pivots);
      pSeiPayload -> target_pivot_value.resize(pSeiPayload -> num_pivots);

      std::size_t length = ((pSeiPayload->coded_data_bit_depth + 7)>>3)<<3;

      for(std::size_t i=0; i<pSeiPayload -> num_pivots; i++)
      {
        pSeiPayload -> coded_pivot_value[i] = bs.getBits(length);
        pSeiPayload -> target_pivot_value[i] = bs.getBits(length);
      }

    }
    else if(pSeiPayload -> tone_map_model_id == 4)
    {
      pSeiPayload -> camera_iso_speed_idc = bs.getBits(8);
      if(pSeiPayload -> camera_iso_speed_idc == 255)
        pSeiPayload -> camera_iso_speed_value = bs.getBits(32);

      pSeiPayload -> exposure_index_idc = bs.getBits(8);
      if(pSeiPayload -> exposure_index_idc == 255)
        pSeiPayload -> exposure_index_value = bs.getBits(32);

      pSeiPayload -> exposure_compensation_value_sign_flag = bs.getBits(1);
      pSeiPayload -> exposure_compensation_value_numerator = bs.getBits(16);
      pSeiPayload -> exposure_compensation_value_denom_idc = bs.getBits(16);
      pSeiPayload -> ref_screen_luminance_white = bs.getBits(32);
      pSeiPayload -> extended_range_white_level = bs.getBits(32);
      pSeiPayload -> nominal_black_level_code_value = bs.getBits(16);
      pSeiPayload -> nominal_white_level_code_value = bs.getBits(16);
      pSeiPayload -> extended_white_level_code_value = bs.getBits(16);
    }
  }
}

void HevcParserImpl::processSOPDescription(std::shared_ptr<SOPDescription> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> sop_seq_parameter_set_id = bs.getGolombU();
  pSeiPayload -> num_entries_in_sop_minus1 = bs.getGolombU();

  pSeiPayload -> sop_vcl_nut.resize(pSeiPayload -> num_entries_in_sop_minus1 + 1);
  pSeiPayload -> sop_temporal_id.resize(pSeiPayload -> num_entries_in_sop_minus1 + 1);
  pSeiPayload -> sop_short_term_rps_idx.resize(pSeiPayload -> num_entries_in_sop_minus1 + 1);
  pSeiPayload -> sop_poc_delta.resize(pSeiPayload -> num_entries_in_sop_minus1 + 1);

  for(std::size_t i=0; i<=pSeiPayload -> num_entries_in_sop_minus1; i++)
  {
    pSeiPayload -> sop_vcl_nut[i] = bs.getBits(6);
    pSeiPayload -> sop_temporal_id[i] = bs.getBits(3);

    if(pSeiPayload -> sop_vcl_nut[i] != 19 && pSeiPayload -> sop_vcl_nut[i] != 20)
        pSeiPayload -> sop_short_term_rps_idx[i] = bs.getGolombU();

    if(i > 0)
      pSeiPayload -> sop_poc_delta[i] = bs.getGolombS();
  }
}


void HevcParserImpl::processTemporalLevel0Index(std::shared_ptr<TemporalLevel0Index> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> temporal_sub_layer_zero_idx = bs.getBits(8);
  pSeiPayload -> irap_pic_id = bs.getBits(8);
}

void HevcParserImpl::processSegmRectFramePacking(std::shared_ptr<SegmRectFramePacking> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> segmented_rect_frame_packing_arrangement_cancel_flag = bs.getBits(1);
  if(!pSeiPayload -> segmented_rect_frame_packing_arrangement_cancel_flag)
  {
    pSeiPayload -> segmented_rect_content_interpretation_type = bs.getBits(2);
    pSeiPayload -> segmented_rect_frame_packing_arrangement_persistence = bs.getBits(1);
  }
}

void HevcParserImpl::processTimeCode(std::shared_ptr<TimeCode> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> num_clock_ts = bs.getBits(2);

  pSeiPayload -> clock_time_stamp_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> nuit_field_based_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> counting_type.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> full_timestamp_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> discontinuity_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> cnt_dropped_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> n_frames.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> seconds_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> minutes_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> hours_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> seconds_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> seconds_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> minutes_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> minutes_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> hours_flag.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> hours_value.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> time_offset_length.resize(pSeiPayload -> num_clock_ts);
  pSeiPayload -> time_offset_value.resize(pSeiPayload -> num_clock_ts);


  for(std::size_t i=0; i<pSeiPayload -> num_clock_ts; i++)
  {
    pSeiPayload -> clock_time_stamp_flag[i] = bs.getBits(1);

    if(pSeiPayload -> clock_time_stamp_flag[i])
    {
      pSeiPayload -> nuit_field_based_flag[i] = bs.getBits(1);
      pSeiPayload -> counting_type[i] = bs.getBits(5);
      pSeiPayload -> full_timestamp_flag[i] = bs.getBits(1);
      pSeiPayload -> discontinuity_flag[i] = bs.getBits(1);
      pSeiPayload -> cnt_dropped_flag[i] = bs.getBits(1);
      pSeiPayload -> n_frames[i] = bs.getBits(9);

      if(pSeiPayload -> full_timestamp_flag[i])
      {
        pSeiPayload -> seconds_value[i] = bs.getBits(6);
        pSeiPayload -> minutes_value[i] = bs.getBits(6);
        pSeiPayload -> hours_value[i] = bs.getBits(5);
      }
      else
      {
        pSeiPayload -> seconds_flag[i] = bs.getBits(1);
        if(pSeiPayload -> seconds_flag[i])
        {
          pSeiPayload -> seconds_value[i] = bs.getBits(6);
          pSeiPayload -> minutes_flag[i] = bs.getBits(1);
          if(pSeiPayload -> minutes_flag[i])
          {
            pSeiPayload -> minutes_value[i] = bs.getBits(6);
            pSeiPayload -> hours_flag[i] = bs.getBits(1);
            if(pSeiPayload -> hours_flag[i])
            {
              pSeiPayload -> hours_value[i] = bs.getBits(5);
            }

          }
        }
      }

      pSeiPayload -> time_offset_length[i] = bs.getBits(5);
      if(pSeiPayload -> time_offset_length[i])
      {
        pSeiPayload -> time_offset_value[i] = bs.getBits(pSeiPayload -> time_offset_length[i]);
      }
    }
  }
}

void HevcParserImpl::processKneeFunctionInfo(std::shared_ptr<KneeFunctionInfo> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> knee_function_id = bs.getGolombU();
  pSeiPayload -> knee_function_cancel_flag = bs.getBits(1);

  if(!pSeiPayload -> knee_function_cancel_flag)
  {
    pSeiPayload -> knee_function_persistence_flag = bs.getBits(1);
    pSeiPayload -> input_d_range = bs.getBits(32);
    pSeiPayload -> input_disp_luminance = bs.getBits(32);
    pSeiPayload -> output_d_range = bs.getBits(32);
    pSeiPayload -> output_disp_luminance = bs.getBits(32);
    pSeiPayload -> num_knee_points_minus1 = bs.getGolombU();

    pSeiPayload -> input_knee_point.resize(pSeiPayload -> num_knee_points_minus1 + 1);
    pSeiPayload -> output_knee_point.resize(pSeiPayload -> num_knee_points_minus1 + 1);

    for(std::size_t i=0; i<=pSeiPayload -> num_knee_points_minus1; i++)
    {
      pSeiPayload -> input_knee_point[i] = bs.getBits(10);
      pSeiPayload -> output_knee_point[i] = bs.getBits(10);
    }
  }
}

void HevcParserImpl::processChromaResamplingFilterHint(std::shared_ptr<ChromaResamplingFilterHint> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> ver_chroma_filter_idc = bs.getBits(8);
  pSeiPayload -> hor_chroma_filter_idc = bs.getBits(8);
  pSeiPayload -> ver_filtering_field_processing_flag = bs.getBits(1);

  if(pSeiPayload -> ver_chroma_filter_idc == 1 || pSeiPayload -> hor_chroma_filter_idc == 1)
  {
    pSeiPayload -> target_format_idc = bs.getGolombU();
    if(pSeiPayload -> ver_chroma_filter_idc == 1)
    {
      pSeiPayload -> num_vertical_filters = bs.getGolombU();
      pSeiPayload -> ver_tap_length_minus_1.resize(pSeiPayload -> num_vertical_filters);
      pSeiPayload -> ver_filter_coeff.resize(pSeiPayload -> num_vertical_filters);

      for(std::size_t i=0; i<pSeiPayload -> num_vertical_filters; i++)
      {
        pSeiPayload -> ver_tap_length_minus_1[i] = bs.getGolombU();
        pSeiPayload -> ver_filter_coeff[i].resize(pSeiPayload -> ver_tap_length_minus_1[i] + 1);

        for(std::size_t j=0; j<=pSeiPayload -> ver_tap_length_minus_1[i]; j++)
        {
          pSeiPayload -> ver_filter_coeff[i][j] = bs.getGolombS();
        }
      }
    }

    if(pSeiPayload -> hor_chroma_filter_idc == 1)
    {
      pSeiPayload -> num_horizontal_filters = bs.getGolombU();
      pSeiPayload -> hor_tap_length_minus_1.resize(pSeiPayload -> num_horizontal_filters);
      pSeiPayload -> hor_filter_coeff.resize(pSeiPayload -> num_horizontal_filters);

      for(std::size_t i=0; i<pSeiPayload -> num_horizontal_filters; i++)
      {
        pSeiPayload -> hor_tap_length_minus_1[i] = bs.getGolombU();
        pSeiPayload -> hor_filter_coeff[i].resize(pSeiPayload -> hor_tap_length_minus_1[i]+ 1);

        for(std::size_t j=0; j<=pSeiPayload -> hor_tap_length_minus_1[i]; j++)
        {
          pSeiPayload -> hor_filter_coeff[i][j] = bs.getGolombS();
        }
      }
    }
  }
}

void HevcParserImpl::processColourRemappingInfo(std::shared_ptr<ColourRemappingInfo> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> colour_remap_id = bs.getGolombU();
  pSeiPayload -> colour_remap_cancel_flag = bs.getBits(1);

  if(!pSeiPayload -> colour_remap_cancel_flag)
  {
    pSeiPayload -> colour_remap_persistence_flag = bs.getBits(1);
    pSeiPayload -> colour_remap_video_signal_info_present_flag = bs.getBits(1);

    if(pSeiPayload -> colour_remap_video_signal_info_present_flag)
    {
      pSeiPayload -> colour_remap_full_range_flag = bs.getBits(1);
      pSeiPayload -> colour_remap_primaries = bs.getBits(8);
      pSeiPayload -> colour_remap_transfer_function = bs.getBits(8);
      pSeiPayload -> colour_remap_matrix_coefficients = bs.getBits(8);
    }
    pSeiPayload -> colour_remap_input_bit_depth = bs.getBits(8);
    pSeiPayload -> colour_remap_bit_depth = bs.getBits(8);

    for(std::size_t i=0 ; i<3 ; i++)
    {
      pSeiPayload -> pre_lut_num_val_minus1[i] = bs.getBits(8);


      if(pSeiPayload -> pre_lut_num_val_minus1[i] > 0)
      {
        pSeiPayload -> pre_lut_coded_value[i].resize(pSeiPayload -> pre_lut_num_val_minus1[i]+1);
        pSeiPayload -> pre_lut_target_value[i].resize(pSeiPayload -> pre_lut_num_val_minus1[i]+1);

        for (std::size_t j=0 ; j<=pSeiPayload -> pre_lut_num_val_minus1[i]; j++)
        {
          pSeiPayload -> pre_lut_coded_value[i][j] = bs.getBits(((pSeiPayload -> colour_remap_input_bit_depth   + 7 ) >> 3 ) << 3);
          pSeiPayload -> pre_lut_target_value[i][j] = bs.getBits(((pSeiPayload -> colour_remap_bit_depth + 7 ) >> 3 ) << 3);
        }
      }
    }

    pSeiPayload -> colour_remap_matrix_present_flag = bs.getBits(1);

    if(pSeiPayload -> colour_remap_matrix_present_flag)
    {
      pSeiPayload -> log2_matrix_denom = bs.getBits(4);
      for (std::size_t i=0 ; i<3 ; i++)
      {
        for (std::size_t j=0 ; j<3 ; j++)
        {
          pSeiPayload -> colour_remap_coeffs[i][j] = bs.getGolombS();
        }
      }
    }

    for(std::size_t i=0 ; i<3 ; i++)
    {
      pSeiPayload -> post_lut_num_val_minus1[i] = bs.getBits(8);

      if(pSeiPayload -> post_lut_num_val_minus1[i] > 0)
      {
        pSeiPayload -> post_lut_coded_value[i].resize(pSeiPayload -> post_lut_num_val_minus1[i] + 1);
        pSeiPayload -> post_lut_target_value[i].resize(pSeiPayload -> post_lut_num_val_minus1[i] + 1);

        for (std::size_t j=0 ; j<=pSeiPayload -> post_lut_num_val_minus1[i] ; j++ )
        {
          pSeiPayload -> post_lut_coded_value[i][j] = bs.getBits(((pSeiPayload -> colour_remap_bit_depth + 7 ) >> 3 ) << 3);
          pSeiPayload -> post_lut_target_value[i][j] = bs.getBits(((pSeiPayload -> colour_remap_bit_depth + 7 ) >> 3 ) << 3);
        }
      }
    }
  }
}

void HevcParserImpl::processSceneInfo(std::shared_ptr<SceneInfo> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> scene_info_present_flag = bs.getBits(1);
  if(pSeiPayload -> scene_info_present_flag)
  {
    pSeiPayload -> prev_scene_id_valid_flag = bs.getBits(1);
    pSeiPayload -> scene_id = bs.getGolombU();
    pSeiPayload -> scene_transition_type = bs.getGolombU();
    if(pSeiPayload -> scene_transition_type > 3)
      pSeiPayload -> second_scene_id = bs.getGolombU();
  }
}

void HevcParserImpl::processFullFrameSnapshot(std::shared_ptr<FullFrameSnapshot> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> snapshot_id = bs.getGolombU();
}

void HevcParserImpl::processProgressiveRefinementSegmentStart(std::shared_ptr<ProgressiveRefinementSegmentStart> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> progressive_refinement_id = bs.getGolombU();
  pSeiPayload -> pic_order_cnt_delta = bs.getGolombU();
}

void HevcParserImpl::processProgressiveRefinementSegmentEnd(std::shared_ptr<ProgressiveRefinementSegmentEnd> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> progressive_refinement_id = bs.getGolombU();
}

void HevcParserImpl::processRegionRefreshInfo(std::shared_ptr<RegionRefreshInfo> pSeiPayload, BitstreamReader &bs)
{
  pSeiPayload -> refreshed_region_flag = bs.getBits(1);
}
