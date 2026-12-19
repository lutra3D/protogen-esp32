#ifndef FAN_FREQUENCY_DEFAULTS_HPP
#define FAN_FREQUENCY_DEFAULTS_HPP

// Include after config.hpp so explicitly configured frequencies take precedence.
// The current hardware supports up to 16 LEDC outputs and four EMC2302 outputs
// across addresses 0x2E and 0x2F.
#ifndef Fan1_Frequency
#define Fan1_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan2_Frequency
#define Fan2_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan3_Frequency
#define Fan3_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan4_Frequency
#define Fan4_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan5_Frequency
#define Fan5_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan6_Frequency
#define Fan6_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan7_Frequency
#define Fan7_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan8_Frequency
#define Fan8_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan9_Frequency
#define Fan9_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan10_Frequency
#define Fan10_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan11_Frequency
#define Fan11_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan12_Frequency
#define Fan12_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan13_Frequency
#define Fan13_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan14_Frequency
#define Fan14_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan15_Frequency
#define Fan15_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan16_Frequency
#define Fan16_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan17_Frequency
#define Fan17_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan18_Frequency
#define Fan18_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan19_Frequency
#define Fan19_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#ifndef Fan20_Frequency
#define Fan20_Frequency FanConfig::DefaultPwmFrequency{}
#endif

#endif // FAN_FREQUENCY_DEFAULTS_HPP
