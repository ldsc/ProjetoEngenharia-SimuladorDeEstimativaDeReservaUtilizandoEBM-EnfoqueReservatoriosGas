#include "LanguageManager.h"

#include <QApplication>
#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace {
const QString kLanguageKey = QStringLiteral("ui/language");
const QString kDefaultLanguageCode = QStringLiteral("pt_BR");
}

QVector<LanguageManager::Language> LanguageManager::availableLanguages()
{
    return {
        {kDefaultLanguageCode, QString(),
            QCoreApplication::translate("LanguageManager", "Português (Brasil)")},
        {QStringLiteral("en_US"), QStringLiteral(":/i18n/BDLGQF_en_US.qm"),
            QCoreApplication::translate("LanguageManager", "English")},
        {QStringLiteral("es"), QStringLiteral(":/i18n/BDLGQF_es.qm"),
            QCoreApplication::translate("LanguageManager", "Español")},
    };
}

QString LanguageManager::currentLanguageCode()
{
    const QSettings settings;
    return settings.value(kLanguageKey, kDefaultLanguageCode).toString();
}

void LanguageManager::setCurrentLanguageCode(const QString &code)
{
    QSettings settings;
    settings.setValue(kLanguageKey, code);
}

void LanguageManager::installTranslator(QApplication &app)
{
    const QString code = currentLanguageCode();

    // Textos do proprio Qt (Cancel/Close dos QDialogButtonBox, Yes/No do
    // QMessageBox, QFileDialog) - sem isto ficavam em ingles mesmo com a
    // interface em portugues. A pasta translations/ do Qt vai junto nos
    // pacotes (windeployqt, linuxdeploy-plugin-qt, installer/linux/qt.conf).
    auto *qtTranslator = new QTranslator(&app);
    if (qtTranslator->load(QLocale(code), QStringLiteral("qtbase"), QStringLiteral("_"),
            QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(qtTranslator);
    else
        delete qtTranslator;

    for (const Language &language : availableLanguages()) {
        if (language.code != code)
            continue;
        if (!language.qmResource.isEmpty()) {
            auto *translator = new QTranslator(&app);
            if (translator->load(language.qmResource))
                app.installTranslator(translator);
        }
        return;
    }
}
