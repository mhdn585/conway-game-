#pragma once

#include <functional>

#include <QWidget>

#include "app/SimControls.h"

class QLabel;
class QPushButton;

namespace ui {

class ControlPanel : public QWidget {
public:
    ControlPanel(app::SimControls& controls, std::function<void()> wake);

private:
    void refreshLabels();

    app::SimControls& controls_;
    std::function<void()> wake_;
    QPushButton* pauseButton_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QLabel* statsLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace ui
