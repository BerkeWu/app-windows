// Shell behaviour: automatic single/batch judgement, 返回工作台 = 新任务 (defaults restored, queue cleared), persistent header text.
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QPushButton>
#include "MainWindow.h"
#include "State.h"
#include "Workbench.h"

static bool waitFor(const std::function<bool()>& f, int ms = 60000) { QElapsedTimer t; t.start(); while (!f() && t.elapsed() < ms) QTest::qWait(30); return f(); }

class ShellTest : public QObject {
    Q_OBJECT
    QString data_;
    QStringList plts_;
private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName("HaoyangPatternTest"); QCoreApplication::setApplicationName("ShellTest");
        data_ = qEnvironmentVariable("PLT_DATA"); QVERIFY(!data_.isEmpty());
        for (const QString& n : QDir(data_).entryList({"*.plt"}, QDir::Files)) plts_ << QDir(data_).filePath(n);
        QVERIFY(plts_.size() >= 3);
    }
    void startsAtWorkbenchWhenAsked() {
        MainWindow w; w.setSilent(true); w.resize(1360, 820); w.show(); QVERIFY(!w.homeVisible()); w.showHome(); QVERIFY(w.homeVisible());
        if (qEnvironmentVariableIsSet("SHELL_SHOT")) { for (auto* b : w.findChildren<QPushButton*>()) if (b->text().contains("工作台") || b->text().contains("还原")) qWarning() << b->text() << b->isVisible() << b->geometry(); QTest::qWait(300); w.grab().save(qEnvironmentVariable("SHELL_SHOT") + "_home.png"); w.showPdf2Plt(true); QTest::qWait(200); w.grab().save(qEnvironmentVariable("SHELL_SHOT") + "_p2p.png"); }
    }
    void oneFileIsSingleManyIsBatch() {
        MainWindow w; w.setSilent(true); w.show();
        w.openPltFiles({plts_[0]});
        QVERIFY(waitFor([&] { return w.pageCount() > 0; }));
        QVERIFY(!w.batchMode()); QVERIFY(!w.homeVisible());
        w.newTask(); QVERIFY(!w.batchMode());
        w.openPltFiles({plts_[0], plts_[1]});
        QVERIFY(w.batchMode()); QCOMPARE(w.batchItems().size(), 2);
        w.newTask(); QVERIFY(!w.batchMode()); QCOMPARE(w.batchItems().size(), 0);
        w.openPltFiles({data_});   // a folder → batch
        QVERIFY(w.batchMode()); QVERIFY(w.batchItems().size() >= 3);
    }
    void homeStartsNewTaskWithDefaults() {
        MainWindow w; w.setSilent(true); w.show();
        w.openPltFiles({plts_[0]});
        QVERIFY(waitFor([&] { return w.pageCount() > 0; }));
        w.edit([](State& s) { s.ignoreFrame = false; s.landscape = !s.landscape; s.margin = 33; });
        QVERIFY(!(w.state() == State()));
        w.goHome();
        QVERIFY(w.homeVisible()); QVERIFY(!w.hasTask());
        QVERIFY(w.state().ignoreFrame);                       // 忽略纸张边框 default on
        QVERIFY(w.state() == State());                         // every parameter back to its default
        QCOMPARE(w.pageCount(), 0);
        w.openPltFiles({plts_[0], plts_[1]}); QVERIFY(w.batchMode());
        w.goHome(); QVERIFY(!w.batchMode()); QCOMPARE(w.batchItems().size(), 0);
    }
    void headerTextSurvivesNewTask() {
        MainWindow w; w.setSilent(true); w.show();
        w.setHeaderMark(QStringLiteral("我的页眉"));
        w.openPltFiles({plts_[0]}); QVERIFY(waitFor([&] { return w.pageCount() > 0; }));
        w.goHome();
        QCOMPARE(headerMarkRef(), QStringLiteral("我的页眉"));
        MainWindow w2; w2.setSilent(true);
        QCOMPARE(headerMarkRef(), QStringLiteral("我的页眉"));   // persisted for the next start too
        w.setHeaderMark(defaultHeaderMark());
    }
};
QTEST_MAIN(ShellTest)
#include "test_shell.moc"
