// Offscreen test of the PDF→PLT 还原 page: render + recognise (labels / automatic), preview, export, reset.
#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "MainWindow.h"
#include "Pdf2PltPage.h"

static bool waitFor(const std::function<bool()>& f, int ms = 240000) { QElapsedTimer t; t.start(); while (!f() && t.elapsed() < ms) QTest::qWait(50); return f(); }

class P2pGuiTest : public QObject {
    Q_OBJECT
    QString data_;
private slots:
    void initTestCase() { data_ = qEnvironmentVariable("P2P_DATA"); QVERIFY(!data_.isEmpty()); }
    void autoLayoutSevenSheets() {
        Pdf2PltPage page; page.show();
        page.loadPdf(data_ + "/auto_7pages.pdf");
        QVERIFY(waitFor([&] { return page.recognised(); }));
        QCOMPARE(page.step(), 1);
        QCOMPARE(page.pageCount(), 7);
        QCOMPARE(page.rows() * page.cols(), 7);
        QVERIFY(!page.labelled());
        QTemporaryDir d; const QString out = d.filePath("o.plt");
        QCOMPARE(page.generate(out), out);
        QVERIFY(page.resultWidthMm() > 250 && page.resultWidthMm() < 340);
        QVERIFY(page.resultHeightMm() > 1250 && page.resultHeightMm() < 1450);
        QFile f(out); QVERIFY(f.open(QIODevice::ReadOnly)); const QByteArray b = f.readAll();
        QVERIFY(b.startsWith("IN;")); QVERIFY(b.count("\nPD") > 2500);
    }
    void labelledGrid() {
        Pdf2PltPage page; page.show();
        page.loadPdf(data_ + "/labels_4x5.pdf");
        QVERIFY(waitFor([&] { return page.recognised(); }));
        QVERIFY(page.labelled()); QCOMPARE(page.rows(), 4); QCOMPARE(page.cols(), 5);
        if (qEnvironmentVariableIsSet("P2P_SHOT")) page.grab().save(qEnvironmentVariable("P2P_SHOT") + ".grid.png");
        QSignalSpy sp(&page, &Pdf2PltPage::previewReady);
        QMetaObject::invokeMethod(&page, "previewForTest");   // same path as the 「下一步」 button
        QVERIFY(waitFor([&] { return page.hasResult(); }));
        QCOMPARE(page.step(), 2);
        if (qEnvironmentVariableIsSet("P2P_SHOT")) page.grab().save(qEnvironmentVariable("P2P_SHOT"));
        QVERIFY(page.resultWidthMm() > 900 && page.resultWidthMm() < 1050);
    }
    void resetRestoresDefaults() {
        Pdf2PltPage page; page.show();
        page.loadPdf(data_ + "/auto_7pages.pdf");
        QVERIFY(waitFor([&] { return page.recognised(); }));
        page.reset();
        QVERIFY(!page.recognised()); QCOMPARE(page.step(), 0); QCOMPARE(page.pageCount(), 0);
    }
    void modeButtonOpensPage() {
        MainWindow w; w.show();
        QVERIFY(!w.pdf2pltVisible()); w.showPdf2Plt(true); QVERIFY(w.pdf2pltVisible()); w.showPdf2Plt(false); QVERIFY(!w.pdf2pltVisible());
    }
};
QTEST_MAIN(P2pGuiTest)
#include "test_p2pgui.moc"
