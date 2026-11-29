#include "GUI_Extractor_TW3_BUNDLE.h"
#include "ui_GUI_Extractor_TW3_BUNDLE.h"

#include <QListView>
#include <QTreeView>
#include <QFileDialog>
#include <QThread>

#include "Extractor_TW3_BUNDLE.h"

GUI_Extractor_TW3_BUNDLE::GUI_Extractor_TW3_BUNDLE(QWidget *parent) :
    QDialog(parent),
    _ui(new Ui::GUI_Extractor_TW3_BUNDLE),
    _thread(nullptr),
    _extractor(nullptr)
{
    _ui->setupUi(this);

    QObject::connect(_ui->pushButton_selectDestFolder, SIGNAL(clicked(bool)), this, SLOT(selectFolder()));
    QObject::connect(_ui->pushButton_selectFiles, SIGNAL(clicked(bool)), this, SLOT(selectFilesToUnpack()));
    QObject::connect(_ui->pushButton_extract, SIGNAL(clicked(bool)), this, SLOT(extract()));
    QObject::connect(_ui->lineEdit_destFolder, SIGNAL(textChanged(QString)), this, SLOT(updateExtractButton()));
    QObject::connect(_ui->buttonBox, SIGNAL(accepted()), this, SLOT(accept()));
    QObject::connect(this, SIGNAL(finished(int)), this, SLOT(destroyWindow()));

    setWindowFlags(this->windowFlags() & ~Qt::WindowContextHelpButtonHint);
}

GUI_Extractor_TW3_BUNDLE::~GUI_Extractor_TW3_BUNDLE()
{
    delete _ui;
}

void GUI_Extractor_TW3_BUNDLE::destroyWindow()
{
    _filesQueue.clear();
    if (_thread)
    {
        _extractor->quitThread();
        while(_thread)
            QCoreApplication::processEvents();
    }
    deleteLater();
}

void GUI_Extractor_TW3_BUNDLE::selectFolder()
{
    QString folderPath = QFileDialog::getExistingDirectory(this, "Select the export folder");
    if (!folderPath.isEmpty())
    {
        _ui->lineEdit_destFolder->setText(folderPath);
    }
}

void GUI_Extractor_TW3_BUNDLE::selectFilesToUnpack()
{
    QFileDialog* dialog = new QFileDialog(this);
    dialog->setFileMode(QFileDialog::Directory);
    dialog->setOption(QFileDialog::DontUseNativeDialog, true);

    // Try to select multiple files and directories at the same time in QFileDialog
    QListView* l = dialog->findChild<QListView*>("listView");
    if (l)
    {
        l->setSelectionMode(QAbstractItemView::MultiSelection);
    }

    QTreeView* t = dialog->findChild<QTreeView*>();
    if (t)
    {
        t->setSelectionMode(QAbstractItemView::MultiSelection);
    }


    if (dialog->exec())
    {
        QStringList filenames = dialog->selectedFiles();
        delete dialog;

        _selectedPaths = filenames;
        _ui->label_selection->setText("Selected : " + filenames.join(", "));
        updateExtractButton();
    }
    else
    {
        delete dialog;
    }

    //QString filename = QFileDialog::getOpenFileName(this, "Select a BUNDLE file", "", "*.bundle");
    //if (filename != "")
    //    _ui->lineEdit_dzipFile->setText(filename);
}

void GUI_Extractor_TW3_BUNDLE::extract()
{
    _filesQueue.clear();
    foreach (QString filename, _selectedPaths)
    {
        queueBundleFilesFromDir(filename);
    }

    _allFilesToProcessCount = _filesQueue.size();
    _processedFilesCount = 0;

    if (_allFilesToProcessCount > 0)
    {
        _ui->pushButton_extract->setEnabled(false);
        processNextBundleFile();
    }
}

void GUI_Extractor_TW3_BUNDLE::updateExtractButton()
{
    _ui->pushButton_extract->setEnabled(!_selectedPaths.isEmpty() && !_ui->lineEdit_destFolder->text().isEmpty());
}

void GUI_Extractor_TW3_BUNDLE::queueBundleFilesFromDir(QString file)
{
    QFileInfo info(file);
    if (!info.isDir())
        return;

    // search the files
    QDir dirFiles(file);
    dirFiles.setFilter(QDir::NoDotAndDotDot | QDir::Files);
    QStringList filter = QStringList("*.bundle");
    dirFiles.setNameFilters(filter);

    foreach(QFileInfo fileInfo, dirFiles.entryInfoList())
    {
        _filesQueue.push_back(fileInfo.absoluteFilePath());
    }

    // search in the subfolders
    dirFiles.setNameFilters(QStringList());
    dirFiles.setFilter(QDir::NoDotAndDotDot | QDir::Dirs);
    foreach (QFileInfo fileInfo, dirFiles.entryInfoList())
    {
        queueBundleFilesFromDir(fileInfo.absoluteFilePath());
    }
}

void GUI_Extractor_TW3_BUNDLE::extractBundleFile(QString file)
{
    const QString folder = _ui->lineEdit_destFolder->text();

    QFileInfo fileInfo(file);
    if (!fileInfo.exists())
    {
        _ui->label_status->setText("State : Error, the specified BUNDLE file doesn't exists");
        extractFail();
        return;
    }

    _thread = new QThread();
    _extractor = new Extractor_TW3_BUNDLE(file, folder);
    _extractor->moveToThread(_thread);

    QObject::connect(_thread, SIGNAL(started()), _extractor, SLOT(run()));
    QObject::connect(_extractor, SIGNAL(onProgress(int)), this, SLOT(extractSetProgress(int)));

    QObject::connect(_extractor, SIGNAL(error()), this, SLOT(extractFail()));
    QObject::connect(_extractor, SIGNAL(finished()), this, SLOT(extractEnd()));

    _ui->label_status->setText("State : Working on " + file + "... (" + QString::number(_processedFilesCount + 1) + "/" + QString::number(_allFilesToProcessCount) + ")");
    extractSetProgress(0);
    _thread->start();
}

void GUI_Extractor_TW3_BUNDLE::extractSetProgress(int value)
{
    _ui->progressBar->setValue(value);
}

void GUI_Extractor_TW3_BUNDLE::killExtractThread()
{
    if (!_thread || !_extractor)
        return;

    _thread->quit();
    _thread->deleteLater();
    _extractor->deleteLater();

    _thread = nullptr;
    _extractor = nullptr;
}

bool GUI_Extractor_TW3_BUNDLE::processNextBundleFile()
{
    if (!_filesQueue.empty())
    {
        QString currentFilename = _filesQueue.dequeue();
        extractBundleFile(currentFilename);
        return true;
    }
    else
    {
        _allFilesToProcessCount = 0;
        _processedFilesCount = 0;
        return false;
    }
}

void GUI_Extractor_TW3_BUNDLE::extractEnd()
{
    killExtractThread();
    _processedFilesCount++;

    if (!processNextBundleFile())
    {
        _ui->progressBar->setValue(_ui->progressBar->maximum());
        _ui->label_status->setText("State : End");
        updateExtractButton();
    }
}

void GUI_Extractor_TW3_BUNDLE::extractFail()
{
    killExtractThread();
    _processedFilesCount++;

    if (!processNextBundleFile())
    {
        _ui->progressBar->setValue(_ui->progressBar->maximum());
        _ui->label_status->setText("State : Fatal error during the extraction.");
        updateExtractButton();
    }
}
