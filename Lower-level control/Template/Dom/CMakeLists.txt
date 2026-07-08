set(src_dirs
    ExtendTimer
    MathLib
    RingBuffer
    Systemparameter
    )
set(include_dirs
    ExtendTimer
    MathLib
    RingBuffer
    Systemparameter
    Language
    ../Configuration
    )
set(requires
    esp_timer
    )

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error-format)
