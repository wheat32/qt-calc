#pragma once

#include <QList>
#include <QLocale>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTranslator>

// ---------------------------------------------------------------------------
// Localization - the language of the app's texts, which is
// AppConfig::language(). At the first start it is the system's language if
// the app knows it, and English otherwise. Numbers follow the system's
// format in every language.
// ---------------------------------------------------------------------------
class Localization : public QObject
{
    Q_OBJECT

public:
    struct Language
    {
        QString code;  // "pt_BR", as in the name of its .ts file
        QString label; // "Spanish - Español": its name in the app's language and in its own
    };

    // US English, which the texts in the code are written in.
    static const QString DEFAULT_LANGUAGE;

    static Localization& instance();

    // Loads the language, and follows the setting from then on.
    void start();

    // The languages the app comes with, sorted by their names.
    [[nodiscard]] QList<Language> languages();
    // A number or formula to go into a text of any language: without this,
    // "-5" reads "5-" in one that is written from right to left.
    [[nodiscard]] static QString leftToRight(const QString& text);
    // For writing dates: the system's way if that is in the app's language.
    [[nodiscard]] QLocale dateLocale() const;

    // Every language the app can have a translation for.
    [[nodiscard]] static QStringList knownCodes();
    // The language among `available` that suits someone best who reads
    // `wanted`, their most preferred one first (both as locale names):
    // a Mexican gets es_419 rather than es. DEFAULT_LANGUAGE if none does.
    [[nodiscard]] static QString bestMatch(const QStringList& wanted, const QStringList& available);

signals:
    // Every text is different now.
    void changed();

private:
    Localization() = default;

    [[nodiscard]] static QStringList availableCodes();
    void apply();

    QString m_language;
    QTranslator m_appTranslator;
    QTranslator m_qtTranslator;
    QMap<QString, QString> m_ownNames; // by code: "Español"
};
