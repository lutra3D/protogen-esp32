#ifndef DISPLAY_DEFAULTS_HPP
#define DISPLAY_DEFAULTS_HPP

// Include after config.hpp so each board profile can override these defaults.

#ifndef Display_1_Name
#define Display_1_Name "Display 1"
#endif
#ifndef Display_1_CHAIN_LENGTH
#ifdef Display_1_CHAIN_LENGHT
#define Display_1_CHAIN_LENGTH Display_1_CHAIN_LENGHT
#else
#define Display_1_CHAIN_LENGTH 1
#endif
#endif
#ifndef Display_1_Leds
#define Display_1_Leds 0
#endif
#ifndef Display_1_Radius
#define Display_1_Radius 0.0f
#endif

#ifndef Display_2_Name
#define Display_2_Name "Display 2"
#endif
#ifndef Display_2_CHAIN_LENGTH
#ifdef Display_2_CHAIN_LENGHT
#define Display_2_CHAIN_LENGTH Display_2_CHAIN_LENGHT
#else
#define Display_2_CHAIN_LENGTH 1
#endif
#endif
#ifndef Display_2_Leds
#define Display_2_Leds 0
#endif
#ifndef Display_2_Radius
#define Display_2_Radius 0.0f
#endif

#ifndef Display_3_Name
#define Display_3_Name "Display 3"
#endif
#ifndef Display_3_CHAIN_LENGTH
#ifdef Display_3_CHAIN_LENGHT
#define Display_3_CHAIN_LENGTH Display_3_CHAIN_LENGHT
#else
#define Display_3_CHAIN_LENGTH 1
#endif
#endif
#ifndef Display_3_Leds
#define Display_3_Leds 0
#endif
#ifndef Display_3_Radius
#define Display_3_Radius 0.0f
#endif

#ifndef Display_4_Name
#define Display_4_Name "Display 4"
#endif
#ifndef Display_4_CHAIN_LENGTH
#ifdef Display_4_CHAIN_LENGHT
#define Display_4_CHAIN_LENGTH Display_4_CHAIN_LENGHT
#else
#define Display_4_CHAIN_LENGTH 1
#endif
#endif
#ifndef Display_4_Leds
#define Display_4_Leds 0
#endif
#ifndef Display_4_Radius
#define Display_4_Radius 0.0f
#endif

#endif // DISPLAY_DEFAULTS_HPP
