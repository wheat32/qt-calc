#include <QtTest/QtTest>

#include <QDir>

#include "appConfig.h"
#include "appMode.h"
#include "engine/memoryStore.h"
#include "historyStore.h"

// The memory, the history and the settings: everything that is kept.
class TstStores : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(AppConfig::configDir() + QStringLiteral("/app.json"));
        QFile::remove(HistoryStore::filePath());
        AppConfig::instance().load();
    }

    void cleanupTestCase()
    {
        QFile::remove(AppConfig::configDir() + QStringLiteral("/app.json"));
        QFile::remove(HistoryStore::filePath());
        QStandardPaths::setTestModeEnabled(false);
    }

    void memory_storesNewestFirst()
    {
        MemoryStore<qint64> memory;
        int changes = 0;
        memory.onChanged = [&changes]() { ++changes; };
        QCOMPARE(memory.at(0), 0);
        memory.replace(0, 5); // M+ with nothing stored
        memory.store(7);
        QCOMPARE(memory.items(), (QList<qint64>{7, 5}));
        memory.replace(1, 6);
        memory.remove(0);
        QCOMPARE(memory.items(), QList<qint64>{6});
        memory.clear();
        QVERIFY(memory.isEmpty());
        QCOMPARE(changes, 5);
    }

    void history_isKeptOnDisk()
    {
        HistoryStore& history = HistoryStore::instance();
        history.clear();
        history.add(QStringLiteral("1 \u00F7 3 ="), *Math::divide(Number(1), Number(3)));
        history.add(QStringLiteral("5 + 3 ="), Number(8));
        history.load();
        QCOMPARE(history.entries().size(), 2);
        QCOMPARE(history.entries().constFirst().expression, QStringLiteral("5 + 3 ="));
        // With every digit, not just the ones shown.
        QVERIFY(history.entries().constLast().result == *Math::divide(Number(1), Number(3)));
        history.remove(0);
        history.load();
        QCOMPARE(history.entries().size(), 1);
    }

    void history_notPersistent_deletesTheFile()
    {
        HistoryStore& history = HistoryStore::instance();
        history.add(QStringLiteral("1 ="), Number(1));
        QVERIFY(QFile::exists(HistoryStore::filePath()));
        history.setPersistent(false);
        QVERIFY(QFile::exists(HistoryStore::filePath()) == false);
        QVERIFY(history.entries().isEmpty() == false);
        history.add(QStringLiteral("2 ="), Number(2));
        QVERIFY(QFile::exists(HistoryStore::filePath()) == false);
        history.setPersistent(true);
        QVERIFY(QFile::exists(HistoryStore::filePath()));
        history.clear();
    }

    void history_equations_areKeptBesideTheCalculations()
    {
        HistoryStore& history = HistoryStore::instance();
        history.clear();
        history.clearEquations();
        history.add(QStringLiteral("5 + 3 ="), Number(8));
        const HistoryStore::Equation line{QStringLiteral("y = ax + b"),
                                          {{QStringLiteral("a"), 0.1}, {QStringLiteral("b"), -2.0}}};
        const HistoryStore::Equation circle{QStringLiteral("x^2 + y^2 < 9"), {}};
        history.addEquation(line);
        history.addEquation(circle);
        history.load();
        QCOMPARE(history.entries().size(), 1);
        QCOMPARE(history.equations(), QList({circle, line}));

        // The same equation again moves to the front, with its new values.
        HistoryStore::Equation steeper = line;
        steeper.parameters[QStringLiteral("a")] = 3.0;
        history.addEquation(steeper);
        history.load();
        QCOMPARE(history.equations(), QList({steeper, circle}));

        history.removeEquation(0);
        QCOMPARE(history.equations(), QList({circle}));
        history.clear();
        QCOMPARE(history.equations().size(), 1);
        history.clearEquations();
        history.load();
        QVERIFY(history.equations().isEmpty());
    }

    void history_isLimited()
    {
        HistoryStore& history = HistoryStore::instance();
        history.setPersistent(false);
        for (int i = 0; i < HistoryStore::MAX_ENTRIES + 10; ++i)
        {
            history.add(QStringLiteral("x ="), Number(i));
        }
        QCOMPARE(history.entries().size(), HistoryStore::MAX_ENTRIES);
        history.clear();
        history.setPersistent(true);
    }

    void config_defaults()
    {
        const AppConfig& config = AppConfig::instance();
        QCOMPARE(config.theme(), AppConfig::Theme::System);
        QCOMPARE(config.angleUnit(), AngleUnit::Degrees);
        QCOMPARE(config.graphAngleUnit(), AngleUnit::Radians);
        QVERIFY(config.graphNumbersOnTop() == false);
        QVERIFY(config.graphKeyPoints());
        QCOMPARE(config.decimals(), AppConfig::DECIMALS_AUTO);
        QVERIFY(config.keepHistory());
        QVERIFY(config.checkForUpdates());
        QVERIFY(config.showPinButton());
        QVERIFY(config.showConstantKeys() == false);
        QVERIFY(config.constantKey(0).value.has_value() == false);
    }

    void config_readsBackWhatItSaved()
    {
        AppConfig& config = AppConfig::instance();
        config.setTheme(AppConfig::Theme::Light);
        config.setLanguage(QStringLiteral("pt_BR"));
        config.setAngleUnit(AngleUnit::Gradians);
        config.setGraphNumbersOnTop(true);
        config.setGraphKeyPoints(false);
        config.setDecimals(2);
        config.setResultInTitle(true);
        config.setShowPinButton(false);
        config.setConstantKey(1, {QStringLiteral("VAT"), Number::fromString(QStringLiteral("1.19"))});
        config.setConverterUnits(QStringLiteral("converter-length"), {QStringLiteral("mile"), QStringLiteral("foot")});
        config.setMode(QStringLiteral("programmer"));
        config.load();
        QCOMPARE(config.theme(), AppConfig::Theme::Light);
        QCOMPARE(config.language(), QStringLiteral("pt_BR"));
        QCOMPARE(config.angleUnit(), AngleUnit::Gradians);
        QVERIFY(config.graphNumbersOnTop());
        QVERIFY(config.graphKeyPoints() == false);
        QCOMPARE(config.decimals(), 2);
        QVERIFY(config.resultInTitle());
        QVERIFY(config.showPinButton() == false);
        QCOMPARE(config.constantKey(1).name, QStringLiteral("VAT"));
        QVERIFY(*config.constantKey(1).value == *Number::fromString(QStringLiteral("1.19")));
        QCOMPARE(config.converterUnits(QStringLiteral("converter-length")).to, QStringLiteral("foot"));
        QCOMPARE(config.mode(), QStringLiteral("programmer"));
        config.setDecimals(99);
        QCOMPARE(config.decimals(), AppConfig::DECIMALS_AUTO);
    }

    void appMode_idsRoundTrip()
    {
        for (const AppMode& mode : AppMode::all())
        {
            QVERIFY(AppMode::fromId(mode.id()) == mode);
        }
        QVERIFY(AppMode::fromId(QStringLiteral("nonsense")) == AppMode());
    }
};

QTEST_MAIN(TstStores)
#include "tst_stores.moc"
