// Shared helpers for the Pencil2D fuzz harnesses.
#pragma once
#include <QString>
#include <cstddef>
#include <cstdint>

// Starts the offscreen QApplication once (Pencil2D's file code uses QPixmap/QImage/QPainter).
void pencilFuzzInit(int* argc, char*** argv);

// Per-input scratch directory under $TMPDIR (Qt's temp path), removed when it goes out of scope,
// so each input starts from an empty directory and nothing is kept across inputs.
class FuzzScratch
{
public:
    FuzzScratch();
    ~FuzzScratch();
    bool ok() const { return !mDir.isEmpty(); }
    // Writes data to <scratch>/<name> and returns the full path ("" on failure).
    QString write(const QString& name, const uint8_t* data, size_t size) const;
    QString path(const QString& name) const;

private:
    QString mDir;
};
