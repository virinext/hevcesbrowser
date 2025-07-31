#ifndef MAIN_WINDOW_H_
#define MAIN_WINDOW_H_

#include <QMainWindow>
#include <QMimeData>
#include <QFile>
#include "VideoParser.h"


class MainWindow: public QMainWindow
{
  Q_OBJECT
  public:
    MainWindow(QWidget *parent = nullptr, Qt::WindowFlags flags = {});
    void dragEnterEvent(QDragEnterEvent *);
    void dropEvent(QDropEvent *);
    void openFile(const QString &fileName);

  public slots:
    void slotOpen();
    void slotShowWarningsViewer();
    void slotShowInfoViewer();
    void slotShowHDRInfoViewer();
    void slotAbout();


private:
    void process(const QString &fileName);
    void processWithHEVCParser(QFile& file, HEVC::Parser* pparser);
    void processWithVideoParser(QFile& file, VideoParser& videoParser);
    virtual void closeEvent(QCloseEvent *);
    void saveCustomData();
    void readCustomData();

    QWidget      *m_pwarnViewer;
    QWidget      *m_pinfoViewer;
    QWidget      *m_phdrInfoViewer;
};


#endif
