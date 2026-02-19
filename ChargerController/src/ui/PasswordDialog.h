#ifndef PASSWORDDIALOG_H
#define PASSWORDDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QLineEdit>

namespace Charger {

class PasswordDialog : public QDialog {
    Q_OBJECT

public:
    explicit PasswordDialog(QWidget* parent = nullptr);
    ~PasswordDialog() = default;

    bool isPasswordCorrect() const { return m_passwordCorrect; }

private slots:
    void onNumberClicked(int number);
    void onClearClicked();
    void onBackspaceClicked();
    void onEnterClicked();
    void onCancelClicked();

private:
    void setupUi();
    void checkPassword();
    void updateDisplay();

    QLineEdit* m_displayInput = nullptr;
    QString m_enteredPassword;
    bool m_passwordCorrect = false;

    static const QString CORRECT_PASSWORD;
};

} // namespace Charger

#endif // PASSWORDDIALOG_H
