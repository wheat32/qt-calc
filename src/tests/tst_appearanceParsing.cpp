#include <QtTest/QtTest>

#include "platform/appearanceParsing.h"

class TstAppearanceParsing : public QObject
{
    Q_OBJECT

private slots:
    void accentFromPortal_inAndOutOfRange()
    {
        QCOMPARE(AppearanceParsing::accentFromPortal(1.0, 0.0, 0.0)->name(), QStringLiteral("#ff0000"));
        // How a desktop says that no accent color is set.
        QVERIFY(AppearanceParsing::accentFromPortal(-1.0, -1.0, -1.0).has_value() == false);
        QVERIFY(AppearanceParsing::accentFromPortal(0.5, 1.5, 0.5).has_value() == false);
        QVERIFY(AppearanceParsing::accentFromPortal(qQNaN(), 0.0, 0.0).has_value() == false);
    }

    void darkFromPortal_everyValue()
    {
        QCOMPARE(AppearanceParsing::darkFromPortal(1), std::optional(true));
        QCOMPARE(AppearanceParsing::darkFromPortal(2), std::optional(false));
        QVERIFY(AppearanceParsing::darkFromPortal(0).has_value() == false);
    }

    void accentFromKdeGlobals_prefersTheChosenColor()
    {
        const QString scheme = QStringLiteral("[Colors:Selection]\nBackgroundNormal=61,174,233\n");
        const QString chosen = QStringLiteral("[General]\nAccentColor=233,100,58\nName=Breeze\n");
        QCOMPARE(AppearanceParsing::accentFromKdeGlobals(chosen + scheme)->name(), QStringLiteral("#e9643a"));
        QCOMPARE(AppearanceParsing::accentFromKdeGlobals(scheme)->name(), QStringLiteral("#3daee9"));
        // The same keys in other groups mean something else.
        QVERIFY(AppearanceParsing::accentFromKdeGlobals(
                    QStringLiteral("[Colors:View]\nBackgroundNormal=1,2,3\n[WM]\nAccentColor=1,2,3\n"))
                    .has_value() == false);
        QVERIFY(AppearanceParsing::accentFromKdeGlobals(QStringLiteral("[General]\nAccentColor=1,2\n")).has_value()
                == false);
    }

    void accentFromGsettings_knowsTheNames()
    {
        QCOMPARE(AppearanceParsing::accentFromGsettings(QStringLiteral("'teal'\n"))->name(),
                 QStringLiteral("#2190a4"));
        QVERIFY(AppearanceParsing::accentFromGsettings(QStringLiteral("No such key\n")).has_value() == false);
    }

    void textColorOn_contrasts()
    {
        QCOMPARE(AppearanceParsing::textColorOn(QColor(QStringLiteral("#3daee9"))), QColor(Qt::black));
        QCOMPARE(AppearanceParsing::textColorOn(QColor(QStringLiteral("#005fb8"))), QColor(Qt::white));
    }
};

QTEST_MAIN(TstAppearanceParsing)
#include "tst_appearanceParsing.moc"
