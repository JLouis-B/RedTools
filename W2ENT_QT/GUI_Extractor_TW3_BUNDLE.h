#ifndef GUI_EXTRACTOR_TW3_BUNDLE_H
#define GUI_EXTRACTOR_TW3_BUNDLE_H

#include <QDialog>
#include <QQueue>
#include <QStringList>

class Extractor_TW3_BUNDLE;

namespace Ui {
class GUI_Extractor_TW3_BUNDLE;
}

class GUI_Extractor_TW3_BUNDLE : public QDialog
{
    Q_OBJECT

public:
    explicit GUI_Extractor_TW3_BUNDLE(QWidget *parent = nullptr);
    ~GUI_Extractor_TW3_BUNDLE();


public slots:
    void destroyWindow();
    void selectFolder();
    void selectFilesToUnpack();
    void extract();
    void updateExtractButton();
    void extractBundleFile(QString file);

    void extractSetProgress(int value);
    void extractEnd();
    void extractFail();

    void killExtractThread();

private:
    Ui::GUI_Extractor_TW3_BUNDLE* _ui;
    QThread* _thread;
    Extractor_TW3_BUNDLE* _extractor;
    QQueue<QString> _filesQueue;
    QStringList _selectedPaths;

    int _allFilesToProcessCount;
    int _processedFilesCount;

    void queueBundleFilesFromDir(QString file);
    bool processNextBundleFile();
};

#endif // GUI_EXTRACTOR_TW3_BUNDLE_H
