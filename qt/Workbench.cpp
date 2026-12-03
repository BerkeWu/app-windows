#include "Workbench.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>

namespace {
const char* kPrimary = "QPushButton{background:#0B7A70;border:0;color:#fff;border-radius:8px;padding:0 18px;font-weight:600;}QPushButton:hover{background:#0A6A61;}";
const char* kPlain = "QPushButton{background:#fff;border:1px solid #CBD5D1;color:#14201E;border-radius:8px;padding:0 16px;}QPushButton:hover{border-color:#0B7A70;}";
QPushButton* mk(const QString& t, bool primary, int h) {
    auto* b = new QPushButton(t); b->setFixedHeight(h); b->setCursor(Qt::PointingHandCursor); b->setStyleSheet(primary ? kPrimary : kPlain); return b;
}
QLabel* label(const QString& t, int px, bool bold, const char* color, bool wrap = false) {
    auto* l = new QLabel(t); l->setWordWrap(wrap);
    l->setStyleSheet(QStringLiteral("font-size:%1px;%2color:%3;background:transparent;").arg(px).arg(bold ? "font-weight:700;" : "").arg(color));
    return l;
}
QFrame* card(bool hi, int vpad) {
    auto* f = new QFrame; f->setObjectName("wbCard");
    f->setStyleSheet(hi ? "QFrame#wbCard{background:#fff;border:1px solid #0B7A70;border-radius:14px;}" : "QFrame#wbCard{background:#fff;border:1px solid #DDE4E1;border-radius:14px;}");
    Q_UNUSED(vpad); return f;
}
}  // namespace

Workbench::Workbench(QWidget* parent) : QWidget(parent) {
    setAcceptDrops(true);
    setStyleSheet("QWidget#wbRoot{background:#F4F6F5;}");
    auto* outer = new QVBoxLayout(this); outer->setContentsMargins(0, 0, 0, 0);
    auto* sc = new QScrollArea; sc->setWidgetResizable(true); sc->setFrameShape(QFrame::NoFrame); outer->addWidget(sc);
    auto* root = new QWidget; root->setObjectName("wbRoot"); sc->setWidget(root);
    auto* v = new QVBoxLayout(root); v->setContentsMargins(40, 32, 40, 32); v->setSpacing(22);
    v->addWidget(label(tr("想转换什么？"), 28, true, "#14201E"));
    v->addWidget(label(tr("在 PLT 与 PDF 之间转换纸样：排版成可打印的 PDF，或把拼接打印的 PDF 还原成 1:1 的 PLT。"), 14, false, "#51605C", true));

    auto* big = new QHBoxLayout; big->setSpacing(20); v->addLayout(big);
    {   // PLT → PDF
        auto* c = card(false, 24); auto* l = new QVBoxLayout(c); l->setContentsMargins(24, 24, 24, 24); l->setSpacing(10);
        l->addWidget(label("PLT → PDF", 12, true, "#0B7A70")); l->addWidget(label(tr("多规格排版"), 20, true, "#14201E"));
        l->addWidget(label(tr("A0 / A3 / A4 自动分页，生成拼接对位标记、页码与 5×5 cm 校准框，最省纸方向一键选择。选 1 个文件走单文件流程，选多个或文件夹自动走批量流程。"), 13, false, "#51605C", true));
        auto* r = new QHBoxLayout; auto* a = mk(tr("选择 PLT 文件…"), true, 40), *b = mk(tr("添加文件夹…"), false, 40); r->addWidget(a); r->addWidget(b); r->addStretch(1); l->addLayout(r); l->addStretch(1);
        connect(a, &QPushButton::clicked, this, &Workbench::pickPlt); connect(b, &QPushButton::clicked, this, &Workbench::pickPltFolder); big->addWidget(c, 1);
    }
    {   // PDF → PLT
        auto* c = card(true, 24); auto* l = new QVBoxLayout(c); l->setContentsMargins(24, 24, 24, 24); l->setSpacing(10);
        auto* h = new QHBoxLayout; h->addWidget(label("PDF → PLT", 12, true, "#0B7A70"));
        auto* nw = label(tr("新功能"), 11, true, "#8A4300"); nw->setStyleSheet("font-size:11px;font-weight:700;color:#8A4300;background:#FFF1DC;border-radius:4px;padding:1px 6px;"); h->addWidget(nw); h->addStretch(1); l->addLayout(h);
        l->addWidget(label(tr("纸样还原"), 20, true, "#14201E"));
        l->addWidget(label(tr("读取拼接打印的 PDF，按页面上的“行-列”编号自动拼回完整纸样，清掉页码、边框与测试框后输出 1:1 PLT。"), 13, false, "#51605C", true));
        auto* r = new QHBoxLayout; auto* a = mk(tr("导入 PDF"), true, 40), *b = mk(tr("了解识别规则"), false, 40); r->addWidget(a); r->addWidget(b); r->addStretch(1); l->addLayout(r); l->addStretch(1);
        connect(a, &QPushButton::clicked, this, &Workbench::pickPdf); connect(b, &QPushButton::clicked, this, &Workbench::showRules); big->addWidget(c, 1);
    }
    auto* small = new QHBoxLayout; small->setSpacing(20); v->addLayout(small);
    {
        auto* c = card(false, 18); auto* l = new QVBoxLayout(c); l->setContentsMargins(24, 18, 24, 18); l->setSpacing(8);
        l->addWidget(label(tr("水印处理"), 12, true, "#0B7A70")); l->addWidget(label(tr("批量去水印（PDF / PLT）"), 17, true, "#14201E"));
        l->addWidget(label(tr("同一类水印设置一次，整批套用；支持指定文字、框选线条字，处理后核对线条数，不覆盖原件。"), 13, false, "#51605C", true));
        auto* r = new QHBoxLayout; auto* a = mk(tr("选择文件…"), true, 36), *b = mk(tr("选择文件夹…"), false, 36); r->addWidget(a); r->addWidget(b); r->addStretch(1); l->addLayout(r);
        connect(a, &QPushButton::clicked, this, &Workbench::pickWatermarkFiles); connect(b, &QPushButton::clicked, this, &Workbench::pickWatermarkFolder); small->addWidget(c, 1);
    }
    {
        auto* c = card(false, 18); auto* l = new QVBoxLayout(c); l->setContentsMargins(24, 18, 24, 18); l->setSpacing(8);
        l->addWidget(label(tr("添加水印"), 12, true, "#0B7A70")); l->addWidget(label(tr("给 PDF 加自己的水印"), 17, true, "#14201E"));
        l->addWidget(label(tr("矢量轮廓写入页面内容，WPS / Acrobat 的「删除水印」识别不到；字体、颜色、角度、密度可调。"), 13, false, "#51605C", true));
        auto* r = new QHBoxLayout; auto* a = mk(tr("添加文件…"), true, 36); r->addWidget(a); r->addStretch(1); l->addLayout(r);
        connect(a, &QPushButton::clicked, this, &Workbench::pickStampFiles); small->addWidget(c, 1);
    }
    auto* drop = new QLabel(tr("把 .plt 或 .pdf 文件拖到这里，软件会自动判断走哪条流程")); drop->setAlignment(Qt::AlignCenter); drop->setFixedHeight(96);
    drop->setStyleSheet("border:1.5px dashed #9FB2AD;border-radius:12px;color:#51605C;font-size:14px;background:#FAFBFA;"); v->addWidget(drop);
    auto* tips = new QHBoxLayout; tips->setSpacing(20); v->addLayout(tips);
    for (const auto& pr : {std::pair<QString, QString>{tr("自动判断规则"), tr("PLT → PDF：选 1 个文件进入单文件三步；选 2 个及以上或文件夹进入批量五步。PDF → PLT：导入 PDF 后按导入识别、拼接核对、导出三步完成。")},
                            {tr("打印小贴士"), tr("打印 PDF 时请选择“实际大小 / 100%”，不要选“适应页面”。首页的 5×5 cm 校准框用来核对比例。")}}) {
        auto* c = card(false, 20); auto* l = new QVBoxLayout(c); l->setContentsMargins(24, 20, 24, 20); l->setSpacing(10);
        l->addWidget(label(pr.first, 15, true, "#14201E")); l->addWidget(label(pr.second, 13, false, "#51605C", true)); tips->addWidget(c, 1);
    }
    v->addStretch(1);
}

void Workbench::dragEnterEvent(QDragEnterEvent* e) { if (e->mimeData()->hasUrls()) e->acceptProposedAction(); }
void Workbench::dropEvent(QDropEvent* e) {
    QStringList p; for (const QUrl& u : e->mimeData()->urls()) if (u.isLocalFile()) p << u.toLocalFile();
    if (!p.isEmpty()) emit filesDropped(p);
}
