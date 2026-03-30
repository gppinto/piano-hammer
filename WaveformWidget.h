#ifndef WAVEFORMWIDGET_H
#define WAVEFORMWIDGET_H

#include <QWidget>
#include <vector>

class WaveformWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WaveformWidget(QWidget *parent = nullptr);
    void setData(const std::vector<float> &data);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<float> waveformData;
};

#endif // WAVEFORMWIDGET_H
