#include <QtTest/QtTest>

#include "localization.h"

class TstLocalization : public QObject
{
    Q_OBJECT

    // Not %n: "a week" is a fine plural form for one.
    static QStringList placeholders(const QString& text)
    {
        static const QRegularExpression PLACEHOLDER(QStringLiteral("%L?([1-9])"));
        QStringList found;
        for (const QRegularExpressionMatch& match : PLACEHOLDER.globalMatch(text))
        {
            found.append(match.captured(1));
        }
        found.sort();
        return found;
    }

private slots:
    void bestMatch_systemLanguage_findsVariant_data()
    {
        QTest::addColumn<QStringList>("wanted");
        QTest::addColumn<QString>("expected");

        const auto add = [](const char* wanted, const char* expected)
        {
            QTest::newRow(wanted) << QString::fromLatin1(wanted).split(QLatin1Char(' ')) << QString::fromLatin1(expected);
        };
        add("en-US", "en");
        add("en-CA", "en_GB");
        add("en-GB", "en_GB");
        add("en-AU", "en_GB");
        add("de-DE", "de");
        add("de-AT", "de");
        add("de-CH", "de_CH");
        add("fr-BE", "fr");
        add("fr-CA", "fr_CA");
        add("es-ES", "es");
        add("es-MX", "es_419");
        add("es-AR", "es_419");
        add("pt-BR", "pt_BR");
        add("pt-PT", "pt_PT");
        add("pt-AO", "pt_PT");
        add("no-NO", "nb");
        add("nn-NO", "nn");
        add("tl-PH", "fil");
        add("zh-CN", "zh_CN");
        add("zh-SG", "zh_CN");
        add("zh-TW", "zh_TW");
        add("zh-HK", "zh_HK");
        add("zh-MO", "zh_HK");
        add("sr-RS", "sr");
        add("sr-Latn-RS", "sr_Latn");
        add("ar-MA", "ar");
        // The next language, when the app does not have the first.
        add("gsw-CH fr-CH en-US", "fr");
        // The system's list also has less exact forms of the same language.
        add("es-Latn-AR es-AR es-Latn es", "es_419");
        // Not a language Qt knows, or none at all.
        add("xx-XX", "en");
        add("C", "en");
        // Punjabi in Arabic letters is not what the translation is written in.
        add("pa-PK", "en");
    }

    void bestMatch_systemLanguage_findsVariant()
    {
        QFETCH(QStringList, wanted);
        QFETCH(QString, expected);
        QCOMPARE(Localization::bestMatch(wanted, Localization::knownCodes()), expected);
    }

    void bestMatch_variantMissing_takesTheLanguage()
    {
        const QStringList available = {QStringLiteral("en"), QStringLiteral("pt_BR")};
        QCOMPARE(Localization::bestMatch({QStringLiteral("pt-PT")}, available), QStringLiteral("pt_BR"));
    }

    void bestMatch_nothingWanted_isEnglish()
    {
        QCOMPARE(Localization::bestMatch({}, Localization::knownCodes()), Localization::DEFAULT_LANGUAGE);
    }

    void knownCodes_everyTranslation_isListed()
    {
        // A translation nobody can choose, or a choice without a translation.
        QStringList files = QDir(QStringLiteral(TRANSLATIONS_DIR)).entryList({QStringLiteral("qt_calc_*.ts")});
        files.replaceInStrings(QStringLiteral("qt_calc_"), QString());
        files.replaceInStrings(QStringLiteral(".ts"), QString());
        QStringList codes = Localization::knownCodes();
        files.sort();
        codes.sort();
        QCOMPARE(files, codes);
    }

    void translations_everyString_keepsItsPlaceholders()
    {
        const QDir folder(QStringLiteral(TRANSLATIONS_DIR));
        for (const QString& name : folder.entryList({QStringLiteral("*.ts")}))
        {
            QFile file(folder.filePath(name));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QXmlStreamReader xml(&file);
            QString source;
            bool hasForms = false;
            while (xml.atEnd() == false)
            {
                if (xml.readNext() != QXmlStreamReader::StartElement) continue;
                const QStringView element = xml.name();
                if (element == QLatin1String("message"))
                {
                    hasForms = xml.attributes().value(QLatin1String("numerus")) == QLatin1String("yes");
                }
                else if (element == QLatin1String("source"))
                {
                    source = xml.readElementText();
                }
                else if (element == QLatin1String("numerusform")
                         || (element == QLatin1String("translation") && hasForms == false))
                {
                    const QString text = xml.readElementText();
                    if (text.isEmpty() == true) continue; // not translated yet
                    const QString message = name + QStringLiteral(": ") + source + QStringLiteral(" / ") + text;
                    QVERIFY2(placeholders(text) == placeholders(source), qPrintable(message));
                }
            }
            QVERIFY2(xml.hasError() == false, qPrintable(name + xml.errorString()));
        }
    }

    void knownCodes_everyCode_isKnownToQt()
    {
        for (const QString& code : Localization::knownCodes())
        {
            QVERIFY2(QLocale(code).language() != QLocale::C, qPrintable(code));
        }
    }
};

QTEST_MAIN(TstLocalization)
#include "tst_localization.moc"
