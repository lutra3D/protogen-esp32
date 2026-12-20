#ifndef FAN_CONFIG_DEFAULTS_HPP
#define FAN_CONFIG_DEFAULTS_HPP

// Include after config.hpp so explicitly configured options take precedence.
#ifndef Fan1_Frequency
#define Fan1_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan1_DriveMode
#define Fan1_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan1_MinDuty
#define Fan1_MinDuty 0
#endif

#ifndef Fan2_Frequency
#define Fan2_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan2_DriveMode
#define Fan2_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan2_MinDuty
#define Fan2_MinDuty 0
#endif

#ifndef Fan3_Frequency
#define Fan3_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan3_DriveMode
#define Fan3_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan3_MinDuty
#define Fan3_MinDuty 0
#endif

#ifndef Fan4_Frequency
#define Fan4_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan4_DriveMode
#define Fan4_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan4_MinDuty
#define Fan4_MinDuty 0
#endif

#endif // FAN_CONFIG_DEFAULTS_HPP
