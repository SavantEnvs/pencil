#include "fuzz_common.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cstdlib>

void pencilFuzzInit(int* argc, char*** argv)
{
    // No display in the fuzzing environment: use Qt's offscreen platform plugin.
    setenv("QT_QPA_PLATFORM", "offscreen", 0);
    setenv("QT_LOGGING_RULES", "*.debug=false;*.warning=false", 0);
    static QApplication app(*argc, *argv);
}

FuzzScratch::FuzzScratch()
{
    QTemporaryDir dir(QDir::tempPath() + "/pencil2d-fuzz-XXXXXX");
    if (dir.isValid())
    {
        dir.setAutoRemove(false);
        mDir = dir.path();
    }
}

FuzzScratch::~FuzzScratch()
{
    if (!mDir.isEmpty())
        QDir(mDir).removeRecursively();
}

QString FuzzScratch::path(const QString& name) const
{
    return mDir + "/" + name;
}

QString FuzzScratch::write(const QString& name, const uint8_t* data, size_t size) const
{
    QString p = path(name);
    QFile f(p);
    if (!f.open(QFile::WriteOnly))
        return QString();
    if (f.write(reinterpret_cast<const char*>(data), static_cast<qint64>(size)) != static_cast<qint64>(size))
        return QString();
    f.close();
    return p;
}
