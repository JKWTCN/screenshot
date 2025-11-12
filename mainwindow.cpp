#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "httplib.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QMessageBox>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPushButton>
#include <QScreen>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), m_isSelecting(false), m_isDragging(false)
{
    ui->setupUi(this);

    // 先截取屏幕
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen)
    {
        m_screenPixmap = screen->grabWindow(0);
    }

    // 设置窗口为全屏
    showFullScreen();

    // 设置窗口属性 - 不使用透明背景，避免分层窗口错误
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    setMouseTracking(true);

    // 设置默认鼠标光标为十字形状
    setCursor(Qt::CrossCursor);

    // 创建工具栏保存按钮
    m_toolbarSaveButton = new QPushButton("保存", this);
    m_toolbarSaveButton->setFixedSize(80, 32);
    m_toolbarSaveButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #0078D4;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 4px;"
        "   font-size: 14px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #106EBE;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #005A9E;"
        "}");
    m_toolbarSaveButton->hide(); // 初始隐藏
    m_toolbarSaveButton->setCursor(Qt::PointingHandCursor);

    // 创建工具栏取消按钮
    m_toolbarCancelButton = new QPushButton("取消", this);
    m_toolbarCancelButton->setFixedSize(80, 32);
    m_toolbarCancelButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #6C6C6C;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 4px;"
        "   font-size: 14px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #7C7C7C;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #5C5C5C;"
        "}");
    m_toolbarCancelButton->hide(); // 初始隐藏
    m_toolbarCancelButton->setCursor(Qt::PointingHandCursor);

    // 连接保存按钮的点击信号
    connect(m_toolbarSaveButton, &QPushButton::clicked, this, &MainWindow::onSaveButtonClicked);
    connect(m_toolbarCancelButton, &QPushButton::clicked, this, &MainWindow::onCancelButtonClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        QPoint pos = event->pos();

        // 检查是否点击在已有的选择区域内(用于拖动)
        if (!m_selectionRect.isEmpty() && m_selectionRect.contains(pos))
        {
            m_isDragging = true;
            m_dragStartPoint = pos;
            m_dragStartRect = m_selectionRect;
            setCursor(Qt::SizeAllCursor); // 拖动时使用移动光标
        }
        else
        {
            // 开始新的框选
            m_isSelecting = true;
            m_startPoint = pos;
            m_endPoint = pos;
            m_selectionRect = QRect();
            m_toolbarSaveButton->hide(); // 隐藏工具栏
            m_toolbarCancelButton->hide();
            setCursor(Qt::CrossCursor); // 框选时使用十字光标
        }
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isSelecting)
    {
        // 框选模式:更新结束点
        m_endPoint = event->pos();
        m_selectionRect = QRect(m_startPoint, m_endPoint).normalized();
        update();
    }
    else if (m_isDragging)
    {
        // 拖动模式:移动整个矩形
        QPoint offset = event->pos() - m_dragStartPoint;
        m_selectionRect = m_dragStartRect.translated(offset);

        // 拖动时实时更新工具栏位置
        updateToolbarPosition();
    }
    else
    {
        // 根据鼠标位置更新光标
        if (!m_selectionRect.isEmpty() && m_selectionRect.contains(event->pos()))
        {
            setCursor(Qt::SizeAllCursor); // 在选择区域内显示移动光标
        }
        else
        {
            setCursor(Qt::CrossCursor); // 其他区域显示十字光标
        }
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        if (m_isSelecting)
        {
            m_isSelecting = false;
            m_selectionRect = QRect(m_startPoint, m_endPoint).normalized();

            // 框选完成后显示工具栏
            if (!m_selectionRect.isEmpty())
            {
                updateToolbarPosition();
                m_toolbarSaveButton->show();
                m_toolbarSaveButton->raise();
                m_toolbarCancelButton->show();
                m_toolbarCancelButton->raise();
            }

            // 根据鼠标位置设置光标
            if (!m_selectionRect.isEmpty() && m_selectionRect.contains(event->pos()))
            {
                setCursor(Qt::SizeAllCursor);
            }
            else
            {
                setCursor(Qt::CrossCursor);
            }

            update();
        }
        else if (m_isDragging)
        {
            m_isDragging = false;
            // 拖动后更新工具栏位置
            updateToolbarPosition();

            // 根据鼠标位置设置光标
            if (!m_selectionRect.isEmpty() && m_selectionRect.contains(event->pos()))
            {
                setCursor(Qt::SizeAllCursor);
            }
            else
            {
                setCursor(Qt::CrossCursor);
            }
        }
    }
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Enter键保存 (支持回车键和小键盘回车键)
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        // 只有在有选择区域且工具栏可见时才响应
        if (!m_selectionRect.isEmpty() && m_toolbarSaveButton->isVisible())
        {
            onSaveButtonClicked();
        }
    }
    // Esc键取消
    else if (event->key() == Qt::Key_Escape)
    {
        onCancelButtonClicked();
    }
    else
    {
        QMainWindow::keyPressEvent(event);
    }
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (m_selectionRect.isEmpty())
    {
        // 没有选中区域时,绘制截屏背景加半透明遮罩
        painter.drawPixmap(0, 0, m_screenPixmap);
        painter.fillRect(rect(), QColor(0, 0, 0, 100));
    }
    else
    {
        // 有选中区域时,选中区域显示原始截屏,其他区域加遮罩
        painter.drawPixmap(0, 0, m_screenPixmap);

        // 只在非选中区域绘制遮罩
        QRegion maskRegion(rect());
        maskRegion = maskRegion.subtracted(QRegion(m_selectionRect));

        painter.setClipRegion(maskRegion);
        painter.fillRect(rect(), QColor(0, 0, 0, 100));
        painter.setClipping(false);

        // 绘制选择框边框(类似Snipaste的蓝色边框)
        painter.setPen(QPen(QColor(0, 120, 215), 2, Qt::SolidLine));
        painter.drawRect(m_selectionRect.adjusted(0, 0, -1, -1));

        // 绘制坐标和分辨率信息
        drawSelectionInfo(painter);

        // 绘制工具栏背景 (只在非框选状态下绘制)
        if (!m_toolbarRect.isEmpty() && !m_isSelecting)
        {
            drawToolbar(painter);
        }
    }
}

void MainWindow::updateToolbarPosition()
{
    if (m_selectionRect.isEmpty())
        return;

    int buttonWidth = 80;
    int buttonHeight = 32;
    int buttonSpacing = 10;
    int toolbarWidth = buttonWidth * 2 + buttonSpacing + 20; // 两个按钮 + 间距 + 边距
    int toolbarHeight = buttonHeight + 16;                   // 按钮高度 + 上下边距
    int margin = 5;

    // 工具栏位置在选择框底部中央
    int toolbarX = m_selectionRect.left() + (m_selectionRect.width() - toolbarWidth) / 2;
    int toolbarY = m_selectionRect.bottom() + margin;

    // 如果超出屏幕底部,则显示在选择框上方
    if (toolbarY + toolbarHeight > height())
    {
        toolbarY = m_selectionRect.top() - toolbarHeight - margin;
    }

    // 确保不超出屏幕左右边界
    if (toolbarX < 0)
        toolbarX = 0;
    if (toolbarX + toolbarWidth > width())
        toolbarX = width() - toolbarWidth;

    m_toolbarRect = QRect(toolbarX, toolbarY, toolbarWidth, toolbarHeight);

    // 更新按钮位置 - 取消按钮在左，保存按钮在右
    int buttonY = toolbarY + (toolbarHeight - buttonHeight) / 2;
    int cancelButtonX = toolbarX + 10;
    int saveButtonX = cancelButtonX + buttonWidth + buttonSpacing;

    m_toolbarCancelButton->move(cancelButtonX, buttonY);
    m_toolbarSaveButton->move(saveButtonX, buttonY);

    // 立即更新显示,确保背景和按钮同步
    update();
}

void MainWindow::drawToolbar(QPainter &painter)
{
    // 绘制工具栏背景
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(45, 45, 45, 230));
    painter.drawRoundedRect(m_toolbarRect, 6, 6);

    // 绘制工具栏边框
    painter.setPen(QPen(QColor(80, 80, 80), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(m_toolbarRect, 6, 6);
}

void MainWindow::drawSelectionInfo(QPainter &painter)
{
    if (m_selectionRect.isEmpty())
        return;

    // 准备信息文本
    QString topLeftText = QString("(%1, %2)")
                              .arg(m_selectionRect.left())
                              .arg(m_selectionRect.top());
    QString bottomRightText = QString("(%1, %2)")
                                  .arg(m_selectionRect.right())
                                  .arg(m_selectionRect.bottom());
    QString sizeText = QString("%1 × %2")
                           .arg(m_selectionRect.width())
                           .arg(m_selectionRect.height());

    // 组合成一行文本
    QString infoText = QString("%1  %2  %3")
                           .arg(topLeftText)
                           .arg(sizeText)
                           .arg(bottomRightText);

    // 设置字体
    QFont font = painter.font();
    font.setPointSize(10);
    font.setBold(true);
    painter.setFont(font);

    // 计算文本尺寸
    QFontMetrics fm(font);
    QRect textRect = fm.boundingRect(infoText);
    int padding = 8;
    int infoWidth = textRect.width() + padding * 2;
    int infoHeight = textRect.height() + padding * 2;

    // 确定信息框位置(在选择框上方)
    int infoX = m_selectionRect.left();
    int infoY = m_selectionRect.top() - infoHeight - 5;

    // 如果超出屏幕顶部,则显示在选择框内部上方
    if (infoY < 0)
    {
        infoY = m_selectionRect.top() + 5;
    }

    // 确保不超出屏幕右边界
    if (infoX + infoWidth > width())
    {
        infoX = width() - infoWidth;
    }

    QRect infoBackgroundRect(infoX, infoY, infoWidth, infoHeight);

    // 绘制信息背景
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(45, 45, 45, 230));
    painter.drawRoundedRect(infoBackgroundRect, 4, 4);

    // 绘制信息边框
    painter.setPen(QPen(QColor(0, 120, 215), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(infoBackgroundRect, 4, 4);

    // 绘制文本
    painter.setPen(QColor(255, 255, 255));
    painter.drawText(infoBackgroundRect, Qt::AlignCenter, infoText);
}

void MainWindow::onSaveButtonClicked()
{
    // // 创建JSON对象
    // QJsonObject jsonObj;
    // jsonObj["x"] = m_selectionRect.x();
    // jsonObj["y"] = m_selectionRect.y();
    // jsonObj["width"] = m_selectionRect.width();
    // jsonObj["height"] = m_selectionRect.height();

    // QJsonDocument jsonDoc(jsonObj);
    // QString jsonString = jsonDoc.toJson(QJsonDocument::Compact);

    // // 使用httplib发送POST请求
    // try
    // {
    //     httplib::Client cli("localhost", 27431);
    //     cli.set_connection_timeout(0, 300000); // 300 milliseconds
    //     cli.set_read_timeout(5, 0);            // 5 seconds
    //     cli.set_write_timeout(5, 0);           // 5 seconds

    //     auto res = cli.Post("/area", jsonString.toStdString(), "application/json");

    //     if (res && res->status == 200)
    //     {
    //         QMessageBox::information(this, "成功", "区域已保存!");
    //         QApplication::quit();
    //     }
    //     else
    //     {
    //         QString errorMsg = QString("请求失败! 状态码: %1").arg(res ? res->status : -1);
    //         QMessageBox::critical(this, "错误", errorMsg);
    //     }
    // }
    // catch (const std::exception &e)
    // {
    //     QMessageBox::critical(this, "错误", QString("网络错误: %1").arg(e.what()));
    // }
    QApplication::quit();
}

void MainWindow::onCancelButtonClicked()
{
    // 关闭应用程序
    QApplication::quit();
}
