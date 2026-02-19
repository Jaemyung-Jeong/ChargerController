#include "MainWindow.h"
#include "PasswordDialog.h"
#include <QDateTime>
#include <QMessageBox>
#include <QFont>
#include <QFrame>

namespace Charger {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {

    setupUi();

    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &MainWindow::onUpdateTimer);
    m_updateTimer->start(100);  // 100ms update interval
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUi() {
    setWindowTitle("EV Charger Controller v1.0");
    setFixedSize(1024, 600);
    setWindowFlags(Qt::FramelessWindowHint);  // No title bar

    // Create main stacked widget for mode switching
    m_modeStack = new QStackedWidget(this);
    setCentralWidget(m_modeStack);

    // Create User Mode (default)
    setupUserMode();

    // Create Admin Mode
    setupAdminMode();

    // Start with User Mode
    showUserMode();
}

void MainWindow::setupUserMode() {
    m_userWidget = new UserWidget();
    connect(m_userWidget, &UserWidget::adminModeRequested, this, &MainWindow::onAdminModeRequested);
    m_modeStack->addWidget(m_userWidget);
}

void MainWindow::setupAdminMode() {
    m_adminWidget = new QWidget();

    QVBoxLayout* mainLayout = new QVBoxLayout(m_adminWidget);
    mainLayout->setSpacing(2);
    mainLayout->setContentsMargins(5, 3, 5, 3);

    // ===== CAN Status Bar =====
    QHBoxLayout* canStatusLayout = new QHBoxLayout();
    canStatusLayout->setSpacing(10);
    m_lblCan0Status = new QLabel("CAN0: ---");
    m_lblCan0Status->setStyleSheet("QLabel { font-size: 9px; }");
    m_lblCan1Status = new QLabel("CAN1: ---");
    m_lblCan1Status->setStyleSheet("QLabel { font-size: 9px; }");
    m_lblVirtualModeWarning = new QLabel("");
    m_lblVirtualModeWarning->setStyleSheet("QLabel { color: orange; font-weight: bold; font-size: 9px; }");

    canStatusLayout->addWidget(m_lblCan0Status);
    canStatusLayout->addWidget(m_lblCan1Status);
    canStatusLayout->addStretch();
    canStatusLayout->addWidget(m_lblVirtualModeWarning);
    mainLayout->addLayout(canStatusLayout);

    // ===== Status Group =====
    QGroupBox* statusGroup = new QGroupBox("Charger Status");
    statusGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QGridLayout* statusLayout = new QGridLayout(statusGroup);
    statusLayout->setSpacing(4);
    statusLayout->setContentsMargins(5, 10, 5, 3);

    // State
    m_lblState = new QLabel("State:");
    m_lblStateValue = new QLabel("Idle");
    m_lblStateValue->setStyleSheet("QLabel { font-size: 12px; font-weight: bold; color: #2196F3; }");
    statusLayout->addWidget(m_lblState, 0, 0);
    statusLayout->addWidget(m_lblStateValue, 0, 1);

    // Protocol
    m_lblProtocol = new QLabel("Protocol:");
    m_lblProtocolValue = new QLabel("---");
    statusLayout->addWidget(m_lblProtocol, 0, 2);
    statusLayout->addWidget(m_lblProtocolValue, 0, 3);

    // CP Status
    m_lblCPStatus = new QLabel("CP Status:");
    m_lblCPStatusValue = new QLabel("A (12V)");
    m_lblCPStatusValue->setStyleSheet("QLabel { font-weight: bold; color: #9E9E9E; }");
    statusLayout->addWidget(m_lblCPStatus, 0, 4);
    statusLayout->addWidget(m_lblCPStatusValue, 0, 5);

    mainLayout->addWidget(statusGroup);

    // ===== Power Display Group =====
    QGroupBox* powerGroup = new QGroupBox("Output Power");
    powerGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QGridLayout* powerLayout = new QGridLayout(powerGroup);
    powerLayout->setSpacing(5);
    powerLayout->setContentsMargins(5, 10, 5, 3);

    // Voltage
    m_lblVoltage = new QLabel("V:");
    m_lblVoltageValue = new QLabel("0.0 V");
    m_lblVoltageValue->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; }");
    m_lblVoltageValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    powerLayout->addWidget(m_lblVoltage, 0, 0);
    powerLayout->addWidget(m_lblVoltageValue, 0, 1);

    // Current
    m_lblCurrent = new QLabel("I:");
    m_lblCurrentValue = new QLabel("0.0 A");
    m_lblCurrentValue->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; }");
    m_lblCurrentValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    powerLayout->addWidget(m_lblCurrent, 0, 2);
    powerLayout->addWidget(m_lblCurrentValue, 0, 3);

    // Power
    m_lblPower = new QLabel("P:");
    m_lblPowerValue = new QLabel("0.00 kW");
    m_lblPowerValue->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #4CAF50; }");
    m_lblPowerValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    powerLayout->addWidget(m_lblPower, 0, 4);
    powerLayout->addWidget(m_lblPowerValue, 0, 5);

    // Energy
    m_lblEnergy = new QLabel("E:");
    m_lblEnergyValue = new QLabel("0.00 kWh");
    m_lblEnergyValue->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; }");
    m_lblEnergyValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    powerLayout->addWidget(m_lblEnergy, 0, 6);
    powerLayout->addWidget(m_lblEnergyValue, 0, 7);

    mainLayout->addWidget(powerGroup);

    // ===== EV Info & SOC Group =====
    QHBoxLayout* evInfoLayout = new QHBoxLayout();
    evInfoLayout->setSpacing(5);

    // EV Parameters
    QGroupBox* evGroup = new QGroupBox("EV Parameters");
    evGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QGridLayout* evLayout = new QGridLayout(evGroup);
    evLayout->setSpacing(3);
    evLayout->setContentsMargins(5, 10, 5, 3);

    m_lblEvVoltage = new QLabel("Target V:");
    m_lblEvVoltageValue = new QLabel("--- V");
    m_lblEvVoltageValue->setStyleSheet("QLabel { font-weight: bold; font-size: 10px; }");
    evLayout->addWidget(m_lblEvVoltage, 0, 0);
    evLayout->addWidget(m_lblEvVoltageValue, 0, 1);

    m_lblEvCurrent = new QLabel("Target I:");
    m_lblEvCurrentValue = new QLabel("--- A");
    m_lblEvCurrentValue->setStyleSheet("QLabel { font-weight: bold; font-size: 10px; }");
    evLayout->addWidget(m_lblEvCurrent, 0, 2);
    evLayout->addWidget(m_lblEvCurrentValue, 0, 3);

    m_lblTime = new QLabel("Time:");
    m_lblTimeValue = new QLabel("00:00:00");
    m_lblTimeValue->setStyleSheet("QLabel { font-weight: bold; font-size: 10px; }");
    evLayout->addWidget(m_lblTime, 0, 4);
    evLayout->addWidget(m_lblTimeValue, 0, 5);

    evInfoLayout->addWidget(evGroup, 2);

    // SOC Display
    QGroupBox* socGroup = new QGroupBox("SOC");
    socGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QHBoxLayout* socLayout = new QHBoxLayout(socGroup);
    socLayout->setContentsMargins(5, 10, 5, 3);

    m_lblSOC = new QLabel("0 %");
    m_lblSOC->setStyleSheet("QLabel { font-size: 18px; font-weight: bold; color: #FF9800; }");
    m_lblSOC->setAlignment(Qt::AlignCenter);
    m_lblSOC->setMinimumWidth(60);
    socLayout->addWidget(m_lblSOC);

    m_progressSOC = new QProgressBar();
    m_progressSOC->setMinimum(0);
    m_progressSOC->setMaximum(100);
    m_progressSOC->setValue(0);
    m_progressSOC->setTextVisible(false);
    m_progressSOC->setFixedHeight(15);
    m_progressSOC->setStyleSheet(
        "QProgressBar { border: 1px solid grey; border-radius: 3px; background: #E0E0E0; }"
        "QProgressBar::chunk { background-color: #4CAF50; border-radius: 2px; }");
    socLayout->addWidget(m_progressSOC);

    evInfoLayout->addWidget(socGroup, 1);
    mainLayout->addLayout(evInfoLayout);

    // ===== Manual Control Panel =====
    m_manualGroup = new QGroupBox("Manual Control (Test Mode)");
    m_manualGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QHBoxLayout* manualLayout = new QHBoxLayout(m_manualGroup);
    manualLayout->setSpacing(8);
    manualLayout->setContentsMargins(5, 8, 5, 3);

    // Manual mode checkbox
    m_chkManualMode = new QCheckBox("Enable");
    m_chkManualMode->setStyleSheet("QCheckBox { font-weight: bold; font-size: 9px; }");
    connect(m_chkManualMode, &QCheckBox::toggled, this, &MainWindow::onManualModeToggled);
    manualLayout->addWidget(m_chkManualMode);

    // Voltage setting
    QLabel* lblSetVoltage = new QLabel("V:");
    m_spinManualVoltage = new QDoubleSpinBox();
    m_spinManualVoltage->setRange(0, 1000);
    m_spinManualVoltage->setDecimals(0);
    m_spinManualVoltage->setSingleStep(10);
    m_spinManualVoltage->setValue(400);
    m_spinManualVoltage->setFixedWidth(60);
    m_spinManualVoltage->setEnabled(false);
    connect(m_spinManualVoltage, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onManualVoltageChanged);
    manualLayout->addWidget(lblSetVoltage);
    manualLayout->addWidget(m_spinManualVoltage);

    // Current setting
    QLabel* lblSetCurrent = new QLabel("I:");
    m_spinManualCurrent = new QDoubleSpinBox();
    m_spinManualCurrent->setRange(0, 500);
    m_spinManualCurrent->setDecimals(0);
    m_spinManualCurrent->setSingleStep(5);
    m_spinManualCurrent->setValue(10);
    m_spinManualCurrent->setFixedWidth(60);
    m_spinManualCurrent->setEnabled(false);
    connect(m_spinManualCurrent, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onManualCurrentChanged);
    manualLayout->addWidget(lblSetCurrent);
    manualLayout->addWidget(m_spinManualCurrent);

    // Actual output display
    QLabel* lblActual = new QLabel("Actual:");
    lblActual->setStyleSheet("QLabel { font-weight: bold; font-size: 9px; }");
    m_lblManualActualVoltage = new QLabel("0.0V");
    m_lblManualActualVoltage->setStyleSheet("QLabel { font-weight: bold; font-size: 9px; }");
    m_lblManualActualCurrent = new QLabel("0.0A");
    m_lblManualActualCurrent->setStyleSheet("QLabel { font-weight: bold; font-size: 9px; }");
    manualLayout->addWidget(lblActual);
    manualLayout->addWidget(m_lblManualActualVoltage);
    manualLayout->addWidget(m_lblManualActualCurrent);

    // Output on/off button
    m_btnManualOutput = new QPushButton("OUTPUT OFF");
    m_btnManualOutput->setFixedSize(80, 25);
    m_btnManualOutput->setEnabled(false);
    m_btnManualOutput->setCheckable(true);
    m_btnManualOutput->setStyleSheet(
        "QPushButton { background-color: #757575; color: white; font-size: 9px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:checked { background-color: #4CAF50; }"
        "QPushButton:disabled { background-color: #cccccc; }");
    connect(m_btnManualOutput, &QPushButton::toggled, this, &MainWindow::onManualOutputToggled);
    manualLayout->addWidget(m_btnManualOutput);

    manualLayout->addStretch();

    mainLayout->addWidget(m_manualGroup);

    // ===== Digital Input Panel =====
    setupDigitalInputPanel(mainLayout);

    // ===== Relay Control Panel =====
    setupRelayPanel(mainLayout);

    // ===== Power Meter Panel =====
    setupPowerMeterPanel(mainLayout);

    // ===== Control Buttons =====
    QGroupBox* controlGroup = new QGroupBox("Control");
    controlGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QHBoxLayout* buttonLayout = new QHBoxLayout(controlGroup);
    buttonLayout->setSpacing(10);
    buttonLayout->setContentsMargins(5, 8, 5, 3);

    m_btnStart = new QPushButton("START");
    m_btnStart->setFixedHeight(30);
    m_btnStart->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; font-size: 11px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:hover { background-color: #45a049; }"
        "QPushButton:pressed { background-color: #3d8b40; }"
        "QPushButton:disabled { background-color: #cccccc; }");
    connect(m_btnStart, &QPushButton::clicked, this, &MainWindow::onStartButtonClicked);

    m_btnStop = new QPushButton("STOP");
    m_btnStop->setFixedHeight(30);
    m_btnStop->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; font-size: 11px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:hover { background-color: #1976D2; }"
        "QPushButton:pressed { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #cccccc; }");
    m_btnStop->setEnabled(false);
    connect(m_btnStop, &QPushButton::clicked, this, &MainWindow::onStopButtonClicked);

    m_btnEmergencyStop = new QPushButton("EMERGENCY");
    m_btnEmergencyStop->setFixedHeight(30);
    m_btnEmergencyStop->setFixedWidth(100);
    m_btnEmergencyStop->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; font-size: 10px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:hover { background-color: #da190b; }"
        "QPushButton:pressed { background-color: #b71c1c; }");
    connect(m_btnEmergencyStop, &QPushButton::clicked, this, &MainWindow::onEmergencyStopClicked);

    buttonLayout->addWidget(m_btnStart, 2);
    buttonLayout->addWidget(m_btnStop, 2);
    buttonLayout->addWidget(m_btnEmergencyStop, 1);

    mainLayout->addWidget(controlGroup);

    // ===== Log View =====
    QGroupBox* logGroup = new QGroupBox("Log");
    logGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QVBoxLayout* logLayout = new QVBoxLayout(logGroup);
    logLayout->setContentsMargins(5, 8, 5, 3);

    m_logView = new QTextEdit();
    m_logView->setReadOnly(true);
    m_logView->setFixedHeight(50);
    m_logView->setStyleSheet("QTextEdit { font-family: monospace; font-size: 8px; }");
    logLayout->addWidget(m_logView);

    mainLayout->addWidget(logGroup);

    // ===== Exit Admin Mode Button =====
    m_btnExitAdmin = new QPushButton("Exit Admin Mode");
    m_btnExitAdmin->setFixedHeight(30);
    m_btnExitAdmin->setStyleSheet(
        "QPushButton { background-color: #555; color: white; font-size: 10px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:hover { background-color: #666; }"
        "QPushButton:pressed { background-color: #444; }");
    connect(m_btnExitAdmin, &QPushButton::clicked, this, &MainWindow::onExitAdminMode);
    mainLayout->addWidget(m_btnExitAdmin);

    // Add admin widget to stack
    m_modeStack->addWidget(m_adminWidget);

    // Initial log
    appendLog("Charger Controller started");
}

void MainWindow::showUserMode() {
    m_modeStack->setCurrentWidget(m_userWidget);
    m_isAdminMode = false;
}

void MainWindow::showAdminMode() {
    m_modeStack->setCurrentWidget(m_adminWidget);
    m_isAdminMode = true;
    appendLog("Admin mode entered");
}

void MainWindow::onAdminModeRequested() {
    PasswordDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted && dialog.isPasswordCorrect()) {
        showAdminMode();
    }
}

void MainWindow::onExitAdminMode() {
    appendLog("Exiting admin mode");
    showUserMode();
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        close();
    } else {
        QMainWindow::keyPressEvent(event);
    }
}

void MainWindow::setupDigitalInputPanel(QVBoxLayout* mainLayout) {
    m_inputGroup = new QGroupBox("Digital Inputs (7)");
    m_inputGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QHBoxLayout* inputLayout = new QHBoxLayout(m_inputGroup);
    inputLayout->setSpacing(6);
    inputLayout->setContentsMargins(5, 8, 5, 3);

    // Input names from liben.h
    const QString inputNames[7] = {
        "EMERG", "MC_FB", "OUT_FB", "BUT2", "BUT1", "RSV0", "RSV1"
    };

    for (int i = 0; i < 7; i++) {
        QVBoxLayout* itemLayout = new QVBoxLayout();
        itemLayout->setSpacing(1);

        // Indicator (circle)
        m_inputIndicators[i] = new QLabel();
        m_inputIndicators[i]->setFixedSize(12, 12);
        m_inputIndicators[i]->setStyleSheet(
            "QLabel { background-color: #757575; border-radius: 6px; }");
        m_inputIndicators[i]->setAlignment(Qt::AlignCenter);

        // Label
        m_inputLabels[i] = new QLabel(inputNames[i]);
        m_inputLabels[i]->setAlignment(Qt::AlignCenter);

        // Special styling for emergency input (index 0)
        if (i == 0) {
            m_inputLabels[i]->setStyleSheet("QLabel { font-size: 6px; font-weight: bold; color: #f44336; }");
        } else if (i == 1 || i == 2) {
            // Relay feedback - yellow color
            m_inputLabels[i]->setStyleSheet("QLabel { font-size: 6px; color: #FFC107; }");
        } else {
            m_inputLabels[i]->setStyleSheet("QLabel { font-size: 6px; }");
        }

        itemLayout->addWidget(m_inputIndicators[i], 0, Qt::AlignCenter);
        itemLayout->addWidget(m_inputLabels[i], 0, Qt::AlignCenter);

        inputLayout->addLayout(itemLayout);
    }

    inputLayout->addStretch();

    mainLayout->addWidget(m_inputGroup);
}

void MainWindow::setupRelayPanel(QVBoxLayout* mainLayout) {
    m_relayGroup = new QGroupBox("Relay Control (11) - *DCOUT=auto");
    m_relayGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QGridLayout* relayLayout = new QGridLayout(m_relayGroup);
    relayLayout->setSpacing(2);
    relayLayout->setContentsMargins(3, 8, 3, 3);

    // UI display names (button 1-11 from left to right)
    const QString displayNames[11] = {
        "RSV3", "RSV2", "RSV1", "12V", "RSV0",
        "LED_B", "LED_G", "LED_R", "RESET", "DCOUT*", "MC"
    };

    // Map UI button position (0-10) to actual MCP23017 pin index
    // Physical relay 1-11 corresponds to: pin8,9,10,0,1,2,3,4,5,6,7
    const int displayToPin[11] = {
        8,  // UI pos 0: RSV3  -> pin8  -> relay1
        9,  // UI pos 1: RSV2  -> pin9  -> relay2
        10, // UI pos 2: RSV1  -> pin10 -> relay3
        0,  // UI pos 3: 12V   -> pin0  -> relay4
        1,  // UI pos 4: RSV0  -> pin1  -> relay5
        2,  // UI pos 5: LED_B -> pin2  -> relay6
        3,  // UI pos 6: LED_G -> pin3  -> relay7
        4,  // UI pos 7: LED_R -> pin4  -> relay8
        5,  // UI pos 8: RESET -> pin5  -> relay9
        6,  // UI pos 9: DCOUT -> pin6  -> relay10 (OUTPUT_RELAY)
        7   // UI pos 10: MC   -> pin7  -> relay11
    };

    // Create buttons for each relay (UI position 0-10)
    for (int uiPos = 0; uiPos < 11; uiPos++) {
        int pinIndex = displayToPin[uiPos];

        // Label
        m_relayLabels[pinIndex] = new QLabel(displayNames[uiPos]);
        m_relayLabels[pinIndex]->setAlignment(Qt::AlignCenter);
        m_relayLabels[pinIndex]->setStyleSheet("QLabel { font-size: 7px; }");

        // Button
        m_relayButtons[pinIndex] = new QPushButton("OFF");
        m_relayButtons[pinIndex]->setCheckable(true);
        m_relayButtons[pinIndex]->setFixedSize(45, 22);
        m_relayButtons[pinIndex]->setProperty("relayIndex", pinIndex);

        // Special styling for output relay (pin 6 = GPIO_RY_OUT = DCOUT)
        if (pinIndex == static_cast<int>(RelayIndex::OUTPUT_RELAY)) {
            m_relayLabels[pinIndex]->setStyleSheet("QLabel { font-size: 7px; color: #FF5722; font-weight: bold; }");
            m_relayButtons[pinIndex]->setToolTip("Auto-controlled during charging/manual output");
        }

        m_relayButtons[pinIndex]->setStyleSheet(
            "QPushButton { background-color: #757575; color: white; font-size: 8px; font-weight: bold; border-radius: 2px; }"
            "QPushButton:checked { background-color: #4CAF50; }"
            "QPushButton:disabled { background-color: #BDBDBD; }");

        connect(m_relayButtons[pinIndex], &QPushButton::clicked, this, [this, pinIndex]() {
            onRelayButtonClicked(pinIndex);
        });

        // Layout: 11 relays in a single row, ordered by UI position
        relayLayout->addWidget(m_relayLabels[pinIndex], 0, uiPos);
        relayLayout->addWidget(m_relayButtons[pinIndex], 1, uiPos);
    }

    mainLayout->addWidget(m_relayGroup);
}

void MainWindow::setupPowerMeterPanel(QVBoxLayout* mainLayout) {
    m_meterGroup = new QGroupBox("Power Meter");
    m_meterGroup->setStyleSheet("QGroupBox { font-weight: bold; font-size: 9px; }");
    QHBoxLayout* meterLayout = new QHBoxLayout(m_meterGroup);
    meterLayout->setSpacing(10);
    meterLayout->setContentsMargins(5, 8, 5, 3);

    // Status
    QLabel* lblStatus = new QLabel("Status:");
    lblStatus->setStyleSheet("QLabel { font-size: 9px; }");
    m_lblMeterStatus = new QLabel("Disconnected");
    m_lblMeterStatus->setStyleSheet("QLabel { font-weight: bold; color: #f44336; font-size: 9px; }");
    meterLayout->addWidget(lblStatus);
    meterLayout->addWidget(m_lblMeterStatus);

    // Voltage
    QLabel* lblVoltage = new QLabel("V:");
    m_lblMeterVoltage = new QLabel("---");
    m_lblMeterVoltage->setStyleSheet("QLabel { font-size: 10px; font-weight: bold; }");
    meterLayout->addWidget(lblVoltage);
    meterLayout->addWidget(m_lblMeterVoltage);

    // Current
    QLabel* lblCurrent = new QLabel("I:");
    m_lblMeterCurrent = new QLabel("---");
    m_lblMeterCurrent->setStyleSheet("QLabel { font-size: 10px; font-weight: bold; }");
    meterLayout->addWidget(lblCurrent);
    meterLayout->addWidget(m_lblMeterCurrent);

    // Power
    QLabel* lblPower = new QLabel("P:");
    m_lblMeterPower = new QLabel("---");
    m_lblMeterPower->setStyleSheet("QLabel { font-size: 10px; font-weight: bold; color: #4CAF50; }");
    meterLayout->addWidget(lblPower);
    meterLayout->addWidget(m_lblMeterPower);

    // Energy
    QLabel* lblEnergy = new QLabel("E:");
    m_lblMeterEnergy = new QLabel("---");
    m_lblMeterEnergy->setStyleSheet("QLabel { font-size: 10px; font-weight: bold; color: #2196F3; }");
    meterLayout->addWidget(lblEnergy);
    meterLayout->addWidget(m_lblMeterEnergy);

    meterLayout->addStretch();

    mainLayout->addWidget(m_meterGroup);
}

void MainWindow::setStateMachine(ChargerStateMachine* stateMachine) {
    m_stateMachine = stateMachine;

    if (m_stateMachine) {
        connect(m_stateMachine, &ChargerStateMachine::stateChanged,
                this, &MainWindow::onStateChanged);
        connect(m_stateMachine, &ChargerStateMachine::chargingStarted,
                this, &MainWindow::onChargingStarted);
        connect(m_stateMachine, &ChargerStateMachine::chargingStopped,
                this, &MainWindow::onChargingStopped);
        connect(m_stateMachine, &ChargerStateMachine::sessionUpdated,
                this, &MainWindow::onSessionUpdated);
        connect(m_stateMachine, &ChargerStateMachine::errorOccurred,
                this, &MainWindow::onErrorOccurred);
        connect(m_stateMachine, &ChargerStateMachine::cpStatusChanged,
                this, &MainWindow::onCPStatusChanged);

        // Connect relay controller signals
        RelayController* relayCtrl = m_stateMachine->getRelayController();
        if (relayCtrl) {
            connect(relayCtrl, &RelayController::relayStateChanged,
                    this, &MainWindow::onRelayStateChanged);
        }

        // Connect digital input signals
        DigitalInputController* digitalInput = m_stateMachine->getDigitalInput();
        if (digitalInput) {
            connect(digitalInput, &DigitalInputController::inputStateChanged,
                    this, &MainWindow::onDigitalInputStateChanged);
        }

        // Connect power meter signals
        PowerMeterController* powerMeter = m_stateMachine->getPowerMeter();
        if (powerMeter) {
            connect(powerMeter, &PowerMeterController::dataUpdated,
                    this, &MainWindow::onPowerMeterDataUpdated);
            connect(powerMeter, &PowerMeterController::connectionChanged,
                    this, &MainWindow::onPowerMeterConnectionChanged);
        }

        appendLog("State machine connected");

        // Connect state machine to user widget
        if (m_userWidget) {
            m_userWidget->setStateMachine(m_stateMachine);
        }
    }
}

void MainWindow::setVirtualCanStatus(bool can0Virtual, bool can1Virtual,
                                      const QString& can0Name, const QString& can1Name) {
    m_can0Virtual = can0Virtual;
    m_can1Virtual = can1Virtual;
    m_can0Name = can0Name;
    m_can1Name = can1Name;

    // Update CAN status labels
    QString can0Style = can0Virtual ?
        "QLabel { color: orange; font-weight: bold; }" :
        "QLabel { color: green; font-weight: bold; }";
    QString can1Style = can1Virtual ?
        "QLabel { color: orange; font-weight: bold; }" :
        "QLabel { color: green; font-weight: bold; }";

    m_lblCan0Status->setText(QString("CAN0: %1%2")
        .arg(can0Name)
        .arg(can0Virtual ? " (VIRTUAL)" : ""));
    m_lblCan0Status->setStyleSheet(can0Style);

    m_lblCan1Status->setText(QString("CAN1: %1%2")
        .arg(can1Name)
        .arg(can1Virtual ? " (VIRTUAL)" : ""));
    m_lblCan1Status->setStyleSheet(can1Style);

    if (can0Virtual || can1Virtual) {
        m_lblVirtualModeWarning->setText("!! VIRTUAL CAN MODE - NO HARDWARE !!");
        appendLog("WARNING: Running in Virtual CAN mode");
    } else {
        m_lblVirtualModeWarning->setText("");
        appendLog("Hardware CAN interfaces connected");
    }
}

void MainWindow::onStartButtonClicked() {
    if (m_stateMachine) {
        appendLog("Start charging requested");
        m_stateMachine->requestStartCharging();
        m_btnStart->setEnabled(false);
        m_btnStop->setEnabled(true);
    }
}

void MainWindow::onStopButtonClicked() {
    if (m_stateMachine) {
        appendLog("Stop charging requested");
        m_stateMachine->requestStopCharging();
    }
}

void MainWindow::onEmergencyStopClicked() {
    QMessageBox::StandardButton reply = QMessageBox::warning(
        this, "Emergency Stop",
        "Are you sure you want to perform an EMERGENCY STOP?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes && m_stateMachine) {
        appendLog("!!! EMERGENCY STOP ACTIVATED !!!");
        m_stateMachine->requestEmergencyStop();
    }
}

void MainWindow::onUpdateTimer() {
    updateStatusDisplay();
}

void MainWindow::updateStatusDisplay() {
    if (!m_stateMachine) return;

    ChargingSession session = m_stateMachine->getSession();
    ChargerState state = m_stateMachine->getState();

    // Update state
    m_lblStateValue->setText(stateToString(state));

    // Update state color
    QString stateColor = "#2196F3";  // Blue default
    if (state == ChargerState::Charging) {
        stateColor = "#4CAF50";  // Green
    } else if (state == ChargerState::Error) {
        stateColor = "#f44336";  // Red
    } else if (state == ChargerState::WaitingForVehicle) {
        stateColor = "#FF9800";  // Orange
    } else if (state == ChargerState::ManualMode) {
        stateColor = "#9C27B0";  // Purple for manual mode
    }
    m_lblStateValue->setStyleSheet(QString("QLabel { font-size: 16px; font-weight: bold; color: %1; }").arg(stateColor));

    // Update button states
    bool canStart = (state == ChargerState::Idle);
    bool canStop = (state == ChargerState::Charging || state == ChargerState::PreCharge);
    bool inManualMode = (state == ChargerState::ManualMode);

    m_btnStart->setEnabled(canStart && !inManualMode);
    m_btnStop->setEnabled(canStop);

    // Update manual mode display
    updateManualModeDisplay();

    // Update power values
    m_lblVoltageValue->setText(QString("%1 V").arg(session.presentVoltage, 0, 'f', 1));
    m_lblCurrentValue->setText(QString("%1 A").arg(session.presentCurrent, 0, 'f', 1));
    m_lblPowerValue->setText(QString("%1 kW").arg(session.presentPower, 0, 'f', 2));
    m_lblEnergyValue->setText(QString("%1 kWh").arg(session.energyDelivered, 0, 'f', 2));

    // Update EV parameters
    m_lblEvVoltageValue->setText(QString("%1 V").arg(session.evMaxVoltage, 0, 'f', 1));
    m_lblEvCurrentValue->setText(QString("%1 A").arg(session.evMaxCurrent, 0, 'f', 1));

    // Update SOC
    int soc = static_cast<int>(session.soc);
    m_lblSOC->setText(QString("%1 %").arg(soc));
    m_progressSOC->setValue(soc);

    // Update charging time
    if (session.startTime.isValid() && state == ChargerState::Charging) {
        qint64 secs = session.startTime.secsTo(QDateTime::currentDateTime());
        int hours = secs / 3600;
        int mins = (secs % 3600) / 60;
        int s = secs % 60;
        m_lblTimeValue->setText(QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(mins, 2, 10, QChar('0'))
            .arg(s, 2, 10, QChar('0')));
    }
}

void MainWindow::onStateChanged(ChargerState newState, ChargerState oldState) {
    Q_UNUSED(oldState);
    appendLog(QString("State: %1").arg(stateToString(newState)));
    updateStatusDisplay();
}

void MainWindow::onChargingStarted() {
    appendLog(">>> Charging Started <<<");
    m_lblProtocolValue->setText("CCS");  // TODO: Get actual protocol
}

void MainWindow::onChargingStopped(ChargerError reason) {
    appendLog(QString(">>> Charging Stopped (%1) <<<").arg(errorToString(reason)));
    m_btnStart->setEnabled(true);
    m_btnStop->setEnabled(false);
}

void MainWindow::onSessionUpdated(const ChargingSession& session) {
    Q_UNUSED(session);
    // Display is updated by timer
}

void MainWindow::onErrorOccurred(ChargerError error, const QString& description) {
    appendLog(QString("ERROR: %1 - %2").arg(errorToString(error)).arg(description));

    QMessageBox::critical(this, "Charger Error",
        QString("Error: %1\n%2").arg(errorToString(error)).arg(description));
}

void MainWindow::appendLog(const QString& message) {
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_logView->append(QString("[%1] %2").arg(timestamp).arg(message));
}

QString MainWindow::stateToString(ChargerState state) {
    switch (state) {
        case ChargerState::Idle: return "Idle";
        case ChargerState::WaitingForVehicle: return "Waiting for Vehicle";
        case ChargerState::Initializing: return "Initializing";
        case ChargerState::CableCheck: return "Cable Check";
        case ChargerState::PreCharge: return "Pre-Charge";
        case ChargerState::Charging: return "Charging";
        case ChargerState::StoppingCharge: return "Stopping";
        case ChargerState::WeldingDetection: return "Welding Detection";
        case ChargerState::SessionStop: return "Session Stop";
        case ChargerState::Error: return "ERROR";
        case ChargerState::ManualMode: return "MANUAL MODE";
        default: return "Unknown";
    }
}

QString MainWindow::errorToString(ChargerError error) {
    switch (error) {
        case ChargerError::None: return "None";
        case ChargerError::CommunicationError: return "Communication Error";
        case ChargerError::CommunicationLost: return "Communication Lost";
        case ChargerError::PowerModuleFault: return "Power Module Fault";
        case ChargerError::IsolationFault: return "Isolation Fault";
        case ChargerError::OverVoltage: return "Over Voltage";
        case ChargerError::UnderVoltage: return "Under Voltage";
        case ChargerError::OverCurrent: return "Over Current";
        case ChargerError::OverTemperature: return "Over Temperature";
        case ChargerError::EmergencyStop: return "Emergency Stop";
        case ChargerError::VehicleError: return "Vehicle Error";
        case ChargerError::EVDisconnected: return "EV Disconnected";
        case ChargerError::CableCheckTimeout: return "Cable Check Timeout";
        case ChargerError::PrechargeTimeout: return "Precharge Timeout";
        case ChargerError::ContactorWelding: return "Contactor Welding";
        default: return "Unknown Error";
    }
}

QString MainWindow::cpStatusToString(SECC::CPStatus status) {
    switch (status) {
        case SECC::CPStatus::State_A_12V: return "A (12V) - Not Connected";
        case SECC::CPStatus::State_B_9V:  return "B (9V) - Connected";
        case SECC::CPStatus::State_C_6V:  return "C (6V) - Charging";
        case SECC::CPStatus::Unknown_F:   return "F - Error";
        default: return "Unknown";
    }
}

void MainWindow::updateManualModeDisplay() {
    if (!m_stateMachine) return;

    bool inManualMode = m_stateMachine->isManualMode();
    ChargingSession session = m_stateMachine->getSession();

    // Update actual output display in manual mode
    if (inManualMode) {
        m_lblManualActualVoltage->setText(QString("%1 V").arg(session.presentVoltage, 0, 'f', 1));
        m_lblManualActualCurrent->setText(QString("%1 A").arg(session.presentCurrent, 0, 'f', 1));
    }

    // Update manual output button state
    if (inManualMode && m_stateMachine->isManualOutputOn()) {
        m_btnManualOutput->setText("OUTPUT ON");
        m_btnManualOutput->setChecked(true);
    } else {
        m_btnManualOutput->setText("OUTPUT OFF");
        m_btnManualOutput->setChecked(false);
    }
}

void MainWindow::onManualModeToggled(bool enabled) {
    if (!m_stateMachine) return;

    if (enabled) {
        m_stateMachine->enterManualMode();
        m_spinManualVoltage->setEnabled(true);
        m_spinManualCurrent->setEnabled(true);
        m_btnManualOutput->setEnabled(true);
        appendLog("Manual mode enabled");
    } else {
        m_stateMachine->exitManualMode();
        m_spinManualVoltage->setEnabled(false);
        m_spinManualCurrent->setEnabled(false);
        m_btnManualOutput->setEnabled(false);
        m_btnManualOutput->setChecked(false);
        m_lblManualActualVoltage->setText("0.0 V");
        m_lblManualActualCurrent->setText("0.0 A");
        appendLog("Manual mode disabled");
    }
}

void MainWindow::onManualVoltageChanged(double voltage) {
    if (m_stateMachine && m_stateMachine->isManualMode()) {
        m_stateMachine->setManualVoltage(static_cast<float>(voltage));
    }
}

void MainWindow::onManualCurrentChanged(double current) {
    if (m_stateMachine && m_stateMachine->isManualMode()) {
        m_stateMachine->setManualCurrent(static_cast<float>(current));
    }
}

void MainWindow::onManualOutputToggled(bool on) {
    if (!m_stateMachine || !m_stateMachine->isManualMode()) {
        m_btnManualOutput->setChecked(false);
        return;
    }

    // First apply voltage and current settings
    if (on) {
        m_stateMachine->setManualVoltage(static_cast<float>(m_spinManualVoltage->value()));
        m_stateMachine->setManualCurrent(static_cast<float>(m_spinManualCurrent->value()));
    }

    m_stateMachine->setManualOutputOn(on);

    if (on) {
        m_btnManualOutput->setText("OUTPUT ON");
        m_btnManualOutput->setStyleSheet(
            "QPushButton { background-color: #4CAF50; color: white; font-size: 14px; font-weight: bold; border-radius: 8px; }"
            "QPushButton:checked { background-color: #4CAF50; }");
        appendLog(QString("Manual output ON: %1V, %2A")
                  .arg(m_spinManualVoltage->value(), 0, 'f', 1)
                  .arg(m_spinManualCurrent->value(), 0, 'f', 1));
    } else {
        m_btnManualOutput->setText("OUTPUT OFF");
        m_btnManualOutput->setStyleSheet(
            "QPushButton { background-color: #757575; color: white; font-size: 14px; font-weight: bold; border-radius: 8px; }"
            "QPushButton:checked { background-color: #4CAF50; }");
        appendLog("Manual output OFF");
    }
}

void MainWindow::onCPStatusChanged(SECC::CPStatus status) {
    QString statusStr = cpStatusToString(status);
    m_lblCPStatusValue->setText(statusStr);

    // Update color based on status
    QString color;
    switch (status) {
        case SECC::CPStatus::State_A_12V:
            color = "#9E9E9E";  // Gray - not connected
            break;
        case SECC::CPStatus::State_B_9V:
            color = "#FF9800";  // Orange - connected
            break;
        case SECC::CPStatus::State_C_6V:
            color = "#4CAF50";  // Green - charging
            break;
        case SECC::CPStatus::Unknown_F:
            color = "#f44336";  // Red - error
            break;
        default:
            color = "#9E9E9E";
            break;
    }
    m_lblCPStatusValue->setStyleSheet(QString("QLabel { font-weight: bold; color: %1; }").arg(color));

    appendLog(QString("CP Status: %1").arg(statusStr));
}

void MainWindow::onRelayButtonClicked(int relayIndex) {
    if (!m_stateMachine) return;

    RelayController* relayCtrl = m_stateMachine->getRelayController();
    if (!relayCtrl) return;

    bool currentState = relayCtrl->getRelayState(relayIndex);
    bool newState = !currentState;

    // Try to set relay state
    if (relayCtrl->setRelayState(relayIndex, newState)) {
        appendLog(QString("Relay %1 (%2) -> %3")
                  .arg(relayIndex)
                  .arg(relayCtrl->getRelayName(relayIndex))
                  .arg(newState ? "ON" : "OFF"));
    } else {
        // Failed - likely auto-controlled relay
        appendLog(QString("Cannot control relay %1 - auto-controlled or error")
                  .arg(relayCtrl->getRelayName(relayIndex)));
        // Reset button state
        m_relayButtons[relayIndex]->setChecked(currentState);
    }
}

void MainWindow::onRelayStateChanged(int relayIndex, bool state) {
    if (relayIndex < 0 || relayIndex >= 11) return;

    // Update button appearance
    m_relayButtons[relayIndex]->setChecked(state);
    m_relayButtons[relayIndex]->setText(state ? "ON" : "OFF");

    // Special color for output relay when auto-controlled
    if (relayIndex == static_cast<int>(RelayIndex::OUTPUT_RELAY)) {
        if (state) {
            m_relayButtons[relayIndex]->setStyleSheet(
                "QPushButton { background-color: #FF5722; color: white; font-size: 11px; font-weight: bold; border-radius: 4px; }"
                "QPushButton:checked { background-color: #FF5722; }");
        } else {
            m_relayButtons[relayIndex]->setStyleSheet(
                "QPushButton { background-color: #757575; color: white; font-size: 11px; font-weight: bold; border-radius: 4px; }"
                "QPushButton:checked { background-color: #4CAF50; }");
        }
    }
}

void MainWindow::updateRelayDisplay() {
    if (!m_stateMachine) return;

    RelayController* relayCtrl = m_stateMachine->getRelayController();
    if (!relayCtrl) return;

    for (int i = 0; i < 11; i++) {
        bool state = relayCtrl->getRelayState(i);
        m_relayButtons[i]->setChecked(state);
        m_relayButtons[i]->setText(state ? "ON" : "OFF");
    }
}

void MainWindow::onPowerMeterDataUpdated(const PowerMeterData& data) {
    m_lblMeterVoltage->setText(QString("%1 V").arg(data.voltage1, 0, 'f', 1));
    m_lblMeterCurrent->setText(QString("%1 A").arg(data.current1, 0, 'f', 2));
    m_lblMeterPower->setText(QString("%1 W").arg(data.power1, 0, 'f', 1));
    m_lblMeterEnergy->setText(QString("%1 kWh").arg(data.totalEnergyFwd, 0, 'f', 2));
}

void MainWindow::onPowerMeterConnectionChanged(bool connected) {
    if (connected) {
        m_lblMeterStatus->setText("Connected");
        m_lblMeterStatus->setStyleSheet("QLabel { font-weight: bold; color: #4CAF50; }");
        appendLog("Power meter connected");
    } else {
        m_lblMeterStatus->setText("Disconnected");
        m_lblMeterStatus->setStyleSheet("QLabel { font-weight: bold; color: #f44336; }");
        m_lblMeterVoltage->setText("--- V");
        m_lblMeterCurrent->setText("--- A");
        m_lblMeterPower->setText("--- W");
        m_lblMeterEnergy->setText("--- kWh");
        appendLog("Power meter disconnected");
    }
}

void MainWindow::onDigitalInputStateChanged(int inputIndex, bool active) {
    if (inputIndex < 0 || inputIndex >= 7) return;

    QString color;
    if (inputIndex == static_cast<int>(DigitalInputIndex::EMERGENCY)) {
        // Emergency input: red when active
        color = active ? "#f44336" : "#757575";
    } else if (inputIndex == static_cast<int>(DigitalInputIndex::RY_MC_STATE) ||
               inputIndex == static_cast<int>(DigitalInputIndex::RY_OUT_STATE)) {
        // Relay feedback: yellow when active
        color = active ? "#FFC107" : "#757575";
    } else {
        // Normal inputs: green when active
        color = active ? "#4CAF50" : "#757575";
    }

    m_inputIndicators[inputIndex]->setStyleSheet(
        QString("QLabel { background-color: %1; border-radius: 6px; }").arg(color));

    QString inputName = m_inputLabels[inputIndex]->text();
    appendLog(QString("Input %1 -> %2").arg(inputName).arg(active ? "ACTIVE" : "INACTIVE"));
}

} // namespace Charger
