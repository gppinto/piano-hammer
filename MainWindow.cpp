#include "MainWindow.h"
#include <QApplication>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , isPlaying(false)
    , isLooping(false)
{
    audioEngine = new AudioEngine(this);
    visualizationTimer = new QTimer(this);
    
    connect(visualizationTimer, &QTimer::timeout, this, &MainWindow::updateVisualization);
    
    setupUI();
    
    visualizationTimer->start(50); // 20 Hz update
}

MainWindow::~MainWindow()
{
    if (isPlaying) {
        audioEngine->stop();
    }
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    // File controls
    QGroupBox *fileGroup = new QGroupBox("File");
    QHBoxLayout *fileLayout = new QHBoxLayout(fileGroup);
    
    loadButton = new QPushButton("Load Audio File");
    fileLabel = new QLabel("No file loaded");
    fileLabel->setStyleSheet("padding: 5px; background-color: #f0f0f0; border-radius: 3px;");
    
    fileLayout->addWidget(loadButton);
    fileLayout->addWidget(fileLabel, 1);
    
    connect(loadButton, &QPushButton::clicked, this, &MainWindow::loadAudioFile);
    
    mainLayout->addWidget(fileGroup);
    
    // Playback controls
    QGroupBox *playbackGroup = new QGroupBox("Playback");
    QHBoxLayout *playbackLayout = new QHBoxLayout(playbackGroup);
    
    playButton = new QPushButton("Play");
    playButton->setEnabled(false);
    playButton->setStyleSheet("font-weight: bold; padding: 8px;");
    
    loopCheckbox = new QCheckBox("Loop");
    
    exportButton = new QPushButton("Export WAV");
    exportButton->setEnabled(false);
    
    playbackLayout->addWidget(playButton);
    playbackLayout->addWidget(loopCheckbox);
    playbackLayout->addStretch();
    playbackLayout->addWidget(exportButton);
    
    connect(playButton, &QPushButton::clicked, this, &MainWindow::togglePlayback);
    connect(loopCheckbox, &QCheckBox::toggled, this, &MainWindow::toggleLoop);
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportProcessed);
    
    mainLayout->addWidget(playbackGroup);
    
    // Piano Hammer controls
    QGroupBox *hammerGroup = new QGroupBox("Piano Hammer Dynamics");
    QVBoxLayout *hammerLayout = new QVBoxLayout(hammerGroup);
    
    // Velocity
    QHBoxLayout *velLayout = new QHBoxLayout();
    velLayout->addWidget(new QLabel("Velocity (pp → ff):"));
    velocitySlider = new QSlider(Qt::Horizontal);
    velocitySlider->setRange(0, 100);
    velocitySlider->setValue(50);
    velLayout->addWidget(velocitySlider, 1);
    velocityLabel = new QLabel("mf (mezzo-forte)");
    velocityLabel->setMinimumWidth(120);
    velocityLabel->setStyleSheet("font-weight: bold;");
    velLayout->addWidget(velocityLabel);
    hammerLayout->addLayout(velLayout);
    
    // Hardness
    QHBoxLayout *hardLayout = new QHBoxLayout();
    hardLayout->addWidget(new QLabel("Hardness:"));
    hardnessSlider = new QSlider(Qt::Horizontal);
    hardnessSlider->setRange(0, 100);
    hardnessSlider->setValue(50);
    hardLayout->addWidget(hardnessSlider, 1);
    hardnessLabel = new QLabel("Medium");
    hardnessLabel->setMinimumWidth(120);
    hardnessLabel->setStyleSheet("font-weight: bold;");
    hardLayout->addWidget(hardnessLabel);
    hammerLayout->addLayout(hardLayout);
    
    // Apply/Reset buttons
    QHBoxLayout *actionLayout = new QHBoxLayout();
    applyButton = new QPushButton("Apply Piano Hammer Effect");
    applyButton->setEnabled(false);
    applyButton->setStyleSheet("font-weight: bold; background-color: #4CAF50; color: white; padding: 10px;");
    
    resetButton = new QPushButton("Reset to Original");
    resetButton->setEnabled(false);
    resetButton->setStyleSheet("padding: 10px;");
    
    actionLayout->addWidget(applyButton);
    actionLayout->addWidget(resetButton);
    hammerLayout->addLayout(actionLayout);
    
    connect(velocitySlider, &QSlider::valueChanged, this, &MainWindow::updateVelocity);
    connect(hardnessSlider, &QSlider::valueChanged, this, &MainWindow::updateHardness);
    connect(applyButton, &QPushButton::clicked, this, &MainWindow::applyPianoHammer);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetToOriginal);
    
    mainLayout->addWidget(hammerGroup);
    
    // Waveform
    waveformWidget = new WaveformWidget(this);
    waveformWidget->setMinimumHeight(120);
    mainLayout->addWidget(waveformWidget);
    
    // Frequency display
    QGroupBox *freqGroup = new QGroupBox("Frequency Analysis");
    QHBoxLayout *freqLayout = new QHBoxLayout(freqGroup);
    
    frequencyLabel = new QLabel("Frequency: --- Hz");
    frequencyLabel->setStyleSheet("font-size: 14px; font-weight: bold;");
    
    noteLabel = new QLabel("Note: ---");
    noteLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #2196F3;");
    
    freqLayout->addWidget(frequencyLabel);
    freqLayout->addWidget(noteLabel);
    freqLayout->addStretch();
    
    mainLayout->addWidget(freqGroup);
    
    // Spectrum
    spectrumWidget = new SpectrumWidget(this);
    spectrumWidget->setMinimumHeight(150);
    mainLayout->addWidget(spectrumWidget);
    
    // Status bar
    statusLabel = new QLabel("Ready - Load an audio file to begin");
    statusBar()->addWidget(statusLabel);
}

void MainWindow::loadAudioFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Open Audio File",
        QDir::homePath(),
        "Audio Files (*.wav *.mp3 *.flac *.ogg);;All Files (*)"
    );
    
    if (fileName.isEmpty())
        return;
    
    currentFilePath = fileName;
    
    if (audioEngine->loadFile(fileName)) {
        fileLabel->setText(QFileInfo(fileName).fileName());
        
        playButton->setEnabled(true);
        applyButton->setEnabled(true);
        exportButton->setEnabled(true);
        
        // Update waveform
        waveformWidget->setData(audioEngine->getWaveformData());
        
        statusLabel->setText("File loaded: " + QFileInfo(fileName).fileName());
    } else {
        QMessageBox::warning(this, "Error", "Failed to load audio file!");
        statusLabel->setText("Error loading file");
    }
}

void MainWindow::togglePlayback()
{
    if (!isPlaying) {
        if (audioEngine->play()) {
            playButton->setText("Stop");
            isPlaying = true;
            statusLabel->setText("Playing...");
        }
    } else {
        audioEngine->stop();
        playButton->setText("Play");
        isPlaying = false;
        statusLabel->setText("Stopped");
    }
}

void MainWindow::toggleLoop()
{
    isLooping = loopCheckbox->isChecked();
    audioEngine->setLoop(isLooping);
}

void MainWindow::updateVelocity(int value)
{
    float velocity = value / 100.0f;
    
    QString dynamicText;
    if (value < 20) dynamicText = "pp (pianissimo)";
    else if (value < 40) dynamicText = "p (piano)";
    else if (value < 60) dynamicText = "mf (mezzo-forte)";
    else if (value < 80) dynamicText = "f (forte)";
    else dynamicText = "ff (fortissimo)";
    
    velocityLabel->setText(dynamicText);
}

void MainWindow::updateHardness(int value)
{
    float hardness = value / 100.0f;
    
    QString hardnessText;
    if (value < 33) hardnessText = "Soft";
    else if (value < 67) hardnessText = "Medium";
    else hardnessText = "Hard";
    
    hardnessLabel->setText(hardnessText);
}

void MainWindow::applyPianoHammer()
{
    if (currentFilePath.isEmpty())
        return;
    
    statusLabel->setText("Applying piano hammer dynamics...");
    QApplication::processEvents();
    
    float velocity = velocitySlider->value() / 100.0f;
    float hardness = hardnessSlider->value() / 100.0f;
    
    if (audioEngine->applyPianoHammer(velocity, hardness)) {
        waveformWidget->setData(audioEngine->getWaveformData());
        resetButton->setEnabled(true);
        statusLabel->setText("Piano hammer effect applied successfully!");
    } else {
        QMessageBox::warning(this, "Error", "Failed to apply effect!");
        statusLabel->setText("Error applying effect");
    }
}

void MainWindow::resetToOriginal()
{
    if (audioEngine->reset()) {
        waveformWidget->setData(audioEngine->getWaveformData());
        resetButton->setEnabled(false);
        statusLabel->setText("Reset to original audio");
    }
}

void MainWindow::exportProcessed()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export Processed Audio",
        QDir::homePath() + "/piano_hammer_output.wav",
        "WAV Files (*.wav)"
    );
    
    if (fileName.isEmpty())
        return;
    
    if (audioEngine->exportWAV(fileName)) {
        QMessageBox::information(this, "Success", "Audio exported successfully!");
        statusLabel->setText("Exported to: " + QFileInfo(fileName).fileName());
    } else {
        QMessageBox::warning(this, "Error", "Failed to export audio!");
    }
}

void MainWindow::updateVisualization()
{
    if (isPlaying) {
        double freq = audioEngine->getDominantFrequency();
        
        if (freq > 20.0 && freq < 20000.0) {
            frequencyLabel->setText(QString("Frequency: %1 Hz").arg(freq, 0, 'f', 1));
            noteLabel->setText("Note: " + formatNote(freq));
        } else {
            frequencyLabel->setText("Frequency: --- Hz");
            noteLabel->setText("Note: ---");
        }
        
        std::vector<double> spectrum = audioEngine->getSpectrum();
        spectrumWidget->setSpectrum(spectrum, audioEngine->getSampleRate());
    }
}

QString MainWindow::formatNote(double frequency)
{
    double midiNote = 12.0 * log2(frequency / 440.0) + 69.0;
    int noteNumber = qRound(midiNote);
    double cents = (midiNote - noteNumber) * 100.0;
    
    static const char* noteNames[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    
    int octave = (noteNumber / 12) - 1;
    int noteIndex = noteNumber % 12;
    
    QString noteName = QString("%1%2").arg(noteNames[noteIndex]).arg(octave);
    
    if (abs(cents) > 10) {
        noteName += QString(" (%1%2¢)")
                    .arg(cents > 0 ? "+" : "")
                    .arg(qRound(cents));
    }
    
    return noteName;
}
