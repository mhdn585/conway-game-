#include "ui/ControlPanel.h"

#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

namespace ui {

namespace {

const char* statusText(app::SimStatus status) {
    switch (status) {
    case app::SimStatus::Running:
        return "corriendo";
    case app::SimStatus::Paused:
        return "pausado";
    case app::SimStatus::Finished:
        return "extinguido (pinta celulas)";
    case app::SimStatus::Capped:
        return "tope de celulas vivas (despinta o limpia)";
    }
    return "?";
}

} // namespace

ControlPanel::ControlPanel(app::SimControls& controls, std::function<void()> wake)
    : controls_{controls}, wake_{std::move(wake)} {
    setWindowTitle("Conway — panel de control");

    auto* root = new QVBoxLayout(this);

    // --- Pausa / Reanudar ---
    pauseButton_ = new QPushButton(controls_.paused.load() ? "Reanudar" : "Pausa", this);
    connect(pauseButton_, &QPushButton::clicked, this, [this] {
        controls_.paused.store(!controls_.paused.load());
        wake_();
        refreshLabels();
    });
    root->addWidget(pauseButton_);

    // --- Velocidad: 1x..20x generaciones por segundo ---
    auto* speedRow = new QHBoxLayout();
    auto* speed = new QSlider(Qt::Horizontal, this);
    speed->setRange(1, 20);
    speed->setValue(controls_.speedX.load());
    speedLabel_ = new QLabel(QString("Velocidad: %1x").arg(controls_.speedX.load()), this);
    connect(speed, &QSlider::valueChanged, this, [this](int value) {
        controls_.speedX.store(value);
        speedLabel_->setText(QString("Velocidad: %1x").arg(value));
        wake_();
    });
    speedRow->addWidget(speedLabel_);
    speedRow->addWidget(speed, /*stretch=*/1);
    root->addLayout(speedRow);

    // --- Estadisticas y estado ---
    statsLabel_ = new QLabel(this);
    statusLabel_ = new QLabel(this);
    root->addWidget(statsLabel_);
    root->addWidget(statusLabel_);

    // --- Acciones ---
    auto* actions = new QGridLayout();
    auto* stepButton = new QPushButton("Avanzar 1 generacion", this);
    connect(stepButton, &QPushButton::clicked, this, [this] {
        controls_.stepOnce.store(true);
        wake_();
    });
    auto* clearButton = new QPushButton("Limpiar", this);
    connect(clearButton, &QPushButton::clicked, this, [this] {
        controls_.clearRequested.store(true);
        wake_();
    });
    actions->addWidget(stepButton, 0, 0);
    actions->addWidget(clearButton, 0, 1);
    root->addLayout(actions);

    refreshLabels();

    auto* ticker = new QTimer(this);
    connect(ticker, &QTimer::timeout, this, [this] { refreshLabels(); });
    ticker->start(500);
}

void ControlPanel::refreshLabels() {
    const auto gen = controls_.generation.load();
    const auto living = controls_.living.load();
    statsLabel_->setText(QString("Generacion: %1   Celulas vivas: %2")
                             .arg(static_cast<qulonglong>(gen))
                             .arg(static_cast<qulonglong>(living)));
    statusLabel_->setText(
        QString("Estado: %1").arg(statusText(static_cast<app::SimStatus>(controls_.status.load()))));
    pauseButton_->setText(controls_.paused.load() ? "Reanudar" : "Pausa");
}

} // namespace ui
