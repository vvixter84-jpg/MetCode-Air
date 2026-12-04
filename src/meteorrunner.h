#pragma once

#include <QElapsedTimer>
#include <QMutex>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QThread>
#include <QWaitCondition>
#include <atomic>

// Рабочий поток одного запуска METEOR.
// Интерпретатор работает здесь, а UI получает только сигналы.
class MeteorWorker : public QThread {
    Q_OBJECT
public:
    explicit MeteorWorker(QString source, QObject *parent = nullptr);

    void submitInput(const QString &value);
    void requestStop();

signals:
    void output(const QString &text);
    void inputRequested();
    void clearTerminal();
    void canvasReady(const QStringList &rows, int width, int height);
    void problem(const QString &message, int line, int column);
    void done(const QString &status, double elapsed);

protected:
    void run() override;

private:
    QString source_;
    QMutex inputMutex_;
    QWaitCondition inputCondition_;
    QString input_;
    bool hasInput_ = false;
    std::atomic_bool stop_{false};
};

// Публичный фасад рантайма METEOR для Workspace.
// API намеренно совпадает с прежним PythonRunner, чтобы UI не зависел
// от того, на чём написан язык.
class MeteorRunner : public QObject {
    Q_OBJECT
public:
    explicit MeteorRunner(QObject *parent = nullptr);
    ~MeteorRunner() override;

    void run(const QString &source);
    void submitInput(const QString &value);
    void stop();
    bool isRunning() const { return running_; }

signals:
    void output(const QString &text);
    void inputRequested();
    void clearTerminal();
    void canvasReady(const QStringList &rows, int width, int height);
    void problem(const QString &message, int line, int column);
    void finished(const QString &status, double elapsed);

private:
    QPointer<MeteorWorker> worker_;
    bool running_ = false;
};
