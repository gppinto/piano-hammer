#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QCheckBox>
#include <QTimer>
#include "AudioEngine.h"
#include "WaveformWidget.h"
#include "SpectrumWidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void loadAudioFile();
    void togglePlayback();
    void toggleLoop();
    void updateVelocity(int value);
    void updateHardness(int value);
    void applyPianoHammer();
    void resetToOriginal();
    void exportProcessed();
    void updateVisualization();

private:
    void setupUI();
    void updateFrequencyDisplay();
    QString formatNote(double frequency);
    
    // UI Components
    QPushButton *loadButton;
    QPushButton *playButton;
    QPushButton *applyButton;
    QPushButton *resetButton;
    QPushButton *exportButton;
    QCheckBox *loopCheckbox;
    QSlider *velocitySlider;
    QSlider *hardnessSlider;
    QLabel *fileLabel;
    QLabel *velocityLabel;
    QLabel *hardnessLabel;
    QLabel *frequencyLabel;
    QLabel *noteLabel;
    QLabel *statusLabel;
    
    WaveformWidget *waveformWidget;
    SpectrumWidget *spectrumWidget;
    
    // Audio engine
    AudioEngine *audioEngine;
    QTimer *visualizationTimer;
    
    QString currentFilePath;
    bool isPlaying;
    bool isLooping;
};

#endif // MAINWINDOW_H
