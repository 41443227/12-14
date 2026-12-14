#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QMainWindow>
#include <QDialog>
#include <QImage>
#include <QTransform>
#include <QLabel>
#include <QScrollArea>
#include <QAction>
#include <QDial>
#include <QCheckBox>
#include <QPushButton>

// 1. 幾何轉換核心類別：封裝轉換參數與 QTransform 運算邏輯
class ImageTransform
{
public:
    ImageTransform() = default;

    void setAngle(int angle);
    int angle() const;

    void setFlipHorizontal(bool enabled);
    bool flipHorizontal() const;

    void setFlipVertical(bool enabled);
    bool flipVertical() const;

    void reset();
    QImage applyTo(const QImage &baseImage) const;

private:
    int m_angle = 0;        // 0 ~ 359 度
    bool m_flipH = false;   // 水平鏡射
    bool m_flipV = false;   // 垂直鏡射
};

// 2. 幾何轉換對話框類別：負責控制項互動、呼叫 ImageTransform 與即時預覽
class GeometryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GeometryDialog(const QImage &baseImage, QWidget *parent = nullptr);
    QImage resultImage() const;

private slots:
    void onAngleChanged(int angle);
    void onRotateCW90();
    void onRotateCCW90();
    void onFlipChanged();
    void onResetTransform();

private:
    void updatePreview();

    QImage m_baseImage;          // 本次進視窗的基準影像（T3 同一基準）
    QImage m_previewImage;       // 轉換預覽與確認回傳影像
    ImageTransform m_transform;  // 幾何轉換邏輯物件

    QLabel *m_previewLabel;
    QLabel *m_angleLabel;
    QDial *m_angleDial;
    QCheckBox *m_chkFlipH;
    QCheckBox *m_chkFlipV;
    QPushButton *m_btnRotateCW;
    QPushButton *m_btnRotateCCW;
    QPushButton *m_btnReset;
};

// 3. 主視窗類別：管理原圖/工作影像狀態、縮放、跨視窗轉換與另存新檔
class ImageProcessor : public QMainWindow
{
    Q_OBJECT

public:
    explicit ImageProcessor(QWidget *parent = nullptr);
    ~ImageProcessor() override = default;

private slots:
    void onOpenFile();
    void onZoomIn();
    void onZoomOut();
    void onOpenGeometryDialog();
    void onSaveAs();

private:
    void setupUi();
    void updateMainView();
    void updateActionStates();

    QImage m_originalImage; // 原圖備份（全程保留）
    QImage m_currentImage;  // 目前工作影像
    QString m_currentFilePath;
    double m_scaleFactor = 1.0;

    QScrollArea *m_scrollArea;
    QLabel *m_imageLabel;

    QAction *m_actOpen;
    QAction *m_actZoomIn;
    QAction *m_actZoomOut;
    QAction *m_actGeometry;
    QAction *m_actSaveAs;
};

#endif // IMAGEPROCESSOR_H