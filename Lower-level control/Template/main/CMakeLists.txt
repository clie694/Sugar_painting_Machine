set(src_dirs
    .
    Appalication
    Init
    )
set(include_dirs
    .
    Appalication
    Init
    ../Configuration
    )
set(requires
    BSP
    MiddleWare
    Dom
    )

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error-format)
