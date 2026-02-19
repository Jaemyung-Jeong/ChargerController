#include "UserWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QFont>
#include <QDateTime>

namespace Charger {

UserWidget::UserWidget(QWidget* parent)
    : QWidget(parent) {

    setupUi();

    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &UserWidget::onUpdateTimer);
    m_updateTimer->start(100);  // 100ms update interval
}

UserWidget::~UserWidget() {
}

void UserWidget::setupUi() {
    setStyleSheet("background-color: #0a0a1a;");

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_stackedWidget = new QStackedWidget(this);

    // Create all screens
    m_mainScreen = createMainScreen();
    m_chargingScreen = createChargingScreen();
    m_completeScreen = createCompleteScreen();
    m_errorScreen = createErrorScreen();

    m_stackedWidget->addWidget(m_mainScreen);
    m_stackedWidget->addWidget(m_chargingScreen);
    m_stackedWidget->addWidget(m_completeScreen);
    m_stackedWidget->addWidget(m_errorScreen);

    mainLayout->addWidget(m_stackedWidget);

    // Start with main screen
    showScreen(UserScreen::Main);
}

QWidget* UserWidget::createMainScreen() {
    QWidget* screen = new QWidget();
    screen->setStyleSheet("background-color: transparent;");

    QVBoxLayout* layout = new QVBoxLayout(screen);
    layout->setAlignment(Qt::AlignCenter);

    // Background label with image
    QLabel* bgLabel = new QLabel(screen);
    bgLabel->setPixmap(QPixmap(":/images/Main.png").scaled(1024, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    bgLabel->setAlignment(Qt::AlignCenter);
    bgLabel->setGeometry(0, 0, 1024, 600);
    bgLabel->lower();

    // Title label - "충전대기"
    QLabel* lblTitle = new QLabel("충전대기", screen);
    lblTitle->setAlignment(Qt::AlignCenter);
    lblTitle->setStyleSheet(
        "QLabel { color: #00d4ff; font-size: 36px; font-weight: bold; background: transparent; }");
    lblTitle->setGeometry(0, 420, 1024, 50);

    // Instruction label - "충전건을 연결해주세요"
    QLabel* lblInstruction = new QLabel("충전건을 연결해주세요", screen);
    lblInstruction->setAlignment(Qt::AlignCenter);
    lblInstruction->setStyleSheet(
        "QLabel { color: #aaaaaa; font-size: 20px; background: transparent; }");
    lblInstruction->setGeometry(0, 480, 1024, 35);

    // Admin mode button (small, corner)
    m_btnAdmin = new QPushButton("Admin", screen);
    m_btnAdmin->setFixedSize(80, 30);
    m_btnAdmin->setStyleSheet(
        "QPushButton { background-color: rgba(50, 50, 70, 0.7); color: #888; "
        "border: 1px solid #444; border-radius: 5px; font-size: 11px; }"
        "QPushButton:hover { background-color: rgba(70, 70, 100, 0.8); color: #aaa; }");
    connect(m_btnAdmin, &QPushButton::clicked, this, &UserWidget::onAdminButtonClicked);

    // Position admin button
    m_btnAdmin->move(934, 10);   // Top-right corner

    return screen;
}

QWidget* UserWidget::createChargingScreen() {
    QWidget* screen = new QWidget();
    screen->setStyleSheet("background-color: transparent;");

    // Background image
    QLabel* bgLabel = new QLabel(screen);
    bgLabel->setPixmap(QPixmap(":/images/Charging.png").scaled(1024, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    bgLabel->setAlignment(Qt::AlignCenter);
    bgLabel->setGeometry(0, 0, 1024, 600);
    bgLabel->lower();

    // Progress/SOC label (in center of ring)
    m_lblChargingProgress = new QLabel("0%", screen);
    m_lblChargingProgress->setAlignment(Qt::AlignCenter);
    m_lblChargingProgress->setStyleSheet(
        "QLabel { color: #00d4ff; font-size: 42px; font-weight: bold; background: transparent; }");
    m_lblChargingProgress->setGeometry(412, 220, 200, 50);

    // Current Rate
    m_lblCurrentRateValue = new QLabel("0.0 kW", screen);
    m_lblCurrentRateValue->setAlignment(Qt::AlignCenter);
    m_lblCurrentRateValue->setStyleSheet(
        "QLabel { color: white; font-size: 20px; font-weight: bold; background: transparent; }");
    m_lblCurrentRateValue->setGeometry(100, 400, 200, 35);

    // Time Remaining
    m_lblTimeRemainingValue = new QLabel("--:--", screen);
    m_lblTimeRemainingValue->setAlignment(Qt::AlignCenter);
    m_lblTimeRemainingValue->setStyleSheet(
        "QLabel { color: white; font-size: 20px; font-weight: bold; background: transparent; }");
    m_lblTimeRemainingValue->setGeometry(412, 400, 200, 35);

    // Energy Delivered
    m_lblEnergyDeliveredValue = new QLabel("0.00 kWh", screen);
    m_lblEnergyDeliveredValue->setAlignment(Qt::AlignCenter);
    m_lblEnergyDeliveredValue->setStyleSheet(
        "QLabel { color: white; font-size: 20px; font-weight: bold; background: transparent; }");
    m_lblEnergyDeliveredValue->setGeometry(724, 400, 200, 35);

    // Stop button (overlay on the red button in image)
    m_btnStop = new QPushButton("", screen);
    m_btnStop->setFixedSize(200, 45);
    m_btnStop->setCursor(Qt::PointingHandCursor);
    m_btnStop->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; }"
        "QPushButton:hover { background-color: rgba(255, 0, 0, 0.2); border-radius: 10px; }"
        "QPushButton:pressed { background-color: rgba(255, 0, 0, 0.3); }");
    m_btnStop->move(412, 510);
    connect(m_btnStop, &QPushButton::clicked, this, &UserWidget::onStopButtonClicked);

    return screen;
}

QWidget* UserWidget::createCompleteScreen() {
    QWidget* screen = new QWidget();
    screen->setStyleSheet("background-color: transparent;");

    // Background image
    QLabel* bgLabel = new QLabel(screen);
    bgLabel->setPixmap(QPixmap(":/images/End.png").scaled(1024, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    bgLabel->setAlignment(Qt::AlignCenter);
    bgLabel->setGeometry(0, 0, 1024, 600);
    bgLabel->lower();

    // Title
    QLabel* lblTitle = new QLabel("Charging Complete", screen);
    lblTitle->setAlignment(Qt::AlignCenter);
    lblTitle->setStyleSheet(
        "QLabel { color: #00ff88; font-size: 32px; font-weight: bold; background: transparent; }");
    lblTitle->setGeometry(262, 350, 500, 45);

    // Energy delivered
    m_lblCompleteEnergy = new QLabel("0.00 kWh", screen);
    m_lblCompleteEnergy->setAlignment(Qt::AlignCenter);
    m_lblCompleteEnergy->setStyleSheet(
        "QLabel { color: white; font-size: 24px; background: transparent; }");
    m_lblCompleteEnergy->setGeometry(262, 400, 500, 35);

    // Charging time
    m_lblCompleteTime = new QLabel("00:00:00", screen);
    m_lblCompleteTime->setAlignment(Qt::AlignCenter);
    m_lblCompleteTime->setStyleSheet(
        "QLabel { color: #888; font-size: 18px; background: transparent; }");
    m_lblCompleteTime->setGeometry(262, 440, 500, 28);

    // OK button
    m_btnCompleteOk = new QPushButton("OK", screen);
    m_btnCompleteOk->setFixedSize(140, 45);
    m_btnCompleteOk->setCursor(Qt::PointingHandCursor);
    m_btnCompleteOk->setStyleSheet(
        "QPushButton { background-color: #00aa66; color: white; font-size: 16px; "
        "font-weight: bold; border-radius: 10px; }"
        "QPushButton:hover { background-color: #00cc77; }"
        "QPushButton:pressed { background-color: #008855; }");
    m_btnCompleteOk->move(442, 500);
    connect(m_btnCompleteOk, &QPushButton::clicked, this, &UserWidget::onCompleteOkClicked);

    return screen;
}

QWidget* UserWidget::createErrorScreen() {
    QWidget* screen = new QWidget();
    screen->setStyleSheet("background-color: transparent;");

    // Background image
    QLabel* bgLabel = new QLabel(screen);
    bgLabel->setPixmap(QPixmap(":/images/Error.png").scaled(1024, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    bgLabel->setAlignment(Qt::AlignCenter);
    bgLabel->setGeometry(0, 0, 1024, 600);
    bgLabel->lower();

    // Error title
    QLabel* lblTitle = new QLabel("Error Occurred", screen);
    lblTitle->setAlignment(Qt::AlignCenter);
    lblTitle->setStyleSheet(
        "QLabel { color: #ff4444; font-size: 32px; font-weight: bold; background: transparent; }");
    lblTitle->setGeometry(262, 350, 500, 45);

    // Error message
    m_lblErrorMessage = new QLabel("Unknown Error", screen);
    m_lblErrorMessage->setAlignment(Qt::AlignCenter);
    m_lblErrorMessage->setWordWrap(true);
    m_lblErrorMessage->setStyleSheet(
        "QLabel { color: white; font-size: 18px; background: transparent; }");
    m_lblErrorMessage->setGeometry(162, 400, 700, 50);

    // Reset button
    m_btnErrorReset = new QPushButton("Reset", screen);
    m_btnErrorReset->setFixedSize(140, 45);
    m_btnErrorReset->setCursor(Qt::PointingHandCursor);
    m_btnErrorReset->setStyleSheet(
        "QPushButton { background-color: #cc3333; color: white; font-size: 16px; "
        "font-weight: bold; border-radius: 10px; }"
        "QPushButton:hover { background-color: #ee4444; }"
        "QPushButton:pressed { background-color: #aa2222; }");
    m_btnErrorReset->move(442, 480);
    connect(m_btnErrorReset, &QPushButton::clicked, this, &UserWidget::onErrorResetClicked);

    return screen;
}

void UserWidget::showScreen(UserScreen screen) {
    switch (screen) {
        case UserScreen::Main:
            m_stackedWidget->setCurrentWidget(m_mainScreen);
            break;
        case UserScreen::Charging:
            m_stackedWidget->setCurrentWidget(m_chargingScreen);
            break;
        case UserScreen::Complete:
            m_stackedWidget->setCurrentWidget(m_completeScreen);
            break;
        case UserScreen::Error:
            m_stackedWidget->setCurrentWidget(m_errorScreen);
            break;
    }
}

void UserWidget::setStateMachine(ChargerStateMachine* stateMachine) {
    m_stateMachine = stateMachine;

    if (m_stateMachine) {
        connect(m_stateMachine, &ChargerStateMachine::stateChanged,
                this, &UserWidget::onStateChanged);
        connect(m_stateMachine, &ChargerStateMachine::sessionUpdated,
                this, &UserWidget::onSessionUpdated);
        connect(m_stateMachine, &ChargerStateMachine::errorOccurred,
                this, &UserWidget::onErrorOccurred);
    }
}

void UserWidget::onStopButtonClicked() {
    if (m_stateMachine) {
        m_stateMachine->requestStopCharging();
    }
}

void UserWidget::onCompleteOkClicked() {
    showScreen(UserScreen::Main);
}

void UserWidget::onErrorResetClicked() {
    // Reset error state and go back to main
    showScreen(UserScreen::Main);
}

void UserWidget::onAdminButtonClicked() {
    emit adminModeRequested();
}

void UserWidget::onUpdateTimer() {
    updateChargingDisplay();
}

void UserWidget::updateChargingDisplay() {
    if (!m_stateMachine) return;

    ChargingSession session = m_stateMachine->getSession();

    // Update SOC
    m_soc = static_cast<int>(session.soc);
    m_lblChargingProgress->setText(QString("%1%").arg(m_soc));

    // Update current rate (power in kW)
    m_currentRate = session.presentPower;
    m_lblCurrentRateValue->setText(formatPower(m_currentRate));

    // Update energy delivered
    m_energyDelivered = session.energyDelivered;
    m_lblEnergyDeliveredValue->setText(formatEnergy(m_energyDelivered));

    // Update time (elapsed if charging, remaining estimate if available)
    if (session.startTime.isValid()) {
        m_elapsedSeconds = session.startTime.secsTo(QDateTime::currentDateTime());
        m_lblTimeRemainingValue->setText(formatTime(m_elapsedSeconds));

        // Update complete screen values
        m_lblCompleteEnergy->setText(QString("Energy: %1").arg(formatEnergy(m_energyDelivered)));
        m_lblCompleteTime->setText(QString("Time: %1").arg(formatTime(m_elapsedSeconds)));
    }
}

void UserWidget::onStateChanged(ChargerState newState, ChargerState oldState) {
    Q_UNUSED(oldState);

    switch (newState) {
        case ChargerState::Idle:
        case ChargerState::WaitingForVehicle:
            showScreen(UserScreen::Main);
            break;

        case ChargerState::Initializing:
        case ChargerState::CableCheck:
        case ChargerState::PreCharge:
        case ChargerState::Charging:
            showScreen(UserScreen::Charging);
            break;

        case ChargerState::StoppingCharge:
        case ChargerState::WeldingDetection:
        case ChargerState::SessionStop:
            // Keep showing charging screen during stop sequence
            break;

        case ChargerState::Error:
            showScreen(UserScreen::Error);
            break;

        default:
            break;
    }

    // Check if charging just completed (was charging, now idle/stopped)
    if ((oldState == ChargerState::Charging || oldState == ChargerState::StoppingCharge ||
         oldState == ChargerState::WeldingDetection || oldState == ChargerState::SessionStop) &&
        newState == ChargerState::Idle) {
        // Only show complete if we actually charged something
        if (m_energyDelivered > 0.01f) {
            showScreen(UserScreen::Complete);
        }
    }
}

void UserWidget::onSessionUpdated(const ChargingSession& session) {
    Q_UNUSED(session);
    // Display is updated by timer
}

void UserWidget::onErrorOccurred(ChargerError error, const QString& description) {
    m_lastError = description;

    QString errorText;
    switch (error) {
        case ChargerError::EmergencyStop:
            errorText = "Emergency Stop Activated";
            break;
        case ChargerError::CommunicationError:
        case ChargerError::CommunicationLost:
            errorText = "Communication Error";
            break;
        case ChargerError::PowerModuleFault:
            errorText = "Power Module Fault";
            break;
        case ChargerError::OverVoltage:
            errorText = "Over Voltage Detected";
            break;
        case ChargerError::OverCurrent:
            errorText = "Over Current Detected";
            break;
        case ChargerError::OverTemperature:
            errorText = "Over Temperature";
            break;
        case ChargerError::EVDisconnected:
            errorText = "Vehicle Disconnected";
            break;
        default:
            errorText = description.isEmpty() ? "Unknown Error" : description;
            break;
    }

    m_lblErrorMessage->setText(errorText);
    showScreen(UserScreen::Error);
}

QString UserWidget::formatTime(int seconds) {
    int hours = seconds / 3600;
    int mins = (seconds % 3600) / 60;
    int secs = seconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(mins, 2, 10, QChar('0'))
            .arg(secs, 2, 10, QChar('0'));
    } else {
        return QString("%1:%2")
            .arg(mins, 2, 10, QChar('0'))
            .arg(secs, 2, 10, QChar('0'));
    }
}

QString UserWidget::formatPower(float kw) {
    if (kw >= 100) {
        return QString("%1 kW").arg(kw, 0, 'f', 0);
    } else if (kw >= 10) {
        return QString("%1 kW").arg(kw, 0, 'f', 1);
    } else {
        return QString("%1 kW").arg(kw, 0, 'f', 2);
    }
}

QString UserWidget::formatEnergy(float kwh) {
    if (kwh >= 100) {
        return QString("%1 kWh").arg(kwh, 0, 'f', 1);
    } else {
        return QString("%1 kWh").arg(kwh, 0, 'f', 2);
    }
}

} // namespace Charger
