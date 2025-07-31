#include "CentralWidget.h"

#include <QHBoxLayout>
#include <QHeaderView>

#include <QMetaType>

#include <QSplitter>
#include <QSettings>

#include "types.h"

//typedef

CentralWidget::CentralWidget(QWidget *pwgt):
  QWidget(pwgt)
  ,m_pcomInfoViewer(new CommonInfoViewer)
  ,m_punifiedComInfoViewer(new UnifiedCommonInfoViewer)
  ,m_psyntaxViewer(new SyntaxViewer)
  ,m_phexViewer(new QHexView)
{
    m_psplitterH = new QSplitter;
    // Use the unified viewer by default
    m_psplitterH->addWidget(m_punifiedComInfoViewer.data());
    m_psplitterH->addWidget(m_phexViewer.data());

    m_psplitterH->setOrientation(Qt::Vertical);

    m_psplitterV = new QSplitter;
    m_psplitterV->addWidget(m_psplitterH);
    m_psplitterV->addWidget(m_psyntaxViewer.data());
    m_psplitterV->setOrientation(Qt::Horizontal);

    QHBoxLayout *phblay = new QHBoxLayout;
    phblay -> addWidget(m_psplitterV);

    m_psyntaxViewer -> header()->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_psyntaxViewer -> header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_psyntaxViewer -> header()->setStretchLastSection(false);

    // Connection of the existing HEVC viewer (to maintain compatibility)
    QObject::connect(m_pcomInfoViewer.data(),
      SIGNAL(naluSelected(std::shared_ptr<HEVC::NALUnit>, ParserInfo)),
      m_psyntaxViewer.data(),
      SLOT(onNalUChanged(std::shared_ptr<HEVC::NALUnit>, ParserInfo)));

    QObject::connect(m_pcomInfoViewer.data(),
      SIGNAL(parameterSetsChanged(const VPSMap &, const SPSMap &, const PPSMap &)),
      m_psyntaxViewer.data(),
      SLOT(setParameretsSets(const VPSMap &, const SPSMap &, const PPSMap &)));

    QObject::connect(m_pcomInfoViewer.data(),
      SIGNAL(naluSelected(std::shared_ptr<HEVC::NALUnit>, ParserInfo)),
      this,
      SLOT(setHexOffset(std::shared_ptr<HEVC::NALUnit>, ParserInfo)));

    // Connection of the unified viewer
    QObject::connect(m_punifiedComInfoViewer.data(),
      SIGNAL(naluSelected(std::shared_ptr<VideoNALUnit>, VideoParserInfo)),
      this,
      SLOT(setUnifiedHexOffset(std::shared_ptr<VideoNALUnit>, VideoParserInfo)));

    QObject::connect(m_punifiedComInfoViewer.data(),
      SIGNAL(hevcParameterSetsChanged(const VPSMap &, const SPSMap &, const PPSMap &)),
      m_psyntaxViewer.data(),
      SLOT(setParameretsSets(const VPSMap &, const SPSMap &, const PPSMap &)));

    // Connection of the unified viewer to SyntaxViewer (supports HEVC and H264 NAL units)
    QObject::connect(m_punifiedComInfoViewer.data(),
      SIGNAL(naluSelected(std::shared_ptr<VideoNALUnit>, VideoParserInfo)),
      this,
      SLOT(onUnifiedNaluSelected(std::shared_ptr<VideoNALUnit>, VideoParserInfo)));
      
    // Direct connection to the unified method of SyntaxViewer
    QObject::connect(m_punifiedComInfoViewer.data(),
      SIGNAL(naluSelected(std::shared_ptr<VideoNALUnit>, VideoParserInfo)),
      m_psyntaxViewer.data(),
      SLOT(onVideoNalUChanged(std::shared_ptr<VideoNALUnit>, VideoParserInfo)));


    setLayout(phblay);

    readCustomData();
}


CentralWidget::~CentralWidget()
{
  saveCustomData();
}


void CentralWidget::setHexOffset(std::shared_ptr<HEVC::NALUnit>, ParserInfo info)
{
  m_phexViewer -> showFromOffset(info.m_position);
  m_phexViewer->setFocus();

}


void CentralWidget::setUnifiedHexOffset(std::shared_ptr<VideoNALUnit> pNALUnit, VideoParserInfo info)
{
  m_phexViewer -> showFromOffset(info.m_position);
  m_phexViewer->setFocus();
}


void CentralWidget::onUnifiedNaluSelected(std::shared_ptr<VideoNALUnit> pNALUnit, VideoParserInfo info)
{
  // The SyntaxViewer now handles all NAL unit types through direct connection
  // This method is reserved for other possible processing logic
  (void)pNALUnit;
  (void)info;
}


void CentralWidget::saveCustomData()
{
  QSettings settings("HEVCESBrowser", "HEVCESBrowser");
  settings.setValue("CentralWidget/HoriozntalSplitter/geometry", m_psplitterH -> saveState());
  settings.setValue("CentralWidget/VerticalSplitter/geometry", m_psplitterV -> saveState());
}


void CentralWidget::readCustomData()
{
  QSettings settings("HEVCESBrowser", "HEVCESBrowser");
  m_psplitterH -> restoreState(settings.value("CentralWidget/HoriozntalSplitter/geometry").toByteArray());
  m_psplitterV -> restoreState(settings.value("CentralWidget/VerticalSplitter/geometry").toByteArray());
}
