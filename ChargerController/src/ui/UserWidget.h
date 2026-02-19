#ifndef USERWIDGET_H
#define USERWIDGET_H

#include <QWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QPropertyAnimation>
#include "charger/ChargerStateMachine.h"

namespace Charger {

// User-facing screen types
enum class UserScreen {
    Main,       // 충전 대기 (START button)
    Charging,   // 충전 중
    Complete,   // 충전 완료
    Error       // 오류 발생
};

class UserWidget : public QWidget {
    Q_OBJECT

public:
    explicit UserWidget(QWidget* parent = nullptr);
    ~UserWidget();

    void setStateMachine(ChargerStateMachine* stateMachine);

signals:
    void adminModeRequested();  // When admin button pressed

private slots:
    void onStopButtonClicked();
    void onCompleteOkClicked();
    void onErrorResetClicked();
    void onAdminButtonClicked();
    void onUpdateTimer();

    // State machine slots
    void onStateChanged(ChargerState newState, ChargerState oldState);
    void onSessionUpdated(const ChargingSession& session);
    void onErrorOccurred(ChargerError error, const QString& description);

private:
    void setupUi();
    QWidget* createMainScreen();
    QWidget* createChargingScreen();
    QWidget* createCompleteScreen();
    QWidget* createErrorScreen();

    void showScreen(UserScreen screen);
    void updateChargingDisplay();
    QString formatTime(int seconds);
    QString formatPower(float kw);
    QString formatEnergy(float kwh);

    ChargerStateMachine* m_stateMachine = nullptr;
    QTimer* m_updateTimer = nullptr;

    // Stacked widget for screens
    QStackedWidget* m_stackedWidget = nullptr;

    // Screen widgets
    QWidget* m_mainScreen = nullptr;
    QWidget* m_chargingScreen = nullptr;
    QWidget* m_completeScreen = nullptr;
    QWidget* m_errorScreen = nullptr;

    // Main screen elements
    QPushButton* m_btnAdmin = nullptr;

    // Charging screen elements
    QLabel* m_lblChargingProgress = nullptr;
    QLabel* m_lblCurrentRate = nullptr;
    QLabel* m_lblCurrentRateValue = nullptr;
    QLabel* m_lblTimeRemaining = nullptr;
    QLabel* m_lblTimeRemainingValue = nullptr;
    QLabel* m_lblEnergyDelivered = nullptr;
    QLabel* m_lblEnergyDeliveredValue = nullptr;
    QPushButton* m_btnStop = nullptr;

    // Complete screen elements
    QLabel* m_lblCompleteEnergy = nullptr;
    QLabel* m_lblCompleteTime = nullptr;
    QPushButton* m_btnCompleteOk = nullptr;

    // Error screen elements
    QLabel* m_lblErrorMessage = nullptr;
    QPushButton* m_btnErrorReset = nullptr;

    // Charging session data
    float m_currentRate = 0.0f;
    int m_elapsedSeconds = 0;
    float m_energyDelivered = 0.0f;
    int m_soc = 0;
    QString m_lastError;

    // Animation
    QPropertyAnimation* m_pulseAnimation = nullptr;
};

} // namespace Charger

#endif // USERWIDGET_H
