#include "UnifiedCommonInfoViewer.h"

#include <QHeaderView>
#include <QSettings>
#include <QApplication>
#include <QItemSelectionModel>

#include <HevcUtils.h>
#include <H264Utils.h>

UnifiedCommonInfoViewer::UnifiedCommonInfoViewer(QWidget *pwgt):
  QTableWidget(pwgt)
{
  setColumnCount(4);
  QStringList labels;
  labels << "Offset" << "Length" << "Nal Unit Type" << "Info";
  setHorizontalHeaderLabels(labels);

  horizontalHeader() -> setStretchLastSection(true);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  setAlternatingRowColors(true);

  connect(selectionModel(), SIGNAL(selectionChanged(const QItemSelection &, const QItemSelection &)),
          SLOT(onSelectionChanged(const QItemSelection &, const QItemSelection &)));

  readCustomData();
}

void UnifiedCommonInfoViewer::saveCustomData()
{
  QSettings settings;
  settings.beginGroup("UnifiedCommonInfoViewer");
  settings.setValue("HeaderState", horizontalHeader() -> saveState());
  settings.endGroup();
}

void UnifiedCommonInfoViewer::readCustomData()
{
  QSettings settings;
  settings.beginGroup("UnifiedCommonInfoViewer");
  QByteArray headerState = settings.value("HeaderState").toByteArray();
  if(!headerState.isEmpty())
  {
    horizontalHeader() -> restoreState(headerState);
  }
  settings.endGroup();
}

void UnifiedCommonInfoViewer::clear()
{
  m_nalus.clear();
  m_hevcVpsMap.clear();
  m_hevcSpsMap.clear();
  m_hevcPpsMap.clear();
  m_h264SpsMap.clear();
  m_h264PpsMap.clear();
  
  setRowCount(0);
}

void UnifiedCommonInfoViewer::onVideoNALUnit(std::shared_ptr<VideoNALUnit> pNALUnit, const VideoParserInfo& info)
{
  VideoNALUInfo naluInfo;
  naluInfo.m_pNALUnit = pNALUnit;
  naluInfo.m_info = info;
  m_nalus.push_back(naluInfo);

  int row = rowCount();
  insertRow(row);

  // Offset Column: Display hexadecimal and decimal positions
  QString offset = "0x" + QString::number(info.m_position, 16) + " (" + QString::number(info.m_position) + ")";
  setItem(row, 0, new QTableWidgetItem(offset));
  
  // Length Column: Set to empty first, then calculate later
  setItem(row, 1, new QTableWidgetItem(QString()));
  
  // If not the first row, calculate the length of the previous NAL unit
  if(row > 0)
  {
    std::size_t prevPosition = m_nalus[m_nalus.size() - 2].m_info.m_position;
    std::size_t length = info.m_position - prevPosition;
    item(row - 1, 1)->setText(QString::number(length));
  }
  
  // Nal Unit Type Column: Display NAL unit type
  setItem(row, 2, new QTableWidgetItem(QString::fromStdString(pNALUnit->getTypeName())));
  
  // Info Column: Display detailed information based on NAL unit type
  QString infoStr = "Unknown";
  
  if (pNALUnit->getCodec() == VideoCodec::HEVC)
  {
    auto hevcWrapper = std::dynamic_pointer_cast<HEVCNALUnitWrapper>(pNALUnit);
    if (hevcWrapper)
    {
      auto hevcNALU = hevcWrapper->getHEVCNALUnit();
      switch(hevcNALU->m_nalHeader.type)
      {
        case HEVC::NAL_VPS:
          infoStr = "Video parameter set";
          break;
        case HEVC::NAL_SPS:
          infoStr = "Sequence parameter set";
          break;
        case HEVC::NAL_PPS:
          infoStr = "Picture parameter set";
          break;
        case HEVC::NAL_IDR_W_RADL:
        case HEVC::NAL_IDR_N_LP:
          infoStr = "IDR Slice";
          break;
        case HEVC::NAL_TRAIL_R:
        case HEVC::NAL_TSA_R:
        case HEVC::NAL_STSA_R:
        case HEVC::NAL_RADL_R:
        case HEVC::NAL_RASL_R:
        case HEVC::NAL_TRAIL_N:
        case HEVC::NAL_TSA_N:
        case HEVC::NAL_STSA_N:
        case HEVC::NAL_RADL_N:
        case HEVC::NAL_RASL_N:
        case HEVC::NAL_BLA_W_LP:
        case HEVC::NAL_BLA_W_RADL:
        case HEVC::NAL_BLA_N_LP:
        case HEVC::NAL_CRA_NUT:
        {
          auto slice = std::dynamic_pointer_cast<HEVC::Slice>(hevcNALU);
          if (slice)
          {
            if (slice->dependent_slice_segment_flag)
              infoStr = "Dependent Slice";
            else
            {
              switch(slice->slice_type)
              {
                case HEVC::Slice::B_SLICE:
                  infoStr = "B Slice";
                  break;
                case HEVC::Slice::P_SLICE:
                  infoStr = "P Slice";
                  break;
                case HEVC::Slice::I_SLICE:
                  infoStr = "I Slice";
                  break;
              }
            }
          }
          else
          {
            infoStr = "P Slice";  // Default value
          }
          break;
        }
        case HEVC::NAL_AUD:
          infoStr = "Access unit delimiter";
          break;
        case HEVC::NAL_SEI_PREFIX:
        case HEVC::NAL_SEI_SUFFIX:
          infoStr = "SEI";
          break;
        default:
          infoStr = "Unknown HEVC NAL";
          break;
      }
    }
  }
  else if (pNALUnit->getCodec() == VideoCodec::H264)
  {
    auto h264Wrapper = std::dynamic_pointer_cast<H264NALUnitWrapper>(pNALUnit);
    if (h264Wrapper)
    {
      auto h264NALU = h264Wrapper->getH264NALUnit();
      switch(h264NALU->m_nalHeader.nal_unit_type)
      {
        case 7:  // SPS
          infoStr = "Sequence parameter set";
          break;
        case 8:  // PPS
          infoStr = "Picture parameter set";
          break;
        case 5:  // IDR slice
          infoStr = "IDR Slice";
          break;
        case 1:  // Non-IDR slice
        case 2:
        case 3:
        case 4:
        {
          auto slice = std::dynamic_pointer_cast<H264::Slice>(h264NALU);
          if (slice)
          {
            // H.264 Slice Type: slice_type % 5 to get the basic type
            uint32_t baseSliceType = slice->slice_type % 5;
            switch(baseSliceType)
            {
              case H264::Slice::P_SLICE:
                infoStr = "P Slice";
                break;
              case H264::Slice::B_SLICE:
                infoStr = "B Slice";
                break;
              case H264::Slice::I_SLICE:
                infoStr = "I Slice";
                break;
              case H264::Slice::SP_SLICE:
                infoStr = "SP Slice";
                break;
              case H264::Slice::SI_SLICE:
                infoStr = "SI Slice";
                break;
              default:
                infoStr = "Unknown Slice";
                break;
            }
          }
          else
          {
            infoStr = "P Slice";  // Default value
          }
          break;
        }
        case 6:  // SEI
          infoStr = "SEI";
          break;
        case 9:  // AUD
          infoStr = "Access unit delimiter";
          break;
        default:
          infoStr = "Unknown H.264 NAL";
          break;
      }
    }
  }
  
  setItem(row, 3, new QTableWidgetItem(infoStr));

  // Update parameter sets
  if (pNALUnit->getCodec() == VideoCodec::HEVC)
  {
    auto hevcWrapper = std::dynamic_pointer_cast<HEVCNALUnitWrapper>(pNALUnit);
    if (hevcWrapper)
    {
      auto hevcNALU = hevcWrapper->getHEVCNALUnit();
      
      if (std::shared_ptr<HEVC::VPS> vps = std::dynamic_pointer_cast<HEVC::VPS>(hevcNALU))
      {
        m_hevcVpsMap[vps->vps_video_parameter_set_id] = vps;
        updateParameterSets();
      }
      else if (std::shared_ptr<HEVC::SPS> sps = std::dynamic_pointer_cast<HEVC::SPS>(hevcNALU))
      {
        m_hevcSpsMap[sps->sps_seq_parameter_set_id] = sps;
        updateParameterSets();
      }
      else if (std::shared_ptr<HEVC::PPS> pps = std::dynamic_pointer_cast<HEVC::PPS>(hevcNALU))
      {
        m_hevcPpsMap[pps->pps_pic_parameter_set_id] = pps;
        updateParameterSets();
      }
    }
  }
  else if (pNALUnit->getCodec() == VideoCodec::H264)
  {
    auto h264Wrapper = std::dynamic_pointer_cast<H264NALUnitWrapper>(pNALUnit);
    if (h264Wrapper)
    {
      auto h264NALU = h264Wrapper->getH264NALUnit();
      
      if (std::shared_ptr<H264::SPS> sps = std::dynamic_pointer_cast<H264::SPS>(h264NALU))
      {
        m_h264SpsMap[sps->seq_parameter_set_id] = sps;
        updateParameterSets();
      }
      else if (std::shared_ptr<H264::PPS> pps = std::dynamic_pointer_cast<H264::PPS>(h264NALU))
      {
        m_h264PpsMap[pps->pic_parameter_set_id] = pps;
        updateParameterSets();
      }
    }
  }

  scrollToBottom();
}

void UnifiedCommonInfoViewer::updateParameterSets()
{
  // Emit HEVC parameter set change signal
  if (!m_hevcVpsMap.empty() || !m_hevcSpsMap.empty() || !m_hevcPpsMap.empty())
  {
    emit hevcParameterSetsChanged(m_hevcVpsMap, m_hevcSpsMap, m_hevcPpsMap);
  }
  
  // Emit H.264 parameter set change signal
  if (!m_h264SpsMap.empty() || !m_h264PpsMap.empty())
  {
    emit h264ParameterSetsChanged(m_h264SpsMap, m_h264PpsMap);
  }
}

void UnifiedCommonInfoViewer::onSelectionChanged(const QItemSelection & selected, const QItemSelection & deselected)
{
  Q_UNUSED(deselected);
  
  if(selected.indexes().size() > 0)
  {
    int row = selected.indexes().first().row();
    if(row >= 0 && row < (int)m_nalus.size())
    {
      emit naluSelected(m_nalus[row].m_pNALUnit, m_nalus[row].m_info);
    }
  }
}