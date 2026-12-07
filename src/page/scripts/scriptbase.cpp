/***************************************************************************************************
 * Copyright 2025-2025 x-tools-author(x-tools@outlook.com). All rights reserved.
 *
 * The file is encoded using "utf8 with bom", it is a part of eTools project.
 *
 * eTools is licensed according to the terms in the file LICENCE(GPL V3) in the root of the source
 * code directory.
 **************************************************************************************************/
#include "scriptbase.h"
#include "ui_scriptbase.h"

#include <QDesktopServices>
#include <QDir>
#include <QInputDialog>
#include <QMessageBox>

#include "common/xapp.h"

#include "scriptrunner.h"
#include "utilities/compatibility.h"
#include "utilities/iconengine.h"

ScriptBase::ScriptBase(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ScriptBase)
{
    ui->setupUi(this);
    connect(ui->comboBoxFile,
            xComboBoxIndexChanged,
            this,
            &ScriptBase::onScriptComboBoxCurrentIndexChanged);
    connect(ui->toolButtonRun, &QToolButton::clicked, this, &ScriptBase::onRunButtonClicked);
    connect(ui->toolButtonNew, &QToolButton::clicked, this, &ScriptBase::onNewButtonClicked);
    connect(ui->toolButtonDir, &QToolButton::clicked, this, &ScriptBase::onOpenButtonClicked);
    connect(ui->toolButtonRefresh, &QToolButton::clicked, this, &ScriptBase::onRefreshButtonClicked);
    connect(ui->toolButtonHelp, &QToolButton::clicked, this, &ScriptBase::onHelpButtonClicked);
    connect(ui->textEditScript, &QTextEdit::textChanged, this, &ScriptBase::onScriptTextChanged);

    ui->toolButtonClearLog->setIcon(xIcon(":/res/icons/mop.svg"));
    ui->toolButtonDir->setIcon(xIcon(":/res/icons/folder.svg"));
    ui->toolButtonHelp->setIcon(xIcon(":/res/icons/help.svg"));
    ui->toolButtonNew->setIcon(xIcon(":/res/icons/add.svg"));
    ui->toolButtonRefresh->setIcon(xIcon(":/res/icons/restart_alt.svg"));
    ui->toolButtonRun->setIcon(xIcon(":/res/icons/play_arrow.svg"));

    onRunnerFinished();
}

ScriptBase::~ScriptBase()
{
    delete ui;
}

void ScriptBase::loadScripts()
{
    ui->comboBoxFile->clear();
    loadScriptsApp();
    loadScriptsUser();
}

void ScriptBase::onBytesRead(const QByteArray &data)
{
    if (m_runner) {
        m_runner->onBytesRead(data);
    }
}

void ScriptBase::aboutToClose()
{
    stopRunner();
}

void ScriptBase::load(const QJsonObject &obj)
{
    ScriptBaseParameterKeys keys;
    int index = obj.value(keys.scriptIndex).toInt(0);
    if (index >= 0 && index < ui->comboBoxFile->count()) {
        ui->comboBoxFile->setCurrentIndex(index);
    }

    onScriptComboBoxCurrentIndexChanged();
}

QJsonObject ScriptBase::save()
{
    QJsonObject obj;
    ScriptBaseParameterKeys keys;
    obj.insert(keys.scriptIndex, ui->comboBoxFile->currentIndex());
    return obj;
}

QTextDocument *ScriptBase::scriptDocument() const
{
    return ui->textEditScript->document();
}

QStringList ScriptBase::ignoredFiles() const
{
    return QStringList();
}

QString ScriptBase::applicationScriptDir()
{
    QString appDir = QApplication::applicationDirPath();
#if defined(Q_OS_MACOS)
    appDir += QString("/../Resources");
#endif
    QString dir = appDir + QString("/scripts/") + scriptDir();
    return dir;
}

QString ScriptBase::userScriptDir()
{
    QString dri = xAPP->settingsPath() + QString("/scripts/") + scriptDir();
    QDir d(dri);
    if (!d.exists()) {
        d.mkpath(dri);
    }
    return dri;
}

void ScriptBase::loadScriptsUser()
{
    QString dir = userScriptDir();
    loadScriptsFromDir(dir);
}

void ScriptBase::loadScriptsApp()
{
    QString dir = applicationScriptDir();
    loadScriptsFromDir(dir);
}

void ScriptBase::loadScriptsFromDir(const QString &dir)
{
    QDir d(dir);
    if (!d.exists()) {
        return;
    }

    QStringList filters;
    filters << ("*." + scriptSuffix());
    QFileInfoList files = d.entryInfoList(filters, QDir::Files | QDir::Readable, QDir::Name);
    QStringList ignored = ignoredFiles();
    for (const QFileInfo &f : files) {
        const QString fileName = f.baseName();
        if (ignored.contains(f.fileName(), Qt::CaseInsensitive)) {
            continue;
        }

        ui->comboBoxFile->addItem(fileName, f.absoluteFilePath());
    }
}

void ScriptBase::onScriptComboBoxCurrentIndexChanged()
{
    const QString fileName = ui->comboBoxFile->currentData().toString();
    if (fileName.isEmpty()) {
        ui->textEditScript->clear();
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        ui->textEditScript->clear();
        return;
    }

    QByteArray ba = file.readAll();
    ui->textEditScript->setPlainText(QString::fromUtf8(ba));
    file.close();
}

void ScriptBase::onRunButtonClicked(bool checked)
{
    if (m_runner) {
        stopRunner();
    } else {
        startRunner();
    }
}

void ScriptBase::onNewButtonClicked()
{
    QString txt = QInputDialog::getText(nullptr,
                                        tr("New Script"),
                                        tr("Please input the script name:"),
                                        QLineEdit::Normal,
                                        QString("NewScript"),
                                        nullptr,
                                        Qt::WindowCloseButtonHint);
    if (txt.isEmpty()) {
        return;
    }

    if (!txt.endsWith('.' + scriptSuffix())) {
        txt += '.' + scriptSuffix();
    }

    QString filePath = userScriptDir();
    filePath += "/";
#if 0
    filePath += scriptDir();
    filePath += "/";
#endif
    filePath += txt;
    QFile file(filePath);
    if (file.exists()) {
        QMessageBox::warning(this,
                             tr("File Exists"),
                             tr("The file \"%1\" already exists.").arg(txt));
        return;
    }

    QString fileName = file.fileName();
    QFileInfo fi(fileName);
    ui->comboBoxFile->addItem(fi.baseName(), fileName);
    ui->comboBoxFile->setCurrentIndex(ui->comboBoxFile->count() - 1);
    if (file.open(QFlag(QIODevice::OpenModeFlag::WriteOnly))) {
        file.close();
    }
}

void ScriptBase::onOpenButtonClicked()
{
    QDesktopServices::openUrl(QUrl(userScriptDir()));
}

void ScriptBase::onRefreshButtonClicked()
{
    loadScripts();
}

void ScriptBase::onHelpButtonClicked()
{
    QString url = helpUrl();
    if (url.isEmpty()) {
        return;
    }

    QDesktopServices::openUrl(QUrl(url));
}

void ScriptBase::startRunner()
{
    stopRunner();

    m_runner = newRunner();
    if (!m_runner) {
        return;
    }

    connect(m_runner, &QThread::finished, this, &ScriptBase::onRunnerFinished);
    connect(m_runner, &QThread::started, this, &ScriptBase::onRunnerStarted);
    connect(m_runner, &ScriptRunner::logOutput, ui->textBrowserLog, &QTextBrowser::append);
    connect(m_runner, &ScriptRunner::invokeWrite, this, &ScriptBase::invokeWrite);

    const QString fileName = ui->comboBoxFile->currentData().toString();
    m_runner->execute(fileName);
}

void ScriptBase::stopRunner()
{
    if (m_runner) {
        m_runner->requestInterruption();
        m_runner->exit();
        m_runner->wait();
        m_runner->deleteLater();
        m_runner = nullptr;
    }
}

void ScriptBase::updateUiEnabled(bool running)
{
    ui->toolButtonNew->setEnabled(!running);
    ui->toolButtonRefresh->setEnabled(!running);
    ui->textEditScript->setEnabled(!running);
    ui->comboBoxFile->setEnabled(!running);
    ui->toolButtonRefresh->setEnabled(!running);
}

void ScriptBase::onRunnerStarted()
{
    ui->toolButtonRun->setEnabled(true);
    updateUiEnabled(true);

#if QT_VERSION < QT_VERSION_CHECK(6, 7, 0)
    ui->toolButtonRun->setIcon(qApp->style()->standardIcon(QStyle::SP_MediaStop));
#else
    ui->toolButtonRun->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackStop));
#endif
    ui->toolButtonRun->setToolTip(tr("Stop the script"));
}

void ScriptBase::onRunnerFinished()
{
    stopRunner();

    ui->toolButtonRun->setEnabled(true);
    updateUiEnabled(false);

#if QT_VERSION < QT_VERSION_CHECK(6, 7, 0)
    ui->toolButtonRun->setIcon(qApp->style()->standardIcon(QStyle::SP_MediaPlay));
#else
    ui->toolButtonRun->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::MediaPlaybackStart));
#endif
    ui->toolButtonRun->setToolTip(tr("Run the script"));
}

void ScriptBase::onScriptTextChanged()
{
    QString fileName = ui->comboBoxFile->currentData().toString();
    QString txt = ui->textEditScript->toPlainText();
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QByteArray ba = txt.toUtf8();
    file.write(ba);
    file.close();
}
