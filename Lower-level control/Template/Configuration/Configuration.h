#ifndef __CONFIGURATION_H__
#define __CONFIGURATION_H__

/*****************************************系统配置*****************************************/

#define FWRETRACT (0)
#define ADVANCE (1)
#define TEST (0)

/*****************************************引脚配置*****************************************/

#define MOTOR_Z_EN_GPIO      (6)
#define MOTOR_Z_DIR_GPIO     (7)
#define MOTOR_Z_CLK_GPIO     (8)

#define MOTOR_Y_EN_GPIO      (10)
#define MOTOR_Y_DIR_GPIO     (11)
#define MOTOR_Y_CLK_GPIO     (12)

#define MOTOR_X_EN_GPIO      (16)
#define MOTOR_X_DIR_GPIO     (17)
#define MOTOR_X_CLK_GPIO     (18)

#define HEATER_GPIO          (19)

#define STOPPER_X_GPIO       (20)
#define STOPPER_Y_GPIO       (21)
#define STOPPER_Z_GPIO       (22)

#define UPCOMPUTER_RX_GPIO   (26)
#define UPCOMPUTER_TX_GPIO   (27)

#define TEST_RX_GPIO         (28)
#define TEST_TX_GPIO         (29)

#define MOTOR_E_EN_GPIO      (49)
#define MOTOR_E_DIR_GPIO     (50)
#define MOTOR_E_CLK_GPIO     (51)

#define TEMPERATURE_ADC_GPIO (23)

#define STOPPER_TRIGGER_LEVEL    (0)
#define STOPPER_RELEASE_LEVEL    (1)

/********GoHome********/
#define DEFAULT_AXIS_X_GO_HOME_FEEDRATE      (4200)
#define DEFAULT_AXIS_Y_GO_HOME_FEEDRATE      (4200)
#define DEFAULT_AXIS_Z_GO_HOME_FEEDRATE      (3000)

#define DEFAULT_AXIS_X_GO_HOME_DIR           (-1)
#define DEFAULT_AXIS_Y_GO_HOME_DIR           (-1)
#define DEFAULT_AXIS_Z_GO_HOME_DIR           (-1)

#define DEFAULT_AXIS_X_GO_HOME_RATRACT_LENGTH    (2)
#define DEFAULT_AXIS_Y_GO_HOME_RATRACT_LENGTH    (2)
#define DEFAULT_AXIS_Z_GO_HOME_RATRACT_LENGTH    (2)

#define DEFAULT_AXIS_X_GO_HOME_BACK_LENGTH   (5)
#define DEFAULT_AXIS_Y_GO_HOME_BACK_LENGTH   (5)
#define DEFAULT_AXIS_Z_GO_HOME_BACK_LENGTH   (8.8)

/***********Discharge***********/

#define DISCHARGE_POSITION_X (300)
#define DISCHARGE_POSITION_Y (30)
#define DISCHARGE_POSITION_Z (40)
#define DISCHARGE_POSITION_E (300)
#define DISCHARGE_FEEDRATE_XY (4200)
#define DISCHARGE_FEEDRATE_Z (3000)
#define DISCHARGE_FEEDRATE_E (3000)

/********BeforeGoHome********/

#define DEFAULT_BEFORE_GO_HOME_FEEDRATE (6600)

/*****************************************G代码配置*****************************************/

#define UPCOMPUTER_SERIAL_PORT_BAUDRATE (115200)

#define COMMAND_SIZE (4)
#define CONTENT_SIZE (96)

#define HANDSHAKE (0)
#define MOVEMENT (1)

/*****************************************限位配置*****************************************/

#define STOPPER_NUM (5)
#define STOPPER_DIR (2)
#define STOPPER_AXIS (3)

#define MOTION_RANGE_X (330)
#define MOTION_RANGE_Y (155)
#define MOTION_RANGE_Z (130)

#define STOPPER_MIN_POSITION_X (0.0)
#define STOPPER_MIN_POSITION_Y (0.0)
#define STOPPER_MIN_POSITION_Z (0.0)

#define STOPPER_MAX_POSITION_X (STOPPER_MIN_POSITION_X + MOTION_RANGE_X)
#define STOPPER_MAX_POSITION_Y (STOPPER_MIN_POSITION_Y + MOTION_RANGE_Y)
#define STOPPER_MAX_POSITION_Z (STOPPER_MIN_POSITION_Z + MOTION_RANGE_Z)

/*****************************************温度配置*****************************************/

#define DEFUALT_START_TEMPERATURE (180)
#define DEFUALT_TARGET_TEMPERATURE (150)
#define DEFUALT_TEST_TEMPERATURE (0)

#define V1 (1)
#define V2 (2)
#define HEATER_VERSION (V2)

#if HEATER_VERSION == V1
#define R_REF (100)
#endif

#if HEATER_VERSION == V2
#define R_REF (5.6)
#endif

#define B (3950)
#define T_25 (298.15)
#define R_25 (100)

#define TEMPERATURE_MIN (0.0)
#define TEMPERATURE_MAX (200.0)

#define BANG_MAX (255)
#define BANG_MIN (0)

#define PID_CONT_RANGE (10)
#define PID_MIN (0)
#define PID_MAX (255)

#define KP (22.2)
#define KI (1.08)
#define KD (114)

#define K1 (0.95)
#define K2 (1.0-K1)

#define PID_ERRORINT_MIN (0.0)
#define PID_ERRORINT_MAX (255/K1)

#define FAN_TEMPERATURE_MIN (50)

/*****************************************规划配置*****************************************/

#define PLANNER_BLOCK_BUFFER_SIZE (128)
#define AXIS_NUM (4)

#define PI (3.1415)
#define ARC_SEGMENT (0.2)
#define N_ARC_CORRECTION (25)
#define MIN_ARC_SEGMENTS (32)

#define DEFAULT_STEP_PER_MM {80,80,400,200}
#define DEFAULT_EXTRUDE_MULTIPLY (100)
#define DEFAULT_DROP_SEGMENTS (0)
#define MIN_MICRO_SECOND (10000)

#define MAX_SPEED_X (200)
#define MAX_SPEED_Y (200)
#define MAX_SPEED_Z (20)
#define MAX_SPEED_E (60)

#define MIN_TRAVEL_FEEDRATE (0.5)
#define MIN_FEEDRATE (0.0)

#define MAX_ACCELERATION_X (1000)
#define MAX_ACCELERATION_Y (1000)
#define MAX_ACCELERATION_Z (25)
#define MAX_ACCELERATION_E (1000)

#define ACCELERATION (1000)
#define RETRACT_ACCELERATION (1000)

#define MAX_JERK_XY (5.0)
#define MAX_JERK_Z (0.4)
#define MAX_JERK_E (5.0)

#define MIN_SPEED (0.05)

#define DEFAULT_FEEDRATE_MULTIPLY (100)

#define TIMER_CLOCK (1000000)
#define MAX_STEP_FREQUENCY (40000)

#if ADVANCE
#define ADVANCE_K (0.07)
#define ADVANCE_EXTRUDER_HEAD_DIAMETER (1.5)
#define ADVANCE_EXTRUDER_HEAD_AREA (0.25*ADVANCE_EXTRUDER_HEAD_DIAMETER*ADVANCE_EXTRUDER_HEAD_DIAMETER*3.14159)
#define ADVANCE_STEP_PER_CUBIC_MM (200/ADVANCE_EXTRUDER_HEAD_AREA)
#endif

#define WHITE      (0xFFFF)
#define BLACK      (0x0000)
#define BLUE       (0x001F)
#define GBLUE      (0x07FF)
#define RED        (0xF800)
#define MAGENTA    (0xF81F)
#define GREEN      (0x07E0)
#define CYAN       (0x7FFF)
#define YELLOW     (0xFFE0)
#define BROWN      (0xBC40)
#define BRRED      (0xFC07)
#define GRAY       (0x8430)
#define PINK       (0xFDB8)
#define LIGHT_GRAY (0xF7DE)
#define DARK_GRAY  (0x0821)

#endif /*__CONFIGURATION_H__*/
