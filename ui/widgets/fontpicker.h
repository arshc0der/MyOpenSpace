#pragma once
#include <QComboBox>
#include <QElapsedTimer>

// Font drop-down with a search box, live filtering, keyboard navigation and a slim themed scroll bar.
// Drop-in replacement for QFontComboBox: setCurrentFont() selects without notifying, fontPicked() fires on a user choice.
class FontPicker : public QComboBox
{
    Q_OBJECT
public:
    explicit FontPicker(QWidget *parent = nullptr);
    void setCurrentFont(const QFont &font);
    QString currentFamily() const { return currentText(); }

signals:
    void fontPicked(const QString &family);

protected:
    void showPopup() override;
    void hidePopup() override;

private:
    class Popup;
    void pick(const QString &family);

    Popup *m_popup = nullptr;
    QElapsedTimer m_closedAt;
};
