#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QTimer>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTextEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QScrollArea>
#include <QKeyEvent>
#include <array>
#include "charger/ChargerStateMachine.h"
#include "gpio/RelayController.h"
#include "gpio/DigitalInputController.h"
#include "meter/PowerMeterController.h"
#include "UserWidget.h"

namespace Charger {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    void setStateMachine(ChargerStateMachine* stateMachine);
    void setVirtualCanStatus(bool can0Virtual, bool can1Virtual,
                             const QString& can0Name, const QString& can1Name);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onStartButtonClicked();
    void onStopButtonClicked();
    void onEmergencyStopClicked();
    void onUpdateTimer();

    void onStateChanged(ChargerState newState, ChargerState oldState);
    void onChargingStarted();
    void onChargingStopped(ChargerError reason);
    void onSessionUpdated(const ChargingSession& session);
    void onErrorOccurred(ChargerError error, const QString& description);

    // Manual mode slots
    void onManualModeToggled(bool enabled);
    void onManualVoltageChanged(double voltage);
    void onManualCurrentChanged(double current);
    void onManualOutputToggled(bool on);
    void onCPStatusChanged(SECC::CPStatus status);

    // Relay control slots
    void onRelayButtonClicked(int relayIndex);
    void onRelayStateChanged(int relayIndex, bool state);

    // Power meter slots
    void onPowerMeterDataUpdated(const PowerMeterData& data);
    void onPowerMeterConnectionChanged(bool connected);

    // Digital input slots
    void onDigitalInputStateChanged(int inputIndex, bool active);

    // Mode switching slots
    void onAdminModeRequested();
    void onExitAdminMode();

private:
    void setupUi();
    void setupUserMode();
    void setupAdminMode();
    void showUserMode();
    void showAdminMode();
    void setupRelayPanel(QVBoxLayout* mainLayout);
    void setupDigitalInputPanel(QVBoxLayout* mainLayout);
    void setupPowerMeterPanel(QVBoxLayout* mainLayout);
    void updateStatusDisplay();
    void updateManualModeDisplay();
    void updateRelayDisplay();
    void appendLog(const QString& message);
    QString stateToString(ChargerState state);
    QString errorToString(ChargerError error);
    QString cpStatusToString(SECC::CPStatus status);

    ChargerStateMachine* m_stateMachine = nullptr;
    QTimer* m_updateTimer = nullptr;

    // Status display
    QLabel* m_lblState;
    QLabel* m_lblStateValue;
    QLabel* m_lblProtocol;
    QLabel* m_lblProtocolValue;

    // CP Status display
    QLabel* m_lblCPStatus;
    QLabel* m_lblCPStatusValue;

    // CAN status
    QLabel* m_lblCan0Status;
    QLabel* m_lblCan1Status;
    QLabel* m_lblVirtualModeWarning;

    // Power display
    QLabel* m_lblVoltage;
    QLabel* m_lblVoltageValue;
    QLabel* m_lblCurrent;
    QLabel* m_lblCurrentValue;
    QLabel* m_lblPower;
    QLabel* m_lblPowerValue;

    // Session display
    QLabel* m_lblEnergy;
    QLabel* m_lblEnergyValue;
    QLabel* m_lblSOC;
    QProgressBar* m_progressSOC;
    QLabel* m_lblTime;
    QLabel* m_lblTimeValue;

    // EV parameters
    QLabel* m_lblEvVoltage;
    QLabel* m_lblEvVoltageValue;
    QLabel* m_lblEvCurrent;
    QLabel* m_lblEvCurrentValue;

    // Control buttons
    QPushButton* m_btnStart;
    QPushButton* m_btnStop;
    QPushButton* m_btnEmergencyStop;

    // Log display
    QTextEdit* m_logView;

    // Manual control panel
    QGroupBox* m_manualGroup;
    QCheckBox* m_chkManualMode;
    QDoubleSpinBox* m_spinManualVoltage;
    QDoubleSpinBox* m_spinManualCurrent;
    QPushButton* m_btnManualOutput;
    QLabel* m_lblManualActualVoltage;
    QLabel* m_lblManualActualCurrent;
    bool m_manualOutputOn = false;

    // Relay control panel
    QGroupBox* m_relayGroup;
    std::array<QPushButton*, 11> m_relayButtons;
    std::array<QLabel*, 11> m_relayLabels;

    // Power meter display
    QGroupBox* m_meterGroup;
    QLabel* m_lblMeterStatus;
    QLabel* m_lblMeterVoltage;
    QLabel* m_lblMeterCurrent;
    QLabel* m_lblMeterPower;
    QLabel* m_lblMeterEnergy;

    // Digital input display
    QGroupBox* m_inputGroup;
    std::array<QLabel*, 7> m_inputIndicators;
    std::array<QLabel*, 7> m_inputLabels;

    // Virtual CAN status
    bool m_can0Virtual = false;
    bool m_can1Virtual = false;
    QString m_can0Name;
    QString m_can1Name;

    // Mode switching
    QStackedWidget* m_modeStack = nullptr;
    UserWidget* m_userWidget = nullptr;
    QWidget* m_adminWidget = nullptr;
    QPushButton* m_btnExitAdmin = nullptr;
    bool m_isAdminMode = false;
};

} // namespace Charger

#endif // MAINWINDOW_H
