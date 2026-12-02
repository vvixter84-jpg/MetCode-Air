#include "meteorrunner.h"

#include "lang/meteor_interpreter.h"
#include "lang/meteor_lexer.h"
#include "lang/meteor_parser.h"

#include <QMutexLocker>
#include <QThread>

MeteorWorker::MeteorWorker(QString source, QObject *parent)
    : QThread(parent), source_(std::move(source))
{
}

void MeteorWorker::submitInput(const QString &value)
{
    QMutexLocker locker(&inputMutex_);
    input_ = value;
    hasInput_ = true;
    inputCondition_.wakeAll();
}

void MeteorWorker::requestStop()
{
    stop_.store(true);
    QMutexLocker locker(&inputMutex_);
    inputCondition_.wakeAll();
}

void MeteorWorker::run()
{
    QElapsedTimer timer;
    timer.start();
    QString status = "ok";
    MeteorInterpreter interpreter;

    try {
        const QVector<Token> tokens = MeteorLexer(source_).tokenize();
        const Program program = MeteorParser(tokens).parse();

        interpreter.setOutput([this](const QString &text) {
            if (!text.isEmpty()) {
                emit output(text);
            }
        });
        interpreter.setStopRequested([this] { return stop_.load(); });
        interpreter.setInput([this]() {
            emit inputRequested();
            QMutexLocker locker(&inputMutex_);
            while (!hasInput_ && !stop_.load()) {
                inputCondition_.wait(&inputMutex_, 100);
            }
            if (stop_.load()) {
                throw MeteorError(MeteorErrorKind::Aborted,
                                  "выполнение остановлено");
            }
            const QString value = input_;
            input_ = QString();
            hasInput_ = false;
            return value;
        });

        interpreter.run(program);
    } catch (const MeteorError &error) {
        if (error.kind() == MeteorErrorKind::Aborted) {
            status = "stopped";
        } else {
            status = "error";
            emit problem(error.message(), error.line(), error.column());
        }
    } catch (const std::exception &error) {
        status = "error";
        emit problem(QString::fromUtf8(error.what()), -1, -1);
    }

    // Холст отдаём даже при ошибке, если //window уже успел выполниться.
    if (interpreter.hasCanvas()) {
        emit canvasReady(interpreter.canvasRows(),
                         interpreter.canvasWidth(),
                         interpreter.canvasHeight());
    }

    emit done(status, timer.elapsed() / 1000.0);
}

MeteorRunner::MeteorRunner(QObject *parent)
    : QObject(parent)
{
}

MeteorRunner::~MeteorRunner()
{
    if (worker_ && worker_->isRunning()) {
        worker_->requestStop();
        worker_->wait(3000);
        if (worker_->isRunning()) {
            worker_->terminate();
            worker_->wait(1000);
        }
    }
}

void MeteorRunner::run(const QString &source)
{
    if (running_) {
        return;
    }
    running_ = true;

    auto *worker = new MeteorWorker(source);
    worker_ = worker;
    connect(worker, &MeteorWorker::output,
            this, &MeteorRunner::output);
    connect(worker, &MeteorWorker::inputRequested,
            this, &MeteorRunner::inputRequested);
    connect(worker, &MeteorWorker::canvasReady,
            this, &MeteorRunner::canvasReady);
    connect(worker, &MeteorWorker::problem,
            this, &MeteorRunner::problem);
    connect(worker, &MeteorWorker::done, this,
            [this](const QString &status, double elapsed) {
                running_ = false;
                emit finished(status, elapsed);
            });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QThread::finished, this, [this, worker] {
        if (worker_ == worker) {
            worker_ = nullptr;
        }
    });
    worker->start();
}

void MeteorRunner::submitInput(const QString &value)
{
    if (worker_ && worker_->isRunning()) {
        worker_->submitInput(value);
    }
}

void MeteorRunner::stop()
{
    if (worker_ && worker_->isRunning()) {
        worker_->requestStop();
    }
}
