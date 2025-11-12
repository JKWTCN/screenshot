/*
 * @Author: JKWTCN jkwtcn@icloud.com
 * @Date: 2025-11-12 20:23:46
 * @LastEditors: Please set LastEditors
 * @LastEditTime: 2025-11-12 20:30:31
 * @FilePath: \screenshot\mainwindow.h
 * @Description:
 */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QRect>
#include <QPushButton>
#include <QPixmap>
#include <QScreen>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onSaveButtonClicked();
    void onCancelButtonClicked();

private:
    Ui::MainWindow *ui;

    QPoint m_startPoint;     // 框选起始点
    QPoint m_endPoint;       // 框选结束点
    QRect m_selectionRect;   // 选中的矩形区域
    bool m_isSelecting;      // 是否正在框选
    bool m_isDragging;       // 是否正在拖动
    QPoint m_dragStartPoint; // 拖动起始点
    QRect m_dragStartRect;   // 拖动前的矩形

    // 工具栏相关
    QPushButton *m_toolbarSaveButton;   // 工具栏保存按钮
    QPushButton *m_toolbarCancelButton; // 工具栏取消按钮
    QRect m_toolbarRect;                // 工具栏区域

    QPixmap m_screenPixmap; // 屏幕截图

    void updateToolbarPosition();              // 更新工具栏位置
    void drawToolbar(QPainter &painter);       // 绘制工具栏
    void drawSelectionInfo(QPainter &painter); // 绘制选择区域信息
};
#endif // MAINWINDOW_H
