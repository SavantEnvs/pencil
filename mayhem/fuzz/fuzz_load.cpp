// Fuzzes Pencil2D project loading: FileManager::load(), the entry point behind File > Open and the
// command line (`pencil2d in.pclx -o out.png`). A .pclx is a zip (miniz) holding main.xml + data/;
// a legacy .pcl is the bare main.xml. Reaches MiniZ, the main.xml DOM parsing, Object::loadXML,
// every Layer*::loadDomElement, loadProjectData, loadPalette and verifyObject.
#include <memory>

#include "filemanager.h"
#include "fuzz_common.h"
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
    // FileManager picks the format by extension (isArchiveFormat): name zip data .pclx, the rest .pcl,
    // as a user's file would be named.
    const bool isZip = size >= 2 && data[0] == 'P' && data[1] == 'K';
    QString path = scratch.write(isZip ? "in.pclx" : "in.pcl", data, size);
    if (path.isEmpty())
        return 0;

    FileManager fm;
    std::unique_ptr<Object> obj(fm.load(path));
    return 0;
}
