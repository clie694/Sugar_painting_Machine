set(src_dirs
    GCode
    Motor
    Planner
    Stepper
    Stopper
    Temperature
    )
set(include_dirs
    GCode
    Motor
    Planner
    Stepper
    Stopper
    Temperature
    ../../Configuration
    )
set(requires
    BSP
    Dom
    )

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error-format)
