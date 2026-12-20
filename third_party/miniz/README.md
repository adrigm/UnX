Only the standalone inflate implementation from [miniz 3.1.0](https://github.com/richgel999/miniz/tree/174573d60290f447c13a2b1b3405de2b96e27d6c)
is used. The files miniz_tinfl.c, miniz_tinfl.h, miniz_common.h and LICENSE
are upstream files. The two small headers miniz.h and miniz_export.h select
the private, statically linked Win32 build. The license is also embedded in
the DLL as a resource.
