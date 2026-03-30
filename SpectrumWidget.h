#ifndef SPECTRUMWIDGET_H
#define SPECTRUMWIDGET_H

#include <QWidget>
#include <vector>

class SpectrumWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SpectrumWidget(QWidget *parent = nullptr);
    void setSpectrum(const std::vector<double> &spectrum, int sampleRate);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<double> spectrumData;
    int sampleRate;
};

#endif // SPECTRUMWIDGET_H
