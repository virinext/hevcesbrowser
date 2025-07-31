#ifndef UNIFIED_COMMON_INFO_VIEWER_H_
#define UNIFIED_COMMON_INFO_VIEWER_H_

#include <vector>
#include <map>

#include <QTableWidget>
#include <QMetaType>

#include "VideoParser.h"
#include "types.h"

class UnifiedCommonInfoViewer:
  public QTableWidget,
  public VideoParserConsumer
{
  Q_OBJECT

  signals:
    void naluSelected(std::shared_ptr<VideoNALUnit> pNALUnit, VideoParserInfo info);
    void hevcParameterSetsChanged(const VPSMap &vpsMap,
                          const SPSMap &spsMap,
                          const PPSMap &ppsMap);
    void h264ParameterSetsChanged(const std::map<uint32_t, std::shared_ptr<H264::SPS>>& spsMap,
                                  const std::map<uint32_t, std::shared_ptr<H264::PPS>>& ppsMap);

  public:
    UnifiedCommonInfoViewer(QWidget *pwgt = NULL);

    void saveCustomData();
    void clear();

    // VideoParserConsumer interface
    virtual void onVideoNALUnit(std::shared_ptr<VideoNALUnit> pNALUnit, const VideoParserInfo& info) override;
    virtual void onVideoWarning(const std::string& warning, const VideoParserInfo& info) override {
        (void)warning;
        (void)info;
    };

  private slots:
    void onSelectionChanged(const QItemSelection & selected, const QItemSelection & deselected);

  private:
    void readCustomData();
    void updateParameterSets();

    struct VideoNALUInfo
    {
      std::shared_ptr<VideoNALUnit>     m_pNALUnit;
      VideoParserInfo                   m_info;
    };

    std::vector<VideoNALUInfo>              m_nalus;

    // HEVC parameter set
    std::map<uint32_t, std::shared_ptr<HEVC::VPS>>          m_hevcVpsMap;
    std::map<uint32_t, std::shared_ptr<HEVC::SPS>>          m_hevcSpsMap;
    std::map<uint32_t, std::shared_ptr<HEVC::PPS>>          m_hevcPpsMap;
    
    // H.264 parameter set
    std::map<uint32_t, std::shared_ptr<H264::SPS>>          m_h264SpsMap;
    std::map<uint32_t, std::shared_ptr<H264::PPS>>          m_h264PpsMap;
};

// Register meta type
Q_DECLARE_METATYPE(std::shared_ptr<VideoNALUnit>)
Q_DECLARE_METATYPE(VideoParserInfo)

#endif // UNIFIED_COMMON_INFO_VIEWER_H_