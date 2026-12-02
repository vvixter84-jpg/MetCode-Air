#include "pythonrunner.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcessEnvironment>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

PythonRunner::PythonRunner(QObject *parent)
    : QObject(parent)
{
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    connect(&process_, &QProcess::readyReadStandardOutput,
            this, &PythonRunner::readLines);
    connect(&process_, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) {
                    emit backendError(
                        "Не удалось запустить Python-бэкенд MetCode.");
                }
            });
    connect(&process_, &QProcess::finished, this,
            [this](int code, QProcess::ExitStatus status) {
                if (running_) {
                    running_ = false;
                    emit backendError(
                        QString("Бэкенд завершился (%1, код %2).")
                            .arg(status == QProcess::CrashExit
                                     ? "crash" : "exit")
                            .arg(code));
                    emit finished("error", 0.0);
                }
                started_ = false;
            });
}

PythonRunner::~PythonRunner()
{
    if (process_.state() != QProcess::NotRunning) {
        process_.kill();
        process_.waitForFinished(1000);
    }
}

void PythonRunner::ensureStarted()
{
    if (started_ && process_.state() != QProcess::NotRunning) {
        return;
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString backendExe =
        appDir + "/backend/meteor-backend/meteor-backend.exe";
    const QString backendScript = appDir + "/backend/server.py";

    if (QFileInfo::exists(backendExe)) {
        process_.setProgram(backendExe);
        process_.setArguments({});
        process_.setWorkingDirectory(appDir + "/backend");
    } else {
        QString python = qEnvironmentVariable("METCODE_PYTHON");
        if (python.isEmpty()) {
            python = "python";
        }
        process_.setProgram(python);
        process_.setArguments({backendScript});
        process_.setWorkingDirectory(appDir + "/backend");
    }

#ifdef Q_OS_WIN
    process_.setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments *args) {
            args->flags |= CREATE_NO_WINDOW;
        });
#endif

    process_.start();
    if (!process_.waitForStarted(4000)) {
        started_ = false;
        emit backendError("Python-бэкенд не запустился.");
        return;
    }
    started_ = true;
    buffer_.clear();
}

void PythonRunner::run(const QString &source)
{
    ensureStarted();
    if (!started_) {
        emit finished("error", 0.0);
        return;
    }
    running_ = true;
    QJsonObject object;
    object.insert("type", "run");
    object.insert("source", source);
    send(object);
}

void PythonRunner::submitInput(const QString &value)
{
    QJsonObject object;
    object.insert("type", "input");
    object.insert("value", value);
    send(object);
}

void PythonRunner::stop()
{
    if (!running_) {
        return;
    }
    QJsonObject object;
    object.insert("type", "stop");
    send(object);
    QTimer::singleShot(1500, this, [this] {
        if (running_ && process_.state() != QProcess::NotRunning) {
            process_.kill();
        }
    });
}

void PythonRunner::send(const QJsonObject &object)
{
    if (process_.state() == QProcess::NotRunning) {
        return;
    }
    QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    data.append('\n');
    process_.write(data);
    process_.waitForBytesWritten(100);
}

void PythonRunner::readLines()
{
    buffer_.append(process_.readAllStandardOutput());
    while (true) {
        const int index = buffer_.indexOf('\n');
        if (index < 0) {
            break;
        }
        const QByteArray line = buffer_.left(index).trimmed();
        buffer_.remove(0, index + 1);
        if (line.isEmpty()) {
            continue;
        }
        QJsonParseError error;
        const QJsonDocument document =
            QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError
            || !document.isObject()) {
            continue;
        }
        handleMessage(document.object());
    }
}

void PythonRunner::handleMessage(const QJsonObject &message)
{
    const QString type = message.value("type").toString();
    if (type == "output") {
        emit output(message.value("text").toString());
    } else if (type == "input_request") {
        emit inputRequested();
    } else if (type == "canvas") {
        QStringList rows;
        for (const QJsonValue &value : message.value("rows").toArray()) {
            rows.append(value.toString());
        }
        emit canvasReady(rows, message.value("width").toInt(),
                         message.value("height").toInt());
    } else if (type == "error") {
        emit problem(message.value("message").toString(),
                     message.value("line").toInt(),
                     message.value("column").toInt());
    } else if (type == "done") {
        running_ = false;
        const QJsonObject error = message.value("error").toObject();
        if (!error.isEmpty()) {
            emit problem(error.value("message").toString(),
                         error.value("line").toInt(-1),
                         error.value("column").toInt(-1));
        }
        emit finished(message.value("status").toString(),
                      message.value("elapsed").toDouble());
    }
}
