#pragma once

#include "calcPage.h"

class QComboBox;
class QScrollArea;
class QVBoxLayout;
class ToggleSwitch;

// The settings, and what there is to know about the app.
class SettingsPage : public CalcPage
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget* parent = nullptr);

    // How far it is scrolled down.
    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

private:
    // Starts a new card under a heading; the rows go into its layout.
    [[nodiscard]] QVBoxLayout* addCard(QVBoxLayout* page, const QString& heading);
    void addRow(QVBoxLayout* card, const QString& name, const QString& description, QWidget* control);
    ToggleSwitch* addToggle(QVBoxLayout* card, const QString& name, const QString& description, bool on);
    void addAbout(QVBoxLayout* page);

    QComboBox* m_language;
    QComboBox* m_theme;
    QComboBox* m_decimals;
    QScrollArea* m_scroll;
};
