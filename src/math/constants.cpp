#include "constants.h"

#include <QCoreApplication>

namespace
{
constexpr const char* CONTEXT = "Constants";

constexpr const char* MATHEMATICS   = QT_TRANSLATE_NOOP("Constants", "Mathematics");
constexpr const char* UNIVERSAL     = QT_TRANSLATE_NOOP("Constants", "Universal");
constexpr const char* ELECTROMAGNETISM = QT_TRANSLATE_NOOP("Constants", "Electromagnetism");
constexpr const char* ATOMIC        = QT_TRANSLATE_NOOP("Constants", "Atomic and nuclear");
constexpr const char* THERMODYNAMICS = QT_TRANSLATE_NOOP("Constants", "Thermodynamics");
constexpr const char* ASTRONOMY     = QT_TRANSLATE_NOOP("Constants", "Gravitation and astronomy");

using Constants::Constant;

const QList<Constant> CONSTANTS = {
    {MATHEMATICS, QT_TRANSLATE_NOOP("Constants", "Pi"), "π",
     "3.14159265358979323846264338327950288419716939937510582097494459230781640628620899", ""},
    {MATHEMATICS, QT_TRANSLATE_NOOP("Constants", "Euler's number"), "e",
     "2.71828182845904523536028747135266249775724709369995957496696762772407663035354759", ""},
    {MATHEMATICS, QT_TRANSLATE_NOOP("Constants", "Golden ratio"), "φ",
     "1.61803398874989484820458683436563811772030917980576286213544862270526046281890245", ""},
    {MATHEMATICS, QT_TRANSLATE_NOOP("Constants", "Euler-Mascheroni constant"), "γ",
     "0.57721566490153286060651209008240243104215933593992359880576723488486772677766467", ""},
    {MATHEMATICS, QT_TRANSLATE_NOOP("Constants", "Square root of 2"), "√2",
     "1.41421356237309504880168872420969807856967187537694807317667973799073247846210704", ""},

    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Speed of light in vacuum"), "c", "299792458", "m/s"},
    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Planck constant"), "h", "6.62607015e-34", "J s"},
    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Reduced Planck constant"), "ħ",
     "1.054571817646156391262428003302e-34", "J s"},
    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Planck length"), "lₚ", "1.616255e-35", "m"},
    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Planck mass"), "mₚ", "2.176434e-8", "kg"},
    {UNIVERSAL, QT_TRANSLATE_NOOP("Constants", "Planck time"), "tₚ", "5.391247e-44", "s"},

    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Elementary charge"), "e", "1.602176634e-19", "C"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Vacuum permittivity"), "ε₀", "8.8541878188e-12", "F/m"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Vacuum permeability"), "μ₀", "1.25663706127e-6", "N/A²"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Impedance of vacuum"), "Z₀", "376.730313412", "Ω"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Conductance quantum"), "G₀",
     "7.748091729863650646680823323308e-5", "S"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Magnetic flux quantum"), "Φ₀",
     "2.067833848461929323081115412147e-15", "Wb"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Josephson constant"), "K_J",
     "483597848416983.632447658285754298", "Hz/V"},
    {ELECTROMAGNETISM, QT_TRANSLATE_NOOP("Constants", "Von Klitzing constant"), "R_K",
     "25812.8074593045066600452389064", "Ω"},

    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Fine-structure constant"), "α", "7.2973525643e-3", ""},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Electron mass"), "mₑ", "9.1093837139e-31", "kg"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Proton mass"), "m_p", "1.67262192595e-27", "kg"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Neutron mass"), "m_n", "1.67492750056e-27", "kg"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Atomic mass constant"), "u", "1.66053906892e-27", "kg"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Bohr radius"), "a₀", "5.29177210544e-11", "m"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Bohr magneton"), "μ_B", "9.2740100657e-24", "J/T"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Rydberg constant"), "R∞", "10973731.568157", "1/m"},
    {ATOMIC, QT_TRANSLATE_NOOP("Constants", "Electronvolt"), "eV", "1.602176634e-19", "J"},

    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Avogadro constant"), "N_A", "6.02214076e23", "1/mol"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Boltzmann constant"), "k", "1.380649e-23", "J/K"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Molar gas constant"), "R", "8.31446261815324",
     "J/(mol K)"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Faraday constant"), "F", "96485.3321233100184", "C/mol"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Stefan-Boltzmann constant"), "σ",
     "5.670374419184429453970996731889e-8", "W/(m² K⁴)"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Wien wavelength displacement constant"), "b",
     "2.897771955185172661478605448092e-3", "m K"},
    {THERMODYNAMICS, QT_TRANSLATE_NOOP("Constants", "Standard atmosphere"), "atm", "101325", "Pa"},

    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Gravitational constant"), "G", "6.67430e-11", "m³/(kg s²)"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Standard gravity"), "g", "9.80665", "m/s²"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Astronomical unit"), "au", "149597870700", "m"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Light-year"), "ly", "9460730472580800", "m"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Parsec"), "pc", "3.0856775814913672789139379577965e16", "m"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Nominal solar radius"), "R☉", "695700000", "m"},
    {ASTRONOMY, QT_TRANSLATE_NOOP("Constants", "Nominal Earth equatorial radius"), "R⊕", "6378100", "m"},
};
} // namespace

namespace Constants
{
const QList<Constant>& all()
{
    return CONSTANTS;
}

QString categoryName(const Constant& constant)
{
    return QCoreApplication::translate(CONTEXT, constant.category);
}

QString name(const Constant& constant)
{
    return QCoreApplication::translate(CONTEXT, constant.name);
}

Number value(const Constant& constant)
{
    return Number::fromString(QString::fromLatin1(constant.value)).value_or(Number());
}

bool matches(const Constant& constant, const QString& query)
{
    const QString text = name(constant) + QLatin1Char('\n') + QString::fromUtf8(constant.symbol)
        + QLatin1Char('\n') + categoryName(constant) + QLatin1Char('\n') + QString::fromUtf8(constant.unit);
    for (const QString& word : query.split(QLatin1Char(' '), Qt::SkipEmptyParts))
    {
        if (text.contains(word, Qt::CaseInsensitive) == false) return false;
    }
    return true;
}
} // namespace Constants
