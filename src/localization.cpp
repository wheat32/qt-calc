#include "localization.h"

#include <QFile>
#include <QGuiApplication>
#include <QLibraryInfo>

#include <algorithm>

#include "appConfig.h"
#include "debug.h"

namespace
{
struct LanguageName
{
    const char* code;
    const char* name;
};

// Every language with a translation in i18n/. A language's own name is the
// translation of its name into itself.
constexpr LanguageName LANGUAGES[] = {
    {"af", QT_TRANSLATE_NOOP("Localization", "Afrikaans")},
    {"sq", QT_TRANSLATE_NOOP("Localization", "Albanian")},
    {"am", QT_TRANSLATE_NOOP("Localization", "Amharic")},
    {"ar", QT_TRANSLATE_NOOP("Localization", "Arabic")},
    {"hy", QT_TRANSLATE_NOOP("Localization", "Armenian")},
    {"az", QT_TRANSLATE_NOOP("Localization", "Azerbaijani")},
    {"eu", QT_TRANSLATE_NOOP("Localization", "Basque")},
    {"be", QT_TRANSLATE_NOOP("Localization", "Belarusian")},
    {"bn", QT_TRANSLATE_NOOP("Localization", "Bengali")},
    {"bs", QT_TRANSLATE_NOOP("Localization", "Bosnian")},
    {"bg", QT_TRANSLATE_NOOP("Localization", "Bulgarian")},
    {"my", QT_TRANSLATE_NOOP("Localization", "Burmese")},
    {"ca", QT_TRANSLATE_NOOP("Localization", "Catalan")},
    {"zh_HK", QT_TRANSLATE_NOOP("Localization", "Chinese (Hong Kong)")},
    {"zh_CN", QT_TRANSLATE_NOOP("Localization", "Chinese (Simplified)")},
    {"zh_TW", QT_TRANSLATE_NOOP("Localization", "Chinese (Traditional)")},
    {"hr", QT_TRANSLATE_NOOP("Localization", "Croatian")},
    {"cs", QT_TRANSLATE_NOOP("Localization", "Czech")},
    {"da", QT_TRANSLATE_NOOP("Localization", "Danish")},
    {"nl", QT_TRANSLATE_NOOP("Localization", "Dutch")},
    {"en_GB", QT_TRANSLATE_NOOP("Localization", "English (United Kingdom)")},
    {"en", QT_TRANSLATE_NOOP("Localization", "English (United States)")},
    {"eo", QT_TRANSLATE_NOOP("Localization", "Esperanto")},
    {"et", QT_TRANSLATE_NOOP("Localization", "Estonian")},
    {"fil", QT_TRANSLATE_NOOP("Localization", "Filipino")},
    {"fi", QT_TRANSLATE_NOOP("Localization", "Finnish")},
    {"fr", QT_TRANSLATE_NOOP("Localization", "French")},
    {"fr_CA", QT_TRANSLATE_NOOP("Localization", "French (Canada)")},
    {"gl", QT_TRANSLATE_NOOP("Localization", "Galician")},
    {"ka", QT_TRANSLATE_NOOP("Localization", "Georgian")},
    {"de", QT_TRANSLATE_NOOP("Localization", "German")},
    {"de_CH", QT_TRANSLATE_NOOP("Localization", "German (Switzerland)")},
    {"el", QT_TRANSLATE_NOOP("Localization", "Greek")},
    {"gu", QT_TRANSLATE_NOOP("Localization", "Gujarati")},
    {"he", QT_TRANSLATE_NOOP("Localization", "Hebrew")},
    {"hi", QT_TRANSLATE_NOOP("Localization", "Hindi")},
    {"hu", QT_TRANSLATE_NOOP("Localization", "Hungarian")},
    {"is", QT_TRANSLATE_NOOP("Localization", "Icelandic")},
    {"id", QT_TRANSLATE_NOOP("Localization", "Indonesian")},
    {"ga", QT_TRANSLATE_NOOP("Localization", "Irish")},
    {"it", QT_TRANSLATE_NOOP("Localization", "Italian")},
    {"ja", QT_TRANSLATE_NOOP("Localization", "Japanese")},
    {"kn", QT_TRANSLATE_NOOP("Localization", "Kannada")},
    {"kk", QT_TRANSLATE_NOOP("Localization", "Kazakh")},
    {"km", QT_TRANSLATE_NOOP("Localization", "Khmer")},
    {"ko", QT_TRANSLATE_NOOP("Localization", "Korean")},
    {"lv", QT_TRANSLATE_NOOP("Localization", "Latvian")},
    {"lt", QT_TRANSLATE_NOOP("Localization", "Lithuanian")},
    {"mk", QT_TRANSLATE_NOOP("Localization", "Macedonian")},
    {"ms", QT_TRANSLATE_NOOP("Localization", "Malay")},
    {"ml", QT_TRANSLATE_NOOP("Localization", "Malayalam")},
    {"mr", QT_TRANSLATE_NOOP("Localization", "Marathi")},
    {"mn", QT_TRANSLATE_NOOP("Localization", "Mongolian")},
    {"ne", QT_TRANSLATE_NOOP("Localization", "Nepali")},
    {"nb", QT_TRANSLATE_NOOP("Localization", "Norwegian Bokmål")},
    {"nn", QT_TRANSLATE_NOOP("Localization", "Norwegian Nynorsk")},
    {"fa", QT_TRANSLATE_NOOP("Localization", "Persian")},
    {"pl", QT_TRANSLATE_NOOP("Localization", "Polish")},
    {"pt_BR", QT_TRANSLATE_NOOP("Localization", "Portuguese (Brazil)")},
    {"pt_PT", QT_TRANSLATE_NOOP("Localization", "Portuguese (Portugal)")},
    {"pa", QT_TRANSLATE_NOOP("Localization", "Punjabi")},
    {"ro", QT_TRANSLATE_NOOP("Localization", "Romanian")},
    {"ru", QT_TRANSLATE_NOOP("Localization", "Russian")},
    {"sr", QT_TRANSLATE_NOOP("Localization", "Serbian")},
    {"sr_Latn", QT_TRANSLATE_NOOP("Localization", "Serbian (Latin)")},
    {"si", QT_TRANSLATE_NOOP("Localization", "Sinhala")},
    {"sk", QT_TRANSLATE_NOOP("Localization", "Slovak")},
    {"sl", QT_TRANSLATE_NOOP("Localization", "Slovenian")},
    {"es", QT_TRANSLATE_NOOP("Localization", "Spanish")},
    {"es_419", QT_TRANSLATE_NOOP("Localization", "Spanish (Latin America)")},
    {"sw", QT_TRANSLATE_NOOP("Localization", "Swahili")},
    {"sv", QT_TRANSLATE_NOOP("Localization", "Swedish")},
    {"ta", QT_TRANSLATE_NOOP("Localization", "Tamil")},
    {"te", QT_TRANSLATE_NOOP("Localization", "Telugu")},
    {"th", QT_TRANSLATE_NOOP("Localization", "Thai")},
    {"tr", QT_TRANSLATE_NOOP("Localization", "Turkish")},
    {"uk", QT_TRANSLATE_NOOP("Localization", "Ukrainian")},
    {"ur", QT_TRANSLATE_NOOP("Localization", "Urdu")},
    {"uz", QT_TRANSLATE_NOOP("Localization", "Uzbek")},
    {"vi", QT_TRANSLATE_NOOP("Localization", "Vietnamese")},
    {"cy", QT_TRANSLATE_NOOP("Localization", "Welsh")},
};

constexpr QChar ARABIC_ZERO(0x0660);
constexpr QChar LEFT_TO_RIGHT_ISOLATE(0x2066);
constexpr QChar POP_ISOLATE(0x2069);

// The texts of Qt's own menus, for the languages Qt itself lacks.
[[maybe_unused]] constexpr const char* QT_TEXTS[] = {
    //: In the menu of a text field. "&" stands before the letter that is the shortcut.
    QT_TRANSLATE_NOOP("QLineEdit", "&Undo"),
    QT_TRANSLATE_NOOP("QLineEdit", "&Redo"),
    QT_TRANSLATE_NOOP("QLineEdit", "Cu&t"),
    QT_TRANSLATE_NOOP("QLineEdit", "&Copy"),
    QT_TRANSLATE_NOOP("QLineEdit", "&Paste"),
    QT_TRANSLATE_NOOP("QLineEdit", "Delete"),
    QT_TRANSLATE_NOOP("QLineEdit", "Select All"),
    QT_TRANSLATE_NOOP("QWidgetTextControl", "&Copy"),
    QT_TRANSLATE_NOOP("QWidgetTextControl", "Select All"),
    QT_TRANSLATE_NOOP("QAbstractSpinBox", "&Select All"),
    //: Makes the number one larger.
    QT_TRANSLATE_NOOP("QAbstractSpinBox", "&Step up"),
    //: Makes the number one smaller.
    QT_TRANSLATE_NOOP("QAbstractSpinBox", "Step &down"),
};

// Stands for all the countries that share a variant of their language, so
// Austrians find the German of Germany and Argentines the Spanish of Latin
// America. Any country does for the languages that have a single variant.
QLocale::Territory variantOf(const QLocale& locale)
{
    const QLocale::Territory territory = locale.territory();
    switch (locale.language())
    {
        case QLocale::Chinese:
            if (territory == QLocale::HongKong || territory == QLocale::Macao)
            {
                return QLocale::HongKong;
            }
            return QLocale::AnyTerritory; // the script tells the others apart

        case QLocale::English:
            for (const QLocale::Territory american : {QLocale::UnitedStates, QLocale::PuertoRico, QLocale::Guam,
                                                      QLocale::Philippines, QLocale::Liberia})
            {
                if (territory == american)
                {
                    return QLocale::UnitedStates;
                }
            }
            return QLocale::UnitedKingdom;

        case QLocale::French:
            return territory == QLocale::Canada ? QLocale::Canada : QLocale::France;

        case QLocale::German:
            return territory == QLocale::Switzerland || territory == QLocale::Liechtenstein ? QLocale::Switzerland
                                                                                            : QLocale::Germany;

        case QLocale::Portuguese:
            return territory == QLocale::Brazil ? QLocale::Brazil : QLocale::Portugal;

        case QLocale::Spanish:
            return territory == QLocale::Spain || territory == QLocale::EquatorialGuinea ? QLocale::Spain
                                                                                         : QLocale::LatinAmerica;

        default:
            return QLocale::AnyTerritory;
    }
}

// The system's languages, the preferred one first.
QStringList systemLanguages()
{
    QStringList languages = QLocale::system().uiLanguages();
    // Qt does not see the script in "sr_RS@latin", the name Linux has for
    // Serbian in Latin letters.
    for (const char* variable : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"})
    {
        const QString first = qEnvironmentVariable(variable).section(QLatin1Char(':'), 0, 0);
        if (first.isEmpty() == true) continue;
        if (first.startsWith(QLatin1String("sr")) == true && first.contains(QLatin1String("@latin")) == true)
        {
            languages.prepend(QStringLiteral("sr_Latn"));
        }
        break;
    }
    return languages;
}

// Fields and labels show the digits of most Arabic countries from right to
// left as soon as there is an operator between numbers: 5 - 3 looks like
// 3 - 5. The digits 0 to 9 are on the calculators there, too.
QLocale withUsableDigits(const QLocale& locale)
{
    return locale.zeroDigit() == ARABIC_ZERO ? QLocale(QLocale::Arabic, QLocale::UnitedArabEmirates) : locale;
}

QString fileOf(const QString& code)
{
    return QStringLiteral(":/i18n/qt_calc_%1.qm").arg(code);
}
} // namespace

const QString Localization::DEFAULT_LANGUAGE = QStringLiteral("en");

Localization& Localization::instance()
{
    static Localization localization;
    return localization;
}

void Localization::start()
{
    QLocale::setDefault(withUsableDigits(QLocale()));
    AppConfig& config = AppConfig::instance();
    const QStringList available = availableCodes();
    if (available.contains(config.language()) == false)
    {
        config.setLanguage(bestMatch(systemLanguages(), available));
    }
    connect(&config, &AppConfig::changed, this, &Localization::apply);
    apply();
}

void Localization::apply()
{
    const QString code = AppConfig::instance().language();
    if (m_language == code) return;
    m_language = code;
    const QLocale locale(code);

    // Translators installed later are asked first.
    QCoreApplication::removeTranslator(&m_appTranslator);
    QCoreApplication::removeTranslator(&m_qtTranslator);
    if (m_qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"),
                            QLibraryInfo::path(QLibraryInfo::TranslationsPath)) == true)
    {
        QCoreApplication::installTranslator(&m_qtTranslator);
    }
    if (m_appTranslator.load(fileOf(code)) == true)
    {
        QCoreApplication::installTranslator(&m_appTranslator);
    }
    QGuiApplication::setLayoutDirection(locale.textDirection());
    //: The name of the app.
    QGuiApplication::setApplicationDisplayName(QCoreApplication::translate("main", "Calculator"));
    DBG_APP(QStringLiteral("Language: %1, Qt's own texts: %2")
                .arg(code, m_qtTranslator.filePath().isEmpty() == true ? QStringLiteral("not translated")
                                                                       : m_qtTranslator.filePath()));
    emit changed();
}

QList<Localization::Language> Localization::languages()
{
    const QStringList available = availableCodes();
    QList<Language> result;
    for (const LanguageName& language : LANGUAGES)
    {
        const QString code = QString::fromLatin1(language.code);
        if (available.contains(code) == false) continue;
        if (m_ownNames.contains(code) == false)
        {
            QTranslator translator;
            const bool loaded = translator.load(fileOf(code));
            const QString ownName = loaded == true ? translator.translate("Localization", language.name) : QString();
            m_ownNames.insert(code, ownName.isEmpty() == true ? QString::fromUtf8(language.name) : ownName);
        }
        const QString name = tr(language.name);
        const QString ownName = m_ownNames.value(code);
        result.append({code, name == ownName ? name : QStringLiteral("%1 - %2").arg(name, ownName)});
    }
    std::ranges::sort(result, [](const Language& a, const Language& b)
    {
        return a.label.localeAwareCompare(b.label) < 0;
    });
    return result;
}

// static
QString Localization::leftToRight(const QString& text)
{
    if (QGuiApplication::isLeftToRight() == true)
    {
        return text;
    }
    return LEFT_TO_RIGHT_ISOLATE + text + POP_ISOLATE;
}

QLocale Localization::dateLocale() const
{
    const QLocale system;
    const QLocale chosen(m_language);
    const bool isSame = system.language() == chosen.language() && system.script() == chosen.script();
    return withUsableDigits(isSame == true ? system : chosen);
}

// static
QStringList Localization::knownCodes()
{
    QStringList codes;
    for (const LanguageName& language : LANGUAGES)
    {
        codes.append(QString::fromLatin1(language.code));
    }
    return codes;
}

// static
QStringList Localization::availableCodes()
{
    QStringList codes = knownCodes();
    codes.removeIf([](const QString& code)
    {
        return code != DEFAULT_LANGUAGE && QFile::exists(fileOf(code)) == false;
    });
    return codes;
}

// static
QString Localization::bestMatch(const QStringList& wanted, const QStringList& available)
{
    for (const QString& name : wanted)
    {
        const QLocale locale(name);
        if (locale.language() == QLocale::C) continue; // unknown to Qt
        QString sameLanguage;
        for (const QString& code : available)
        {
            const QLocale candidate(code);
            // In another script it may as well be another language.
            if (candidate.language() != locale.language() || candidate.script() != locale.script()) continue;
            if (variantOf(candidate) == variantOf(locale))
            {
                return code;
            }
            if (sameLanguage.isEmpty() == true)
            {
                sameLanguage = code;
            }
        }
        if (sameLanguage.isEmpty() == false)
        {
            return sameLanguage;
        }
    }
    return DEFAULT_LANGUAGE;
}
