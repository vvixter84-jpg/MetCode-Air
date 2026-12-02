#pragma once

#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QStringList>

class PythonRunner : public QObject {
    Q_OBJECT
public:
    explicit PythonRunner(QObject *parent = nullptr);
    ~PythonRunner() override;

    void run(const QString &source);
    void submitInput(const QString &value);
    void stop();
    bool isRunning() const { return running_; }

signals:
    void output(const QString &text);
    void inputRequested();
    void canvasReady(const QStringList &rows, int width, int height);
    void problem(const QString &message, int line, int column);
    void finished(const QString &status, double elapsed);
    void backendError(const QString &message);

private:
    void ensureStarted();
    void send(const QJsonObject &object);
    void readLines();
    void handleMessage(const QJsonObject &message);

    QProcess process_;
    QByteArray buffer_;
    bool running_ = false;
    bool started_ = false;
};
