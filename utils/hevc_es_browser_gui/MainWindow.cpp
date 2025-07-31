#include "MainWindow.h"

#include <QToolBar>
#include <QAction>
#include <QIcon>
#include <QFileDialog>
#include <QMessageBox>
#include <QScopedArrayPointer>
#include <QDebug>
#include <QScrollArea>
#include <QLabel>
#include <QFile>
#include <QByteArray>
#include <QSettings>
#include <QDir>
#include <QMenu>
#include <QMenuBar>
#include <QProgressBar>
#include <QCoreApplication>


#include "CentralWidget.h"
#include "WarningsViewer.h"
#include "StreamInfoViewer.h"
#include "HDRInfoViewer.h"
#include "ProfileConformanceAnalyzer.h"
#include "UnifiedWarningsViewer.h"

#include "version_info.h"

#include <HevcParser.h>
#include <H264Parser.h>
#include "VideoParser.h"

MainWindow::MainWindow(QWidget *parent, Qt::WindowFlags flags):
  QMainWindow(parent, flags)
  ,m_pwarnViewer(new WarningsViewer)
  ,m_pinfoViewer(new StreamInfoViewer)
  ,m_phdrInfoViewer(new HDRInfoViewer)
{
  QToolBar *ptb = addToolBar("Menu");

  QAction *pactOpen = ptb -> addAction("Open...");
  pactOpen -> setShortcut(QKeySequence("Ctrl+O"));
  connect(pactOpen, SIGNAL(triggered()), SLOT(slotOpen()));

  QAction *pactShowWarn = ptb -> addAction("Warnings...");
  connect(pactShowWarn, SIGNAL(triggered()), SLOT(slotShowWarningsViewer()));

  QAction *pactShowInfo = ptb -> addAction("Info...");
  connect(pactShowInfo, SIGNAL(triggered()), SLOT(slotShowInfoViewer()));

  QAction *pactShowHDRInfo = ptb -> addAction("HDR Info...");
  connect(pactShowHDRInfo, SIGNAL(triggered()), SLOT(slotShowHDRInfoViewer()));


  QMenu *pmenu = menuBar() -> addMenu("&File");
  pmenu -> addAction(pactOpen);
  addAction (pactOpen);

  pmenu -> addSeparator();
  pmenu -> addAction(pactShowWarn);
  pmenu -> addAction(pactShowInfo);
  pmenu -> addAction(pactShowHDRInfo);

  pmenu -> addSeparator();
  pmenu -> addAction("Exit", this, SLOT(close()));

  pmenu = menuBar() -> addMenu("&Help");
  pmenu -> addAction ("About HEVCESBrowser...", this, SLOT(slotAbout()));

  setAcceptDrops(true);


  CentralWidget *pwgt = new CentralWidget(this);
  setCentralWidget(pwgt);

  readCustomData();
}


void MainWindow::process(const QString &fileName)
{
  QFile file(fileName);


  if(!file.open(QIODevice::ReadOnly))
  {
    QMessageBox::critical(this, "File opening problem", "Problem with open file `" + fileName + "`for reading");
    return;
  }

  // Read the file header for codec detection
  QByteArray headerData = file.read(1024);
  file.seek(0);
  
  // Create a unified video parser
  VideoParser videoParser;
  VideoCodec codec = videoParser.detectCodec((const uint8_t*)headerData.data(), headerData.size());
  
  if (codec == VideoCodec::UNKNOWN)
  {
    QMessageBox::warning(this, "Codec Detection", "Unable to detect video codec. Trying HEVC as default.");
    codec = VideoCodec::HEVC;
  }
  
  if (!videoParser.setCodec(codec))
  {
    QMessageBox::critical(this, "Parser Error", "Failed to initialize parser for detected codec.");
    return;
  }
  
  CentralWidget *pcntwgt = dynamic_cast<CentralWidget *>(centralWidget());
  
  // Check if the unified viewer is used
  if (pcntwgt->m_punifiedComInfoViewer)
  {
    videoParser.addConsumer(pcntwgt->m_punifiedComInfoViewer.data());
  }
  else
  {
    // Fallback to the original HEVC viewer (only for HEVC)
    if (codec == VideoCodec::HEVC)
    {
      HEVC::Parser *pparser = HEVC::Parser::create();
      pparser->addConsumer(pcntwgt->m_pcomInfoViewer.data());
      pparser->addConsumer(dynamic_cast<WarningsViewer *>(m_pwarnViewer));
      pparser->addConsumer(dynamic_cast<StreamInfoViewer *>(m_pinfoViewer));
      pparser->addConsumer(dynamic_cast<HDRInfoViewer *>(m_phdrInfoViewer));
      
      ProfileConformanceAnalyzer profConfAnalyzer;
      profConfAnalyzer.m_pconsumer = dynamic_cast<WarningsViewer *>(m_pwarnViewer);
      pparser->addConsumer(&profConfAnalyzer);
      
      // Process the file (original logic)
      processWithHEVCParser(file, pparser);
      HEVC::Parser::release(pparser);
      return;
    }
    else
    {
      QMessageBox::critical(this, "Unsupported", "H.264 support requires unified viewer components.");
      return;
    }
  }
  
  // Add the unified warnings viewer
  UnifiedWarningsViewer* unifiedWarningsViewer = dynamic_cast<UnifiedWarningsViewer*>(m_pwarnViewer);
  if (unifiedWarningsViewer)
  {
    videoParser.addConsumer(unifiedWarningsViewer);
  }

  // Process the file using the unified video parser
  processWithVideoParser(file, videoParser);
}

void MainWindow::processWithHEVCParser(QFile& file, HEVC::Parser* pparser)
{
  std::size_t position = 0;

  QProgressBar *pprogressBar = new QProgressBar(NULL);
  pprogressBar->setWindowTitle("Opening HEVC file...");
  pprogressBar->setMinimum(0);
  pprogressBar->setMaximum(100);
  pprogressBar->setValue(0);

  std::size_t fileSize = file.size();

  Qt::WindowFlags flags = pprogressBar->windowFlags();

  pprogressBar->show();

  while(!file.atEnd())
  {
    QByteArray arr = file.read(4 * (1 << 20));
    std::size_t parsed = pparser->process((const uint8_t *)arr.data(), arr.size(), position);
    position += parsed;
    if(file.atEnd())
    {
      pprogressBar->setValue(100);
    }
    else
    {
      pprogressBar->setValue((int)(100.0 * position / fileSize));
    }
    QCoreApplication::processEvents();
  }

  pprogressBar->close();
  delete pprogressBar;
}

void MainWindow::processWithVideoParser(QFile& file, VideoParser& videoParser)
{
  std::size_t position = 0;

  QProgressBar *pprogressBar = new QProgressBar(NULL);
  pprogressBar->setWindowTitle("Opening video file...");
  pprogressBar->setMinimum(0);
  pprogressBar->setMaximum(100);
  pprogressBar->setValue(0);

  std::size_t fileSize = file.size();

  Qt::WindowFlags flags = pprogressBar->windowFlags();

  pprogressBar->show();

  int updateCounter = 0;
  const int updateInterval = 10; // Update the UI every 10 data blocks

  while(!file.atEnd())
  {
    // Increase the data block size to 8MB to improve performance
    QByteArray arr = file.read(8 * (1 << 20));
    std::size_t parsed = videoParser.process((const uint8_t *)arr.data(), arr.size(), position);
    position += parsed;
    
    updateCounter++;
    
    // Reduce the UI update frequency to improve performance
    if (updateCounter >= updateInterval || file.atEnd())
    {
      if(file.atEnd())
      {
        pprogressBar->setValue(100);
      }
      else
      {
        pprogressBar->setValue((int)(100.0 * position / fileSize));
      }
      QCoreApplication::processEvents();
      updateCounter = 0;
      
      if(!pprogressBar->isVisible())
      {
        break;
      }
    }
  }

  pprogressBar->close();
  delete pprogressBar;

  CentralWidget *pcntwgt = dynamic_cast<CentralWidget *>(centralWidget());
  if (pcntwgt && pcntwgt->m_phexViewer) {
    pcntwgt->m_phexViewer->setData((QHexView::DataStorage *)new QHexView::DataStorageFile(file.fileName()));
  }
}


void MainWindow::slotOpen()
{
  QString dir = QDir::currentPath();
  QSettings settings("HEVCESBrowser", "HEVCESBrowser");

  if(settings.value("MainWindow/PrevDir").toString().length())
  {
    dir = settings.value("MainWindow/PrevDir").toString();
  }

  QString fileName = QFileDialog::getOpenFileName(this, "HEVC ES File", dir);
  openFile(fileName);
}

void MainWindow::openFile(const QString &fileName)
{
    QFileInfo info(fileName);

    if(!fileName.isEmpty() && info.exists() && info.isFile())
    {
      QSettings settings("HEVCESBrowser", "HEVCESBrowser");
      CentralWidget *pcntwgt = dynamic_cast<CentralWidget *>(centralWidget());
      pcntwgt -> m_pcomInfoViewer -> clear();
      pcntwgt -> m_psyntaxViewer -> clear();
      dynamic_cast<WarningsViewer *> (m_pwarnViewer) -> clear();
      dynamic_cast<StreamInfoViewer *> (m_pinfoViewer) -> clear();
      dynamic_cast<HDRInfoViewer *> (m_phdrInfoViewer) -> clear();

      process(fileName);
      QFileInfo info(fileName);
      settings.setValue("MainWindow/PrevDir", info.absoluteDir().absolutePath());

      setWindowTitle(info.fileName());
    }
}

void MainWindow::slotShowWarningsViewer()
{
  m_pwarnViewer -> show();
  m_pwarnViewer -> raise();
}


void MainWindow::slotShowInfoViewer()
{
  m_pinfoViewer -> show();
  m_pinfoViewer -> raise();
}


void MainWindow::slotShowHDRInfoViewer()
{
  m_phdrInfoViewer -> show();
  m_phdrInfoViewer -> raise();
}


void MainWindow::closeEvent(QCloseEvent *pevent)
{
  saveCustomData();
  CentralWidget *pcntwgt = dynamic_cast<CentralWidget *>(centralWidget());
  pcntwgt -> m_pcomInfoViewer -> saveCustomData();

  m_pwarnViewer -> close();
  m_pinfoViewer -> close();
  m_phdrInfoViewer -> close();

  QWidget::closeEvent(pevent);
}


void MainWindow::saveCustomData()
{
  QSettings settings("HEVCESBrowser", "HEVCESBrowser");
  settings.setValue("MainWindow/geometry", saveGeometry());
}


void MainWindow::readCustomData()
{
  QSettings settings("HEVCESBrowser", "HEVCESBrowser");
  restoreGeometry(settings.value("MainWindow/geometry").toByteArray());
}

void MainWindow::slotAbout()
{
  QString message;
  message = "<center><b>HEVCESBrowser</b></center>";
  message += "<center>virinext@gmail.com</center>";
  message += QString("<center>Version: ") + VERSION_STR + "</center>";
  message += "<center>GUI Based on Qt</center>";
  QMessageBox::about(this, "About", message);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasUrls()) {
        e->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *e)
{
    if(e->mimeData()->urls().size() > 0)
    {
        QSettings settings("HEVCESBrowser", "HEVCESBrowser");
        QUrl url = e->mimeData()->urls().first();
        openFile(url.toLocalFile());
    }
}
