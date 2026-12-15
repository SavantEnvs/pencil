// Fuzzes palette import (Object::importPalette, behind the colour palette's Import menu): a GIMP
// .gpl text palette (importPaletteGPL) or a Pencil2D XML palette (importPalettePencil), chosen by the
// file extension as the app does. The first input byte picks the extension; the rest is the file.
// The imported palette is then exported back in both formats.
#include "fuzz_common.h"
#include "object.h"

extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv)
{
    pencilFuzzInit(argc, argv);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1)
        return -1;
    FuzzScratch scratch;
    if (!scratch.ok())
        return 0;
    const bool gpl = data[0] & 1;
    QString path = scratch.write(gpl ? "in.gpl" : "in.xml", data + 1, size - 1);
    if (path.isEmpty())
        return 0;

    Object obj;
    obj.loadDefaultPalette();
    if (!obj.importPalette(path))
        return 0;
    obj.exportPalette(scratch.path("out.gpl"));
    obj.exportPalette(scratch.path("out.xml"));
    return 0;
}
