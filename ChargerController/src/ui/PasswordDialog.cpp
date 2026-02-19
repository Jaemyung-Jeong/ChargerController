#include "PasswordDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QTimer>

namespace Charger {

const QString PasswordDialog::CORRECT_PASSWORD = "13579";

PasswordDialog::PasswordDialog(QWidget* parent)
    : QDialog(parent) {

    setupUi();
    setModal(true);
}

void PasswordDialog::setupUi() {
    setWindowTitle("Admin Mode");
    setFixedSize(350, 450);
    setStyleSheet(
        "QDialog { background-color: #1a1a2e; }"
        "QLabel { color: white; }"
        "QPushButton { "
        "  background-color: #2d2d44; "
        "  color: white; "
        "  border: 1px solid #444; "
        "  border-radius: 8px; "
        "  font-size: 20px; "
        "  font-weight: bold; "
        "}"
        "QPushButton:hover { background-color: #3d3d54; }"
        "QPushButton:pressed { background-color: #4d4d64; }");

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Title
    QLabel* lblTitle = new QLabel("Enter Password");
    lblTitle->setAlignment(Qt::AlignCenter);
    lblTitle->setStyleSheet("QLabel { font-size: 18px; font-weight: bold; color: #00d4ff; }");
    mainLayout->addWidget(lblTitle);

    // Password display (masked)
    m_displayInput = new QLineEdit();
    m_displayInput->setReadOnly(true);
    m_displayInput->setAlignment(Qt::AlignCenter);
    m_displayInput->setEchoMode(QLineEdit::Password);
    m_displayInput->setStyleSheet(
        "QLineEdit { "
        "  background-color: #0d0d1a; "
        "  color: #00d4ff; "
        "  border: 2px solid #00d4ff; "
        "  border-radius: 8px; "
        "  font-size: 32px; "
        "  padding: 10px; "
        "  letter-spacing: 10px; "
        "}");
    m_displayInput->setFixedHeight(60);
    mainLayout->addWidget(m_displayInput);

    // Keypad grid
    QGridLayout* keypadLayout = new QGridLayout();
    keypadLayout->setSpacing(10);

    // Number buttons 1-9
    for (int i = 1; i <= 9; i++) {
        QPushButton* btn = new QPushButton(QString::number(i));
        btn->setFixedSize(80, 60);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            onNumberClicked(i);
        });
        keypadLayout->addWidget(btn, (i - 1) / 3, (i - 1) % 3);
    }

    // Clear button
    QPushButton* btnClear = new QPushButton("C");
    btnClear->setFixedSize(80, 60);
    btnClear->setCursor(Qt::PointingHandCursor);
    btnClear->setStyleSheet(
        "QPushButton { background-color: #663333; }"
        "QPushButton:hover { background-color: #884444; }");
    connect(btnClear, &QPushButton::clicked, this, &PasswordDialog::onClearClicked);
    keypadLayout->addWidget(btnClear, 3, 0);

    // 0 button
    QPushButton* btn0 = new QPushButton("0");
    btn0->setFixedSize(80, 60);
    btn0->setCursor(Qt::PointingHandCursor);
    connect(btn0, &QPushButton::clicked, this, [this]() {
        onNumberClicked(0);
    });
    keypadLayout->addWidget(btn0, 3, 1);

    // Backspace button
    QPushButton* btnBack = new QPushButton("<");
    btnBack->setFixedSize(80, 60);
    btnBack->setCursor(Qt::PointingHandCursor);
    btnBack->setStyleSheet(
        "QPushButton { background-color: #444466; }"
        "QPushButton:hover { background-color: #555577; }");
    connect(btnBack, &QPushButton::clicked, this, &PasswordDialog::onBackspaceClicked);
    keypadLayout->addWidget(btnBack, 3, 2);

    mainLayout->addLayout(keypadLayout);

    // Bottom buttons
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(15);

    QPushButton* btnCancel = new QPushButton("Cancel");
    btnCancel->setFixedSize(130, 50);
    btnCancel->setCursor(Qt::PointingHandCursor);
    btnCancel->setStyleSheet(
        "QPushButton { background-color: #555; }"
        "QPushButton:hover { background-color: #666; }");
    connect(btnCancel, &QPushButton::clicked, this, &PasswordDialog::onCancelClicked);

    QPushButton* btnEnter = new QPushButton("Enter");
    btnEnter->setFixedSize(130, 50);
    btnEnter->setCursor(Qt::PointingHandCursor);
    btnEnter->setStyleSheet(
        "QPushButton { background-color: #006644; }"
        "QPushButton:hover { background-color: #008855; }");
    connect(btnEnter, &QPushButton::clicked, this, &PasswordDialog::onEnterClicked);

    bottomLayout->addWidget(btnCancel);
    bottomLayout->addWidget(btnEnter);
    mainLayout->addLayout(bottomLayout);
}

void PasswordDialog::onNumberClicked(int number) {
    if (m_enteredPassword.length() < 10) {  // Max 10 digits
        m_enteredPassword += QString::number(number);
        updateDisplay();
    }
}

void PasswordDialog::onClearClicked() {
    m_enteredPassword.clear();
    updateDisplay();
}

void PasswordDialog::onBackspaceClicked() {
    if (!m_enteredPassword.isEmpty()) {
        m_enteredPassword.chop(1);
        updateDisplay();
    }
}

void PasswordDialog::onEnterClicked() {
    checkPassword();
}

void PasswordDialog::onCancelClicked() {
    m_passwordCorrect = false;
    reject();
}

void PasswordDialog::checkPassword() {
    if (m_enteredPassword == CORRECT_PASSWORD) {
        m_passwordCorrect = true;
        accept();
    } else {
        m_passwordCorrect = false;
        m_enteredPassword.clear();
        updateDisplay();

        // Show error briefly
        m_displayInput->setStyleSheet(
            "QLineEdit { "
            "  background-color: #1a0d0d; "
            "  color: #ff4444; "
            "  border: 2px solid #ff4444; "
            "  border-radius: 8px; "
            "  font-size: 32px; "
            "  padding: 10px; "
            "}");
        m_displayInput->setText("Wrong");

        // Reset style after delay
        QTimer::singleShot(1000, this, [this]() {
            m_displayInput->setStyleSheet(
                "QLineEdit { "
                "  background-color: #0d0d1a; "
                "  color: #00d4ff; "
                "  border: 2px solid #00d4ff; "
                "  border-radius: 8px; "
                "  font-size: 32px; "
                "  padding: 10px; "
                "  letter-spacing: 10px; "
                "}");
            m_displayInput->clear();
        });
    }
}

void PasswordDialog::updateDisplay() {
    m_displayInput->setText(m_enteredPassword);
}

} // namespace Charger
