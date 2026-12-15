// Fuzzes the Pencil2D vector frame format (.vec, a PencilVectorImage XML document; one per vector
// keyframe inside a project's data/ folder): VectorImage::read -> loadDomElement (BezierCurve,
// BezierArea, VertexRef, colour indices), then paints the result as the canvas/export would.
#include <QImage>
#include <QPainter>
#include <memory>

#include "fuzz_common.h"
#include "object.h"
#include "vectorimage.h"

static Object* gObject = nullptr;  // palette source for painting; only read, never modified

extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv)
{
    pencilFuzzInit(argc, argv);
    gObject = new Object;
    gObject->loadDefaultPalette();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzScratch scratch;
    if (!scratch.ok())
        return 0;
    QString path = scratch.write("frame.vec", data, size);
    if (path.isEmpty())
        return 0;

    VectorImage image;
    if (!image.read(path))
        return 0;

    QImage canvas(64, 64, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    image.paintImage(painter, *gObject, false, true, true);
    painter.end();
    return 0;
}
