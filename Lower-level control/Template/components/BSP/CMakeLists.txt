set(src_dirs
    ADC_Temperature
    GPIO_Heater
    GPIO_Motor
    GPIO_Stopper
    GPTimer_MotorManage
    GPTimer_MotorPulse
    GPTimer_SystemTick
    GPTimer_Temperature
    UART_Test
    UART_UpComputer
    )
set(include_dirs
    ADC_Temperature
    GPIO_Heater
    GPIO_Motor
    GPIO_Stopper
    GPTimer_MotorManage
    GPTimer_MotorPulse
    GPTimer_SystemTick
    GPTimer_Temperature
    UART_Test
    UART_UpComputer
    ../../Configuration
    )
set(requires
    driver
    esp_adc
    esp_timer
    )

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error-format)
