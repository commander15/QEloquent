#include "print.h"
#include "test.h"

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QLocale>
#include <QLoggingCategory>

int main(int argc, char *argv[])
{
    testing::InitGoogleTest(&argc, argv);

    QCoreApplication app(argc, argv);

    // For localization aware processing
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    bool verbose = (qEnvironmentVariable("QELOQUENT_TEST_VERBOSE", "false").compare("true", Qt::CaseInsensitive) == 0);
    if (!verbose) {
        static QLoggingCategory::CategoryFilter oldFilter = nullptr;

        auto newFilter = [](QLoggingCategory *cat) {
            const QString name(cat->categoryName());

            if (name == "qeloquent" || name.startsWith("qeloquent")) {
                cat->setEnabled(QtMsgType::QtDebugMsg, false);
                cat->setEnabled(QtMsgType::QtCriticalMsg, false);
                cat->setEnabled(QtMsgType::QtFatalMsg, false);
                cat->setEnabled(QtMsgType::QtInfoMsg, false);
                cat->setEnabled(QtMsgType::QtWarningMsg, false);
                return;
            }

            if (oldFilter == nullptr)
                return;

            oldFilter(cat);
        };

        oldFilter = QLoggingCategory::installFilter(newFilter);
    }

    Test::cacheFile(QStringLiteral(TEST_DATA_DIR) + "/store/structure.sql");
    Test::cacheFile(QStringLiteral(TEST_DATA_DIR) + "/store/content.sql");

    return RUN_ALL_TESTS();
}
