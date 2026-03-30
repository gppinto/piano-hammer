#include "WaveformWidget.h"
#include <QPainter>
#include <QPainterPath>

WaveformWidget::WaveformWidget(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet("background-color: #1e1e1e; border: 1px solid #444;");
    setMinimumHeight(100);
}

void WaveformWidget::setData(const std::vector<float> &data)
{
    waveformData = data;
    update();
}

void WaveformWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Background
    painter.fillRect(rect(), QColor(30, 30, 30));
    
    if (waveformData.empty()) {
        painter.setPen(QColor(128, 128, 128));
        painter.drawText(rect(), Qt::AlignCenter, "Waveform");
        return;
    }
    
    int w = width();
    int h = height();
    int centerY = h / 2;
    
    // Center line
    painter.setPen(QColor(80, 80, 80));
    painter.drawLine(0, centerY, w, centerY);
    
    // Draw waveform
    QPainterPath path;
    int step = std::max(1, (int)waveformData.size() / (w * 2));
    bool firstPoint = true;
    
    for (size_t i = 0; i < waveformData.size(); i += step) {
        float sample = waveformData[i];
        int x = (i * w) / waveformData.size();
        int y = centerY - (int)(sample * (h / 2) * 0.9);
        
        if (firstPoint) {
            path.moveTo(x, y);
            firstPoint = false;
        } else {
            path.lineTo(x, y);
        }
    }
    
    // Gradient
    QLinearGradient gradient(0, 0, 0, h);
    gradient.setColorAt(0.0, QColor(100, 200, 255));
    gradient.setColorAt(0.5, QColor(0, 150, 255));
    gradient.setColorAt(1.0, QColor(100, 200, 255));
    
    painter.setPen(QPen(QBrush(gradient), 1.5));
    painter.drawPath(path);
    
    // Grid
    painter.setPen(QColor(60, 60, 60));
    for (int i = 1; i < 4; ++i) {
        int y = (h * i) / 4;
        painter.drawLine(0, y, w, y);
    }
    
    // Title
    painter.setPen(QColor(200, 200, 200));
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(10, 20, "Waveform");
}
