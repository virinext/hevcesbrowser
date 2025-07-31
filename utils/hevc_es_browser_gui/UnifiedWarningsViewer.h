#ifndef UNIFIED_WARNINGS_VIEWER_H_
#define UNIFIED_WARNINGS_VIEWER_H_

#include <QTableWidget>
#include "VideoParser.h"

class UnifiedWarningsViewer:
  public QTableWidget,
  public VideoParserConsumer
{
  Q_OBJECT

  public:
    UnifiedWarningsViewer(QWidget *pwgt = NULL);

    void saveCustomData();
    void clear();

    // VideoParserConsumer interface
    virtual void onVideoNALUnit(std::shared_ptr<VideoNALUnit> pNALUnit, const VideoParserInfo& info) override {};
    virtual void onVideoWarning(const std::string& warning, const VideoParserInfo& info) override;

    // Compatibility method for ProfileConformanceAnalyzer
    void addWarning(const std::string& warning, VideoCodec codec = VideoCodec::UNKNOWN);

  private:
    void readCustomData();
};

#endif // UNIFIED_WARNINGS_VIEWER_H_