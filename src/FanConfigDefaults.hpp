#ifndef FAN_CONFIG_DEFAULTS_HPP
#define FAN_CONFIG_DEFAULTS_HPP

// Include after config.hpp so explicitly configured options take precedence.
// The current hardware supports up to 16 LEDC outputs and four EMC2302 outputs
// across addresses 0x2E and 0x2F.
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

#ifndef Fan5_Frequency
#define Fan5_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan5_DriveMode
#define Fan5_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan5_MinDuty
#define Fan5_MinDuty 0
#endif

#ifndef Fan6_Frequency
#define Fan6_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan6_DriveMode
#define Fan6_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan6_MinDuty
#define Fan6_MinDuty 0
#endif

#ifndef Fan7_Frequency
#define Fan7_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan7_DriveMode
#define Fan7_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan7_MinDuty
#define Fan7_MinDuty 0
#endif

#ifndef Fan8_Frequency
#define Fan8_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan8_DriveMode
#define Fan8_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan8_MinDuty
#define Fan8_MinDuty 0
#endif

#ifndef Fan9_Frequency
#define Fan9_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan9_DriveMode
#define Fan9_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan9_MinDuty
#define Fan9_MinDuty 0
#endif

#ifndef Fan10_Frequency
#define Fan10_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan10_DriveMode
#define Fan10_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan10_MinDuty
#define Fan10_MinDuty 0
#endif

#ifndef Fan11_Frequency
#define Fan11_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan11_DriveMode
#define Fan11_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan11_MinDuty
#define Fan11_MinDuty 0
#endif

#ifndef Fan12_Frequency
#define Fan12_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan12_DriveMode
#define Fan12_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan12_MinDuty
#define Fan12_MinDuty 0
#endif

#ifndef Fan13_Frequency
#define Fan13_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan13_DriveMode
#define Fan13_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan13_MinDuty
#define Fan13_MinDuty 0
#endif

#ifndef Fan14_Frequency
#define Fan14_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan14_DriveMode
#define Fan14_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan14_MinDuty
#define Fan14_MinDuty 0
#endif

#ifndef Fan15_Frequency
#define Fan15_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan15_DriveMode
#define Fan15_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan15_MinDuty
#define Fan15_MinDuty 0
#endif

#ifndef Fan16_Frequency
#define Fan16_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan16_DriveMode
#define Fan16_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan16_MinDuty
#define Fan16_MinDuty 0
#endif

#ifndef Fan17_Frequency
#define Fan17_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan17_DriveMode
#define Fan17_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan17_MinDuty
#define Fan17_MinDuty 0
#endif

#ifndef Fan18_Frequency
#define Fan18_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan18_DriveMode
#define Fan18_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan18_MinDuty
#define Fan18_MinDuty 0
#endif

#ifndef Fan19_Frequency
#define Fan19_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan19_DriveMode
#define Fan19_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan19_MinDuty
#define Fan19_MinDuty 0
#endif

#ifndef Fan20_Frequency
#define Fan20_Frequency FanConfig::DefaultPwmFrequency{}
#endif
#ifndef Fan20_DriveMode
#define Fan20_DriveMode FanConfig::I2C_OPEN_DRAIN
#endif
#ifndef Fan20_MinDuty
#define Fan20_MinDuty 0
#endif

#endif // FAN_CONFIG_DEFAULTS_HPP
