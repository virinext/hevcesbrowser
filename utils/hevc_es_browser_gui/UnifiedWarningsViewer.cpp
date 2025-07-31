#include "UnifiedWarningsViewer.h"

#include <QHeaderView>
#include <QSettings>
#include <QDateTime>

UnifiedWarningsViewer::UnifiedWarningsViewer(QWidget *pwgt):
  QTableWidget(pwgt)
{
  setColumnCount(4);
  QStringList labels;
  labels << "#" << "Codec" << "Position" << "Warning";
  setHorizontalHeaderLabels(labels);

  horizontalHeader() -> setStretchLastSection(true);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  setAlternatingRowColors(true);

  readCustomData();
}

void UnifiedWarningsViewer::saveCustomData()
{
  QSettings settings;
  settings.beginGroup("UnifiedWarningsViewer");
  settings.setValue("HeaderState", horizontalHeader() -> saveState());
  settings.endGroup();
}

void UnifiedWarningsViewer::readCustomData()
{
  QSettings settings;
  settings.beginGroup("UnifiedWarningsViewer");
  QByteArray headerState = settings.value("HeaderState").toByteArray();
  if(!headerState.isEmpty())
  {
    horizontalHeader() -> restoreState(headerState);
  }
  settings.endGroup();
}

void UnifiedWarningsViewer::clear()
{
  setRowCount(0);
}

void UnifiedWarningsViewer::onVideoWarning(const std::string& warning, const VideoParserInfo& info)
{
  int row = rowCount();
  insertRow(row);

  // Sequence Number
  setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
  
  // Codec Type
  QString codecStr;
  switch(info.m_codec)
  {
    case VideoCodec::H264:
      codecStr = "H.264";
      break;
    case VideoCodec::HEVC:
      codecStr = "HEVC";
      break;
    default:
      codecStr = "Unknown";
      break;
  }
  setItem(row, 1, new QTableWidgetItem(codecStr));
  
  // Position
  setItem(row, 2, new QTableWidgetItem(QString::number(info.m_position)));
  
  // Warning Message
  setItem(row, 3, new QTableWidgetItem(QString::fromStdString(warning)));

  scrollToBottom();
}

void UnifiedWarningsViewer::addWarning(const std::string& warning, VideoCodec codec)
{
  int row = rowCount();
  insertRow(row);

  // Sequence Number
  setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
  
  // Codec Type
  QString codecStr;
  switch(codec)
  {
    case VideoCodec::H264:
      codecStr = "H.264";
      break;
    case VideoCodec::HEVC:
      codecStr = "HEVC";
      break;
    default:
      codecStr = "General";
      break;
  }
  setItem(row, 1, new QTableWidgetItem(codecStr));
  
  // Position
  setItem(row, 2, new QTableWidgetItem("-"));
  
  // Warning Message
  setItem(row, 3, new QTableWidgetItem(QString::fromStdString(warning)));

  scrollToBottom();
}