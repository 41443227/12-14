#include "ImageProcessor.h"
#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QPixmap>
#include <QFileInfo>

// ================= ImageTransform =================

void ImageTransform::setAngle(int angle)
{
    m_angle = ((angle % 360) + 360) % 360;
}

int ImageTransform::angle() const
{
    return m_angle;
}

void ImageTransform::setFlipHorizontal(bool enabled)
{
    m_flipH = enabled;
}

bool ImageTransform::flipHorizontal() const
{
    return m_flipH;
}

void ImageTransform::setFlipVertical(bool enabled)
{
    m_flipV = enabled;
}

bool ImageTransform::flipVertical() const
{
    return m_flipV;
}

void ImageTransform::reset()
{
    m_angle = 0;
    m_flipH = false;
    m_flipV = false;
}

QImage ImageTransform::applyTo(const QImage &baseImage) const
{
    if (baseImage.isNull()) {
        return QImage();
    }

    QTransform matrix;
    if (m_flipH || m_flipV) {
        matrix.scale(m_flipH ? -1.0 : 1.0, m_flipV ? -1.0 : 1.0);
    }
    if (m_angle != 0) {
        matrix.rotate(static_cast<qreal>(m_angle));
    }

    return baseImage.transformed(matrix, Qt::SmoothTransformation);
}

// ================= GeometryDialog =================

GeometryDialog::GeometryDialog(const QImage &baseImage, QWidget *parent)
    : QDialog(parent), m_baseImage(baseImage)
{
    setWindowTitle(tr("幾何轉換"));
    resize(780, 500);

    m_previewLabel = new QLabel(this);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(480, 420);
    m_previewLabel->setStyleSheet("QLabel { background-color: #222; color: #ddd; border: 1px solid #555; }");

    QGroupBox *rotateGroup = new QGroupBox(tr("旋轉"), this);
    QVBoxLayout *rotateLayout = new QVBoxLayout(rotateGroup);

    m_angleLabel = new QLabel(tr("角度：0°"), this);
    m_angleDial = new QDial(this);
    m_angleDial->setRange(0, 359);
    m_angleDial->setWrapping(true);
    m_angleDial->setNotchesVisible(true);
    m_angleDial->setValue(0);

    m_btnRotateCW = new QPushButton(tr("順時針 +90°"), this);
    m_btnRotateCCW = new QPushButton(tr("逆時針 -90°"), this);

    rotateLayout->addWidget(m_angleLabel);
    rotateLayout->addWidget(m_angleDial, 0, Qt::AlignHCenter);
    rotateLayout->addWidget(m_btnRotateCW);
    rotateLayout->addWidget(m_btnRotateCCW);

    QGroupBox *flipGroup = new QGroupBox(tr("鏡射"), this);
    QVBoxLayout *flipLayout = new QVBoxLayout(flipGroup);
    m_chkFlipH = new QCheckBox(tr("水平"), this);
    m_chkFlipV = new QCheckBox(tr("垂直"), this);
    flipLayout->addWidget(m_chkFlipH);
    flipLayout->addWidget(m_chkFlipV);

    m_btnReset = new QPushButton(tr("重設此視窗轉換"), this);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("確定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));

    QVBoxLayout *controlLayout = new QVBoxLayout;
    controlLayout->addWidget(rotateGroup);
    controlLayout->addWidget(flipGroup);
    controlLayout->addWidget(m_btnReset);
    controlLayout->addStretch();
    controlLayout->addWidget(buttonBox);

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addWidget(m_previewLabel, 1);
    mainLayout->addLayout(controlLayout);

    connect(m_angleDial, &QDial::valueChanged, this, &GeometryDialog::onAngleChanged);
    connect(m_btnRotateCW, &QPushButton::clicked, this, &GeometryDialog::onRotateCW90);
    connect(m_btnRotateCCW, &QPushButton::clicked, this, &GeometryDialog::onRotateCCW90);
    connect(m_chkFlipH, &QCheckBox::toggled, this, &GeometryDialog::onFlipChanged);
    connect(m_chkFlipV, &QCheckBox::toggled, this, &GeometryDialog::onFlipChanged);
    connect(m_btnReset, &QPushButton::clicked, this, &GeometryDialog::onResetTransform);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updatePreview();
}

QImage GeometryDialog::resultImage() const
{
    return m_previewImage;
}

void GeometryDialog::onAngleChanged(int angle)
{
    m_transform.setAngle(angle);
    m_angleLabel->setText(tr("角度：%1°").arg(m_transform.angle()));
    updatePreview();
}

void GeometryDialog::onRotateCW90()
{
    int nextAngle = (m_transform.angle() + 90) % 360;
    m_angleDial->setValue(nextAngle);
}

void GeometryDialog::onRotateCCW90()
{
    int nextAngle = (m_transform.angle() - 90 + 360) % 360;
    m_angleDial->setValue(nextAngle);
}

void GeometryDialog::onFlipChanged()
{
    m_transform.setFlipHorizontal(m_chkFlipH->isChecked());
    m_transform.setFlipVertical(m_chkFlipV->isChecked());
    updatePreview();
}

void GeometryDialog::onResetTransform()
{
    m_transform.reset();

    m_chkFlipH->blockSignals(true);
    m_chkFlipV->blockSignals(true);
    m_chkFlipH->setChecked(false);
    m_chkFlipV->setChecked(false);
    m_chkFlipH->blockSignals(false);
    m_chkFlipV->blockSignals(false);

    m_angleDial->blockSignals(true);
    m_angleDial->setValue(0);
    m_angleDial->blockSignals(false);

    m_angleLabel->setText(tr("角度：0°"));
    updatePreview();
}

void GeometryDialog::updatePreview()
{
    m_previewImage = m_transform.applyTo(m_baseImage);
    if (m_previewImage.isNull()) {
        m_previewLabel->setText(tr("無可預覽的影像"));
        return;
    }

    QPixmap pix = QPixmap::fromImage(m_previewImage);
    m_previewLabel->setPixmap(
        pix.scaled(m_previewLabel->size() - QSize(16, 16),
                   Qt::KeepAspectRatio,
                   Qt::SmoothTransformation));
}

// ================= ImageProcessor =================

ImageProcessor::ImageProcessor(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("ImageProcessor"));
    resize(920, 640);
    setupUi();
    updateActionStates();
}

void ImageProcessor::setupUi()
{
    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setText(tr("請先由「檔案 -> 開啟舊檔」載入圖片"));

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidget(m_imageLabel);
    m_scrollArea->setWidgetResizable(true);
    setCentralWidget(m_scrollArea);

    m_actOpen = new QAction(tr("開啟舊檔"), this);
    m_actZoomIn = new QAction(tr("放大"), this);
    m_actZoomOut = new QAction(tr("縮小"), this);
    m_actGeometry = new QAction(tr("幾何轉換"), this);
    m_actSaveAs = new QAction(tr("另存新檔"), this);

    QMenu *fileMenu = menuBar()->addMenu(tr("檔案(&F)"));
    fileMenu->addAction(m_actOpen);
    fileMenu->addAction(m_actSaveAs);

    QMenu *toolMenu = menuBar()->addMenu(tr("工具(&T)"));
    toolMenu->addAction(m_actZoomIn);
    toolMenu->addAction(m_actZoomOut);
    toolMenu->addSeparator();
    toolMenu->addAction(m_actGeometry);

    QToolBar *toolBar = addToolBar(tr("主工具列"));
    toolBar->addAction(m_actOpen);
    toolBar->addAction(m_actZoomIn);
    toolBar->addAction(m_actZoomOut);
    toolBar->addSeparator();
    toolBar->addAction(m_actGeometry);
    toolBar->addAction(m_actSaveAs);

    connect(m_actOpen, &QAction::triggered, this, &ImageProcessor::onOpenFile);
    connect(m_actZoomIn, &QAction::triggered, this, &ImageProcessor::onZoomIn);
    connect(m_actZoomOut, &QAction::triggered, this, &ImageProcessor::onZoomOut);
    connect(m_actGeometry, &QAction::triggered, this, &ImageProcessor::onOpenGeometryDialog);
    connect(m_actSaveAs, &QAction::triggered, this, &ImageProcessor::onSaveAs);
}

void ImageProcessor::onOpenFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("開啟圖片"),
        m_currentFilePath,
        tr("圖片檔案 (*.png *.jpg *.jpeg *.bmp);;所有檔案 (*)"));

    if (fileName.isEmpty()) {
        return;
    }

    QImage loaded;
    if (!loaded.load(fileName) || loaded.isNull()) {
        QMessageBox::warning(this, tr("載入失敗"), tr("無法讀取所選的圖片檔案。"));
        return;
    }

    m_originalImage = loaded;
    m_currentImage = loaded;
    m_currentFilePath = fileName;
    m_scaleFactor = 1.0;

    updateActionStates();
    updateMainView();
    statusBar()->showMessage(tr("已載入：%1 (%2 x %3)")
                                 .arg(QFileInfo(fileName).fileName())
                                 .arg(m_currentImage.width())
                                 .arg(m_currentImage.height()));
}

void ImageProcessor::onZoomIn()
{
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, tr("提示"), tr("尚未開啟圖片。"));
        return;
    }
    m_scaleFactor *= 1.25;
    if (m_scaleFactor > 8.0) {
        m_scaleFactor = 8.0;
    }
    updateMainView();
}

void ImageProcessor::onZoomOut()
{
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, tr("提示"), tr("尚未開啟圖片。"));
        return;
    }
    m_scaleFactor /= 1.25;
    if (m_scaleFactor < 0.1) {
        m_scaleFactor = 0.1;
    }
    updateMainView();
}

void ImageProcessor::onOpenGeometryDialog()
{
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, tr("尚未開圖"), tr("請先開啟圖片後再使用幾何轉換。"));
        return;
    }

    GeometryDialog dlg(m_currentImage, this);
    if (dlg.exec() == QDialog::Accepted) {
        QImage transformed = dlg.resultImage();
        if (!transformed.isNull()) {
            m_currentImage = transformed;
            updateMainView();
            statusBar()->showMessage(tr("已套用幾何轉換（目前尺寸：%1 x %2）")
                                         .arg(m_currentImage.width())
                                         .arg(m_currentImage.height()));
        }
    } else {
        statusBar()->showMessage(tr("已取消幾何轉換，原圖與目前影像維持不變。"));
    }
}

void ImageProcessor::onSaveAs()
{
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, tr("尚未開圖"), tr("目前沒有可另存的圖片。"));
        return;
    }

    QString defaultPath = m_currentFilePath;
    if (!defaultPath.isEmpty()) {
        QFileInfo info(defaultPath);
        defaultPath = info.absolutePath() + "/" + info.completeBaseName() + "_transformed.png";
    }

    QString savePath = QFileDialog::getSaveFileName(
        this,
        tr("另存新檔"),
        defaultPath,
        tr("PNG 圖片 (*.png);;JPEG 圖片 (*.jpg *.jpeg);;BMP 圖片 (*.bmp)"));

    if (savePath.isEmpty()) {
        statusBar()->showMessage(tr("已取消另存新檔。"));
        return;
    }

    if (!m_currentImage.save(savePath)) {
        QMessageBox::critical(this, tr("存檔失敗"),
                              tr("無法將圖片儲存至指定路徑，請檢查權限或路徑是否有效。"));
        statusBar()->showMessage(tr("另存新檔失敗。"));
        return;
    }

    statusBar()->showMessage(tr("已另存新檔：%1（可透過「開啟舊檔」重新開啟驗證）")
                                 .arg(QFileInfo(savePath).fileName()));
}

void ImageProcessor::updateMainView()
{
    if (m_currentImage.isNull()) {
        m_imageLabel->setPixmap(QPixmap());
        m_imageLabel->setText(tr("請先由「檔案 -> 開啟舊檔」載入圖片"));
        return;
    }

    QPixmap pix = QPixmap::fromImage(m_currentImage);
    QSize targetSize = pix.size() * m_scaleFactor;
    m_imageLabel->resize(targetSize);
    m_imageLabel->setPixmap(
        pix.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void ImageProcessor::updateActionStates()
{
    bool hasImage = !m_currentImage.isNull();
    m_actZoomIn->setEnabled(hasImage);
    m_actZoomOut->setEnabled(hasImage);
    m_actGeometry->setEnabled(hasImage);
    m_actSaveAs->setEnabled(hasImage);
}