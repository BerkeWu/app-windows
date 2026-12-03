// The application shell: left navigation, the 工作台 home page, automatic single/batch judgement for PLT→PDF, and
// 「返回工作台 = 新任务」(queue cleared, every parameter back to its default; saved batch templates and the header text stay).
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

#include "CanvasWidget.h"
#include "MainWindow.h"
#include "Pdf2PltPage.h"
#include "Stamp.h"
#include "Workbench.h"
#ifdef PLT_WITH_WM
#include "WatermarkPanel.h"
#endif

namespace {
bool isPlt(const QString& f) { return f.endsWith(".plt", Qt::CaseInsensitive); }
bool isPdf(const QString& f) { return f.endsWith(".pdf", Qt::CaseInsensitive); }
}  // namespace

QWidget* MainWindow::buildSidebar() {
    Q_INIT_RESOURCE(resources);
    auto* w = new QWidget; w->setObjectName("nav"); w->setFixedWidth(232);
    w->setStyleSheet("QWidget#nav{background:#0E2926;}QLabel{background:transparent;}"
                     "QPushButton{border:0;text-align:left;padding:11px 16px;border-radius:8px;color:#A9C4BF;background:transparent;font-size:14px;}"
                     "QPushButton:hover{background:#163D38;color:#fff;}QPushButton[on=\"true\"]{background:#0B7A70;color:#fff;font-weight:700;}");
    auto* l = new QVBoxLayout(w); l->setContentsMargins(14, 18, 14, 14); l->setSpacing(4);
    auto* head = new QHBoxLayout; head->setContentsMargins(4, 0, 0, 14);
    auto* ic = new QLabel; ic->setPixmap(QPixmap(":/icon.png").scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation)); head->addWidget(ic);
    auto* t = new QLabel(tr("好样格式转换")); t->setStyleSheet("color:#fff;font-size:16px;font-weight:700;"); head->addWidget(t); head->addStretch(1); l->addLayout(head);
    const QStringList names = {tr("工作台"), tr("PLT → PDF 排版"), tr("PDF → PLT 还原"), tr("水印处理（去水印）"), tr("添加水印")};
    for (int i = 0; i < 5; ++i) {
        nav_[i] = new QPushButton(names[i]); nav_[i]->setCursor(Qt::PointingHandCursor); nav_[i]->setFocusPolicy(Qt::NoFocus);
        l->addWidget(nav_[i]);   // NoFocus keeps keyboard focus (Ctrl+Enter etc.) inside the page
        connect(nav_[i], &QPushButton::clicked, this, [this, i] {
            switch (i) {
                case 0: goHome(); break;
                case 1: rootStack_->setCurrentIndex(0); break;
                case 2: showPdf2Plt(true); break;
                case 3: showWatermark(true); break;
                default: showStamp(true); break;
            }
        });
    }
    l->addStretch(1);
    auto* foot = new QLabel(tr("返回「工作台」会开始新任务")); foot->setStyleSheet("color:#6F8F89;font-size:11px;padding:0 6px;"); foot->setWordWrap(true); l->addWidget(foot);
#ifndef PLT_WITH_WM
    nav_[3]->hide(); nav_[4]->hide();
#endif
#ifndef PLT_WITH_P2P
    nav_[2]->hide();
#endif
    return w;
}

void MainWindow::updateSidebar() {
    if (!nav_[0]) return;
    QWidget* cur = rootStack_->currentWidget();
    int on = 1;
    if (cur == wb_) on = 0; else if (cur == p2pPage_ && p2pPage_) on = 2; else if (cur == wmPanelWidget()) on = 3; else if (cur == stampWidget()) on = 4;
    for (int i = 0; i < 5; ++i) { nav_[i]->setProperty("on", i == on); nav_[i]->style()->unpolish(nav_[i]); nav_[i]->style()->polish(nav_[i]); }
}

QWidget* MainWindow::wmPanelWidget() const {
#ifdef PLT_WITH_WM
    return wmPanel_;
#else
    return nullptr;
#endif
}
QWidget* MainWindow::stampWidget() const {
#ifdef PLT_WITH_WM
    return stampPanel_;
#else
    return nullptr;
#endif
}

QWidget* MainWindow::wrapShell(QWidget* content) {
    auto* shell = new QWidget; auto* h = new QHBoxLayout(shell); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(0);
    h->addWidget(buildSidebar()); h->addWidget(content, 1);
    wb_ = new Workbench; rootStack_->addWidget(wb_);
    connect(wb_, &Workbench::pickPlt, this, [this] {
        const QStringList f = QFileDialog::getOpenFileNames(this, tr("选择 PLT 文件（1 个走单文件，多个走批量）"), {}, tr("PLT 文件 (*.plt *.PLT);;所有文件 (*)"));
        if (!f.isEmpty()) openPltFiles(f);
    });
    connect(wb_, &Workbench::pickPltFolder, this, [this] { const QString d = QFileDialog::getExistingDirectory(this, tr("选择包含 PLT 文件的文件夹")); if (!d.isEmpty()) openPltFiles({d}); });
    connect(wb_, &Workbench::pickPdf, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, tr("选择 PDF"), {}, tr("PDF 文件 (*.pdf *.PDF)"));
        if (!f.isEmpty()) { showPdf2Plt(true); if (auto* p = pdf2pltPage()) p->loadPdf(f); }
    });
    connect(wb_, &Workbench::showRules, this, [this] {
        if (silent_) return;
        QMessageBox::information(this, tr("PDF → PLT 识别规则"), tr(
            "1. 页面上印有“行-列”编号（例如 2-3）时，按编号把每一页放到对应位置；缺少的格子由系统补成空白页。\n"
            "2. 没有编号时，按相邻页边缘线条的衔接情况自动判断行数、列数、排列顺序、封面页和页面重叠。\n"
            "3. 拼接前会清掉纸张边框、四角十字、页码框、5×5 cm 测试框和每页重复的标识；勾选「保留页面全部内容」则不清除。\n"
            "4. 输出为 1:1 的 PLT（每毫米 40 个单位）。识别结果可以在「拼接核对」里手动修改。"));
    });
#ifdef PLT_WITH_WM
    connect(wb_, &Workbench::pickWatermarkFiles, this, [this] {
        const QStringList f = QFileDialog::getOpenFileNames(this, tr("选择要去水印的 PDF / PLT"), {}, tr("PDF / PLT (*.pdf *.PDF *.plt *.PLT)"));
        if (!f.isEmpty()) { showWatermark(true); if (auto* p = watermarkPanel()) p->addFiles(f); }
    });
    connect(wb_, &Workbench::pickWatermarkFolder, this, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("选择包含 PDF / PLT 的文件夹"));
        if (!d.isEmpty()) { showWatermark(true); if (auto* p = watermarkPanel()) p->addFiles({d}); }
    });
    connect(wb_, &Workbench::pickStampFiles, this, [this] {
        const QStringList f = QFileDialog::getOpenFileNames(this, tr("选择要加水印的 PDF"), {}, tr("PDF 文件 (*.pdf *.PDF)"));
        if (!f.isEmpty()) { showStamp(true); if (auto* p = stampPanel()) p->addFiles(f); }
    });
#endif
    connect(wb_, &Workbench::filesDropped, this, &MainWindow::handleDropped);
    connect(rootStack_, &QStackedWidget::currentChanged, this, [this] { updateSidebar(); });
    updateSidebar();
    return shell;
}

void MainWindow::showHome() { rootStack_->setCurrentWidget(wb_); }
bool MainWindow::homeVisible() const { return wb_ && rootStack_->currentWidget() == wb_; }

bool MainWindow::hasTask() const {
    if (raw_ || !items_.isEmpty() || batch_) return true;
    if (p2pPage_ && (p2pPage_->recognised() || p2pPage_->busy())) return true;
#ifdef PLT_WITH_WM
    if (wmPanel_ && !wmPanel_->files().isEmpty()) return true;
    if (stampPanel_ && !stampPanel_->files().isEmpty()) return true;
#endif
    return false;
}

bool MainWindow::newTask() {
    if (parsing_ || exporting_) { notify(tr("提示"), tr("正在处理文件，请先等待完成或取消。")); return false; }
#ifdef PLT_WITH_WM
    if ((wmPanel_ && wmPanel_->busy()) || (stampPanel_ && stampPanel_->running())) { notify(tr("提示"), tr("水印任务进行中，请先等待完成。")); return false; }
#endif
    planTimer_.stop(); ++gen_;
    if (batch_) { batch_ = false; cur_ = -1; singleCtx_ = EditCtx(); }
    items_.clear(); clearSession(); bstep_ = 0; opts_ = BatchOptions();
    s_ = State(); tmpl_ = s_; tmplBefore_ = s_;       // every new task starts from the default parameters
    EditCtx e; e.s = s_; putCtx(e);
    canvas_->setGhost(false); canvas_->setView(nullptr); updateGridLocal(); rebuildThumbLists();
    refreshTable(); refreshBatchSummary(); batchChrome(); syncUi(); goStep(0);
    if (impInfo_) impInfo_->clear();
#ifdef PLT_WITH_WM
    if (wmPanel_) wmPanel_->clearQueue();
    if (stampPanel_) stampPanel_->clearQueue();
#endif
    if (p2pPage_) p2pPage_->reset();
    return true;
}

void MainWindow::goHome() {
    if (homeVisible()) return;
    if (hasTask() && !silent_ && !ask(tr("开始新任务"), tr("返回工作台会清空当前任务：文件队列清空，参数恢复默认（已保存的批量参数模板和页眉文字保留）。\n确定返回吗？"), true)) return;
    if (!newTask()) return;
    showHome();
}

// 1 file → the single-file flow, 2+ files or any folder → the batch flow
void MainWindow::openPltFiles(const QStringList& paths) {
    QStringList files; bool folder = false;
    for (const QString& p : paths) { const QFileInfo fi(p); if (fi.isDir()) folder = true; else if (isPlt(p)) files << p; }
    if (files.isEmpty() && !folder) { notify(tr("无法导入"), tr("仅支持 .plt 文件。")); return; }
    rootStack_->setCurrentIndex(0);
    if (batch_) { addBatchFiles(paths); return; }
    if (!folder && files.size() == 1) { loadFile(files[0]); return; }
    setBatchMode(true);
    addBatchFiles(paths);
}

void MainWindow::handleDropped(const QStringList& paths) {
    QStringList plt, pdf;
    for (const QString& p : paths) { const QFileInfo fi(p); if (fi.isDir() || isPlt(p)) plt << p; else if (isPdf(p)) pdf << p; }
    if (!plt.isEmpty()) { openPltFiles(plt); return; }
    if (pdf.isEmpty()) { notify(tr("无法导入"), tr("仅支持 .plt 和 .pdf 文件。")); return; }
    if (silent_) { showPdf2Plt(true); if (auto* p = pdf2pltPage()) p->loadPdf(pdf[0]); return; }
    QMessageBox box(this); box.setWindowTitle(tr("这个 PDF 要做什么？")); box.setText(tr("已拖入 %1 个 PDF，请选择处理方式：").arg(pdf.size()));
    auto* b1 = box.addButton(tr("PDF → PLT 还原"), QMessageBox::AcceptRole);
    QAbstractButton *b2 = nullptr, *b3 = nullptr;
#ifdef PLT_WITH_WM
    b2 = box.addButton(tr("去水印"), QMessageBox::AcceptRole); b3 = box.addButton(tr("添加水印"), QMessageBox::AcceptRole);
#endif
    box.addButton(tr("取消"), QMessageBox::RejectRole); box.exec();
    if (box.clickedButton() == b1) { showPdf2Plt(true); if (auto* p = pdf2pltPage()) p->loadPdf(pdf[0]); }
#ifdef PLT_WITH_WM
    else if (b2 && box.clickedButton() == b2) { showWatermark(true); if (auto* p = watermarkPanel()) p->addFiles(pdf); }
    else if (b3 && box.clickedButton() == b3) { showStamp(true); if (auto* p = stampPanel()) p->addFiles(pdf); }
#endif
}
