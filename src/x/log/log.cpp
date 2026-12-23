/***************************************************************************************************
 * Copyright 2026-2026 x-tools-author(x-tools@outlook.com). All rights reserved.
 *
 * The file is encoded using "utf8 with bom", it is a part of xTools project.
 *
 * xTools is licensed according to the terms in the file LICENCE(GPL V3) in the root of the source
 * code directory.
 **************************************************************************************************/
#include "log.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QMetaObject>
#include <QPointer>
#include <QThread>
#include <QTimer>

#include "logfilter.h"
#include "logmodel.h"
#include "logview.h"

namespace xLog {

class LogPrivate : public QObject
{
public:
    LogPrivate(Log* q_ptr)
        : QObject(q_ptr)
        , q(q_ptr)
    {
        m_model = new LogModel(q);
        m_filter = new LogFilter(q);
        m_filter->setSourceModel(m_model);
    }
    ~LogPrivate() override
    {
        // The view is reparented into the xLog page's layout, so it is normally destroyed with
        // the main window, long before this (singleton) object. QPointer keeps us from calling
        // deleteLater() on a dangling pointer, which used to abort the app on quit.
        // deleteLater() is useless here anyway: the event loop has already stopped.
        if (!m_logView.isNull() && m_logView->parent() == nullptr) {
            delete m_logView;
        }
        m_logView = nullptr;
    }

public:
    QPointer<LogView> m_logView;
    LogModel* m_model{nullptr};
    LogFilter* m_filter{nullptr};

private:
    Log* q{nullptr};
};

Log::Log(QObject* parent)
    : QObject(parent)
{
    d = new LogPrivate(this);
}

Log::~Log()
{
    // Destroy the private object while this object is still alive.
    delete d;
    d = nullptr;
}

Log& Log::singleton()
{
    static Log instance;
    return instance;
}

void Log::messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    // Qt may still emit messages after QCoreApplication has been destroyed. Ignore them: the
    // Log singleton and its model/view are no longer valid at that point.
    if (!QCoreApplication::instance()) {
        return;
    }

    QString category = QString::fromUtf8(context.category);
    xLogMgr.addLogMessage(type, category, msg, QDateTime::currentDateTime());
}

QWidget* Log::logView() const
{
    if (d->m_logView.isNull()) {
        d->m_logView = new LogView();
        d->m_logView->setModel(d->m_filter);
#if 1
        qCDebug(xLogLoggingCategory) << "This is a debug message from xTools Log module.";
        qCInfo(xLogLoggingCategory) << "This is an info message from xTools Log module.";
        qCWarning(xLogLoggingCategory) << "This is a warning message from xTools Log module.";
        qCCritical(xLogLoggingCategory) << "This is a critical message from xTools Log module.";
#endif
    }

    return d->m_logView.data();
}

void Log::addLogMessage(QtMsgType type,
                        const QString& category,
                        const QString& message,
                        const QDateTime& timestamp)
{
    if (!d || !QCoreApplication::instance()) {
        return;
    }

    // The Qt message handler is global: it can be called from any worker thread, while the item
    // model and its view must only be touched from the thread this object lives in (the GUI
    // thread). Marshal the call instead of emitting model signals from a foreign thread.
    if (QThread::currentThread() != thread()) {
        auto handler = [this, type, category, message, timestamp]() {
            addLogMessage(type, category, message, timestamp);
        };
#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
        QMetaObject::invokeMethod(this, handler, Qt::QueuedConnection);
#else
        QTimer::singleShot(0, this, handler);
#endif
        return;
    }

    if (!d->m_logView.isNull() && d->m_logView->isDisableLog()) {
        return;
    }

    d->m_model->addLogMessage(LogModel::LogMessageItem{timestamp, type, category, message});
    if (!d->m_logView.isNull()) {
        d->m_logView->addLogCategory(category);
    }
}

QJsonObject Log::save()
{
    QJsonObject obj;
    obj.insert("logView", d->m_logView.isNull() ? QJsonObject{} : d->m_logView->save());
    return obj;
}

void Log::load(const QJsonObject& obj)
{
    if (obj.contains("logView") && !d->m_logView.isNull()) {
        d->m_logView->load(obj.value("logView").toObject());
    }
}

} // namespace xLog