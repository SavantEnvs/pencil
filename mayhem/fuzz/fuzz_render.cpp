// Fuzzes the command-line export path (`pencil2d in.pclx -o out.png`, CommandLineExporter): load the
// project, then render frames through the last camera layer with Object::exportFrames. Beyond
// fuzz_load this reaches the lazy frame loading (BitmapImage / VectorImage::read of the data/ files),
// Object::paintImage, vector/bezier painting and camera view interpolation.
#include <QDir>
#include <algorithm>
#include <memory>

#include "filemanager.h"
#include "fuzz_common.h"
#include "layer.h"
#include "layercamera.h"
#include "object.h"

extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv)
{
    pencilFuzzInit(argc, argv);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzScratch scratch;
    if (!scratch.ok())
        return 0;
    const bool isZip = size >= 2 && data[0] == 'P' && data[1] == 'K';
    QString path = scratch.write(isZip ? "in.pclx" : "in.pcl", data, size);
    if (path.isEmpty())
        return 0;

    FileManager fm;
    std::unique_ptr<Object> obj(fm.load(path));
    if (!obj)
        return 0;

    // As CommandLineExporter::process: export through the last camera layer.
    LayerCamera* camera = nullptr;
    for (int i = 0; i < obj->getLayerCount(); i++)
    {
        if (auto* c = dynamic_cast<LayerCamera*>(obj->getLayer(i)))
            camera = c;
    }
    if (camera == nullptr)
        return 0;

    // Bound the work per input: the CLI exports the whole animation at the camera's size; here at most
    // 4 frames of at most 128x128, so one input stays fast.
    int length = 1;
    for (int i = 0; i < obj->getLayerCount(); i++)
        length = std::max(length, obj->getLayer(i)->getMaxKeyFramePosition());
    const int endFrame = std::min(length, 4);
    const QRect view = camera->getViewRect();
    const QSize exportSize(std::clamp(view.width(), 1, 128), std::clamp(view.height(), 1, 128));

    QDir(scratch.path("out")).mkpath(".");
    obj->exportFrames(1, endFrame, camera, exportSize, scratch.path("out/frame.png"), "PNG",
                      true, false, "", true, nullptr, 0);
    return 0;
}
