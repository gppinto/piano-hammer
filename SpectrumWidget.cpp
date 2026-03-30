#include "SpectrumWidget.h"
#include <QPainter>
#include <cmath>
#include <algorithm>

SpectrumWidget::SpectrumWidget(QWidget *parent)
    : QWidget(parent)
    , sampleRate(44100)
{
    setStyleSheet("background-color: #1e1e1e; border: 1px solid #444;");
    setMinimumHeight(100);
}

void SpectrumWidget::setSpectrum(const std::vector<double> &spectrum, int sr)
{
    spectrumData = spectrum;
    sampleRate = sr;
    update();
}

void SpectrumWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    painter.fillRect(rect(), QColor(30, 30, 30));
    
    if (spectrumData.empty()) {
        painter.setPen(QColor(128, 128, 128));
        painter.drawText(rect(), Qt::AlignCenter, "Frequency Spectrum");
        return;
    }
    
    int w = width();
    int h = height();
    
    // Find max
    double maxMag = 1e-10;
    for (double mag : spectrumData) {
        maxMag = std::max(maxMag, mag);
    }
    
    // Draw bars
    int numBars = std::min(100, w / 4);
    
    for (int i = 0; i < numBars; ++i) {
        // Logarithmic frequency
        double logMin = std::log10(20.0);
        double logMax = std::log10(20000.0);
        double logFreq = logMin + (logMax - logMin) * i / numBars;
        double freq = std::pow(10.0, logFreq);
        
        int bin = (int)(freq * spectrumData.size() / sampleRate);
        if (bin >= spectrumData.size())
            continue;
        
        double mag = spectrumData[bin];
        double db = 20.0 * std::log10(mag / maxMag + 1e-10);
        double normalizedHeight = std::max(0.0, (db + 60.0) / 60.0);
        
        int barHeight = (int)(normalizedHeight * h * 0.9);
        int x = (i * w) / numBars;
        int barWidth = std::max(2, w / numBars - 1);
        
        // Color based on frequency
        QColor color;
        if (freq < 250) color = QColor(255, 100, 100);      // Bass - red
        else if (freq < 2000) color = QColor(100, 255, 100); // Mid - green
        else color = QColor(100, 150, 255);                  // Treble - blue
        
        int alpha = std::min(255, (int)(normalizedHeight * 255));
        color.setAlpha(alpha);
        
        painter.fillRect(x, h - barHeight, barWidth, barHeight, color);
    }
    
    // Frequency labels
    painter.setPen(QColor(150, 150, 150));
    painter.setFont(QFont("Arial", 8));
    
    std::vector<double> labelFreqs = {20, 100, 500, 1000, 5000, 10000, 20000};
    for (double freq : labelFreqs) {
        double logMin = std::log10(20.0);
        double logMax = std::log10(20000.0);
        double logFreq = std::log10(freq);
        int x = (int)((logFreq - logMin) / (logMax - logMin) * w);
        
        if (x >= 0 && x < w) {
            painter.drawLine(x, h - 15, x, h - 5);
            QString label = freq >= 1000 ? QString("%1k").arg(freq / 1000.0, 0, 'f', 0)
                                          : QString("%1").arg((int)freq);
            painter.drawText(x - 15, h - 5, 30, 15, Qt::AlignCenter, label);
        }
    }
    
    // Title
    painter.setPen(QColor(200, 200, 200));
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(10, 20, "Frequency Spectrum");
}
