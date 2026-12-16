#pragma once
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <functional>

class QPushButton;

// A dialog with the MyOpenSpace look: a round icon badge, a title and subtitle, a content area and a row of buttons.
// Used by the features that need a small window of their own.
class ThemedDialog : public QDialog
{
public:
    ThemedDialog(QWidget *parent, const QString &title, const QString &subtitle = QString(), const QString &icon = QString());

    QVBoxLayout *content() const { return m_content; }
    QFormLayout *form();                                   // content as "label: field" rows
    QPushButton *addButton(const QString &text, const std::function<void()> &onClick, bool primary = false);
    void addOkCancel(const QString &okText);               // Cancel + a highlighted OK that accepts the dialog
    void addCloseButton(const QString &text);              // a single highlighted button that closes the dialog

private:
    QVBoxLayout *m_content;
    QFormLayout *m_form = nullptr;
    QHBoxLayout *m_buttons;
};

namespace FeatureDialog {
// The dialog shown by ribbon buttons whose feature is planned but not built yet.
void underDevelopment(QWidget *parent, const QString &feature, const QString &details = QString());
}
