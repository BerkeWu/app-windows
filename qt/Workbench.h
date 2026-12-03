// 工作台首页（对应设计稿 Main）: 两张主功能卡 + 两张水印卡 + 拖放区 + 提示。只发信号，流程由 MainWindow 判断。
#pragma once
#include <QWidget>

class Workbench : public QWidget {
    Q_OBJECT
public:
    explicit Workbench(QWidget* parent = nullptr);
signals:
    void pickPlt();             // 选择 PLT 文件…（1 个走单文件，多个走批量）
    void pickPltFolder();       // 添加文件夹…
    void pickPdf();             // 导入 PDF（PDF→PLT）
    void showRules();           // 了解识别规则
    void pickWatermarkFiles();  // 水印处理 · 选择文件…
    void pickWatermarkFolder(); // 水印处理 · 选择文件夹…
    void pickStampFiles();      // 添加水印 · 添加文件…
    void filesDropped(const QStringList& paths);
protected:
    void dragEnterEvent(QDragEnterEvent*) override;
    void dropEvent(QDropEvent*) override;
};
