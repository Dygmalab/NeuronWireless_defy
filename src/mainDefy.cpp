/*
 * mainDefy.cpp -- Main entry point of the firmware
 *
 * About softdevice:
 *   -BLE module needs s140_nrf52_7.2.0_softdevice.hex to work.
 *    The generated .hex does not contain the softdevice, you must flash it together with this firmware.
 *
 * Copyright (C) 2020  Dygma Lab S.L.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifdef __cplusplus
extern "C"
{
#endif

//#include "nrf_fstorage.h"
#include "nrf_sdm.h"
#include "nrf_gpio.h"

//// UART debug log
//#include "nrf_log.h"
//#include "nrf_log_ctrl.h"
//#include "nrf_log_default_backends.h"

#ifdef __cplusplus
}
#endif
#include "Arduino.h"
#include "Watchdog_timer.h"
#include "common.h"

// Kaleidoscope
//#include "Kaleidoscope-Colormap.h"
//#include "Kaleidoscope-DynamicMacros.h"
#include "Kaleidoscope-KeyRoleManager.h"
//#include "Kaleidoscope-EEPROM-Keymap.h"
//#include "Kaleidoscope-FocusSerial.h"
//#include "Kaleidoscope-IdleLEDsDefy.h"
//#include "Kaleidoscope-LayerFocus.h"
//#include "Kaleidoscope-LEDControl.h"
//#include "Kaleidoscope-MagicCombo.h"
//#include "Kaleidoscope-MouseKeys.h"
//#include "Kaleidoscope-USB-Quirks.h"
//#include "Kaleidoscope.h"
//// #include "RaiseIdleLEDs.h"
//
//#include "kaleidoscope/device/dygma/keyboardManager/universalModules/Focus.h"

// Support for host power management (suspend & wakeup)
#include "Kaleidoscope-HostPowerManagement.h"

//#include "Kaleidoscope-OneShot.h"
//#include "Kaleidoscope-Qukeys.h"
//
//// #include "LED-CapsLockLight.h"

// LED effects
//#include "LED-Palette-Theme-Defy.h"
//#include "LEDEffect-BatteryStatus-Defy.h"
//#include "LEDEffect-Bluetooth-Pairing-Defy.h"
//#include "LEDEffect-Breathe-Defy.h"
//#include "LEDEffect-Rainbow-Defy.h"
//#include "LEDEffect-SolidColor-Defy.h"
//#include "LEDEffect-Stalker-Defy.h"

//#include "Battery.h"
//#include "Ble_composite_dev.h"
//#include "Ble_manager.h"
#include "Communications.h"
#include "FirmwareVersion.h"
//#include "Radio_manager.h"
//#include "Upgrade.h"
#include "rf_host_device_api.h"
//#include <Adafruit_TinyUSB.h>


#include "keyboard_api.h"
#include "AutoshiftDygma.h"
#include "Battery.h"
#include "Ble_manager.h"
#include "CapsWordDygma.h"
#include "CombosDygma.h"
#include "Config_manager.h"
#include "DefaultLayerDygma.h"
#include "DynamicMacrosDygma.h"
#include "Kbd_manager.h"
#include "LEDDevice-Remote.h"
#include "LEDManager.h"
#include "LEDPaletteRGBW.h"
#include "OverlayProcessing.h"
#include "Radio_manager.h"
#include "Upgrade.h"

#if !COMPILE_FOR_NEURON_2_HARDWARE_V1_0 && !COMPILE_FOR_NEURON_2_HARDWARE_V1_1
#warning "<<<<<<<<< The project is not being built for production >>>>>>>>>"
#endif

Watchdog_timer watchdog_timer;

/*****************************************************/
/*                    LED Manager                    */
/*****************************************************/

/* LED Palette */
static class LEDPaletteRGBW LEDPaletteRGBW;

/* LED Device List */
static LEDDeviceRemote LEDDeviceLeftBL( LEDDevice::LED_DEVICE_TYPE_LEFT_BL, APP_LEDS_BL_LEFT_CNT );
static LEDDeviceRemote LEDDeviceLeftUG( LEDDevice::LED_DEVICE_TYPE_LEFT_UG, APP_LEDS_UG_LEFT_CNT );
static LEDDeviceRemote LEDDeviceRightBL( LEDDevice::LED_DEVICE_TYPE_RIGHT_BL, APP_LEDS_BL_RIGHT_CNT );
static LEDDeviceRemote LEDDeviceRightUG( LEDDevice::LED_DEVICE_TYPE_RIGHT_UG, APP_LEDS_UG_RIGHT_CNT );
static LEDDevice       LEDDeviceNeuron( LEDDevice::LED_DEVICE_TYPE_NEURON, APP_LEDS_NEURON_CNT );

static LEDDevice_list_t LEDDevice_list =
{
    &LEDDeviceLeftBL, &LEDDeviceRightBL, &LEDDeviceLeftUG, &LEDDeviceRightUG, &LEDDeviceNeuron
};

/*lint -save -e14 */
void app_error_fault_handler(uint32_t id, uint32_t pc, uint32_t info)  // On assert, the system can only recover with a reset.
{
    watchdog_timer.reset();
    NRF_BREAKPOINT_COND;

#ifndef DEBUG
    NRF_LOG_ERROR("Fatal error");
#else
    switch (id)
    {
#ifdef SOFTDEVICE_PRESENT
        case NRF_FAULT_ID_SD_ASSERT:
        {
            NRF_LOG_ERROR("SOFTDEVICE: ASSERTION FAILED");
        }
        break;

        case NRF_FAULT_ID_APP_MEMACC:
        {
            NRF_LOG_ERROR("SOFTDEVICE: INVALID MEMORY ACCESS");
        }
        break;
#endif
        case NRF_FAULT_ID_SDK_ASSERT:
        {
            assert_info_t *p_info = (assert_info_t *)info;
            NRF_LOG_ERROR("ASSERTION FAILED at %s:%u", p_info->p_file_name, p_info->line_num);
        }
        break;

        case NRF_FAULT_ID_SDK_ERROR:
        {
            error_info_t *p_info = (error_info_t *)info;
            NRF_LOG_ERROR("ERROR %u [%s] at %s:%u\r\nPC at: 0x%08x", p_info->err_code, nrf_strerror_get(p_info->err_code), p_info->p_file_name, p_info->line_num,
                          pc);
            NRF_LOG_ERROR("End of error report");
        }
        break;

        default:
        {
            NRF_LOG_ERROR("UNKNOWN FAULT at 0x%08X", pc);
        }
        break;
    }
#endif

    NRF_LOG_FINAL_FLUSH();

    __disable_irq();

#ifndef DEBUG
    NRF_LOG_WARNING("<< Soft reset >>");
    NRF_LOG_FINAL_FLUSH();
    NVIC_SystemReset();  // Soft reset MCU.
#else
    app_error_save_and_stop(id, pc, info);
#endif // DEBUG
}
/*lint -restore */

namespace std
{
    void __throw_out_of_range_fmt(const char *, ...)
    {
        while (1);
    };
}

namespace std
{
    void __throw_bad_function_call()
    {
        while (1);
    };
}

namespace std
{
    void __throw_length_error(char const *)
    {
        while (1);
    };
}

namespace std
{
    void __throw_bad_alloc()
    {
        while (1);
    };
}

/** toggleLedsOnSuspendResume toggles the LEDs off when the host goes to sleep,
 * and turns them back on when it wakes up.
 */
void toggleLedsOnSuspendResume(kaleidoscope::plugin::HostPowerManagement::Event event)
{
    switch (event)
    {
        case kaleidoscope::plugin::HostPowerManagement::Suspend:
            LEDManager.leds_disable();
            break;
        case kaleidoscope::plugin::HostPowerManagement::Resume:
            LEDManager.leds_enable();
            break;
        case kaleidoscope::plugin::HostPowerManagement::Sleep:
            break;
    }
}

/** hostPowerManagementEventHandler dispatches power management events (suspend,
 * resume, and sleep) to other functions that perform action based on these
 * events.
 */
void hostPowerManagementEventHandler(kaleidoscope::plugin::HostPowerManagement::Event event)
{
    toggleLedsOnSuspendResume(event);
}

/*****************************************************************************************************/
/* MAGIC COMBOS: Old code which has been used for switch between NKRO and 6KRO because some older
 *               computers were not compatible with NKRO on low level (bios). We are trying to remove
 *               this switch but we keep it here for some time to see if anybody complains.
 *               (Commented in Nov 2025) */
/*****************************************************************************************************/

//enum
//{
//    COMBO_TOGGLE_NKRO_MODE
//};
//
//static uint32_t protocol_toggle_start = 0;
//
//static void toggleKeyboardProtocol(uint8_t combo_index)
//{
//    USBQuirks.toggleKeyboardProtocol();
//    protocol_toggle_start = Kaleidoscope.millisAtCycleStart();
//}
//
//static void protocolBreathe()
//{
//    if (Kaleidoscope.hasTimeExpired(protocol_toggle_start, uint16_t(10000)))
//    {
//        protocol_toggle_start = 0;
//    }
//
//    if (protocol_toggle_start == 0) return;
//
//    uint8_t hue = 120;
//    if (Kaleidoscope.hid().keyboard().getProtocol() == HID_BOOT_PROTOCOL)
//    {
//        hue = 0;
//    }
//
//    cRGB color = breath_compute(hue);
//    ::LEDControl.setCrgbAt(KeyAddr(4, 0), color);
//    ::LEDControl.setCrgbAt(KeyAddr(3, 0), color);
//    ::LEDControl.setCrgbAt(KeyAddr(4, 2), color);
//    ::LEDControl.setCrgbAt(KeyAddr(0, 6), color);
//    ::LEDControl.syncLeds();
//}
//
//USE_MAGIC_COMBOS(
//{.action = toggleKeyboardProtocol,
//// Left Ctrl + Left Shift + Left Alt + 6
//.keys = {R4C0, R3C0, R4C2, R0C6}}
//);

static void gpio_output_voltage_setup(void);
static void init_gpio(void);
void yield(void);

static result_t LEDManager_init(void)
{
    result_t result = RESULT_ERR;
    LEDManager::LEDManager_init_config_t config;

    config.p_LEDPalette = &LEDPaletteRGBW;
    config.p_LEDDevice_list = &LEDDevice_list;

    result = LEDManager.init( config );
    ASSERT_DYGMA( result == RESULT_OK, "LEDManager.init failed!" );

    return result;
}

static result_t _kbdapi_init( void )
{
    result_t result = RESULT_ERR;
    kbdapi_config_t config;

    config.kbdpwrif.sleep_postpone_fn = mcu_sleep_postpone;

    config.kbdtimif.get_system_ms_fn = timer_counter_get_millis;
    config.kbdtimif.set_ms_fn = timer_set_ms;
    config.kbdtimif.check_fn = timer_check;

    result = kbdapi_init( &config );
    EXIT_IF_ERR( result, "kbdapi_init failed!" );

_EXIT:
    return result;
}

void setup(void)
{
    result_t result;

    // RF Host library
    rfhdev_api_init();

    // GPIO
    gpio_output_voltage_setup();
    init_gpio();

    watchdog_timer.init();
    watchdog_timer.reset();

#if ENABLE_UART_DEBUG_LOG
    NRF_LOG_INIT(NULL);
    NRF_LOG_DEFAULT_BACKENDS_INIT();
#endif
    NRF_LOG_INFO("< N2 Defy nRF52833 >");
    NRF_LOG_INFO("Initializing...");
    NRF_LOG_FLUSH();

    // Initialize the System Configuration
    result = ConfigManager.init();
    ASSERT_DYGMA( result == RESULT_OK, "ConfigManager.init failed" );

    // Keyboard
    result = _kbdapi_init();
    ASSERT_DYGMA( result == RESULT_OK, "_kbdapi_init failed!" );

    // Communications
    Communications.init();

    // Keyboard manager
    result = kbdManager.init();
    ASSERT_DYGMA( result == RESULT_OK, "Kbd_manager.init failed!" );

    // Firmware version
    result = FirmwareVersion.init();
    ASSERT_DYGMA( result == RESULT_OK, "FirmwareVersion.init failed!" );

    // Battery
    result = Battery.init();
    ASSERT_DYGMA( result == RESULT_OK, "Battery.init failed!" );

    // BLE
    result = BleManager.init();
    ASSERT_DYGMA( result == RESULT_OK, "BleManager.init failed!" );

    // Radio
    result = RadioManager.init();
    ASSERT_DYGMA( result == RESULT_OK, "RadioManager.init failed!" );

    // Keyscanner Upgrade module
    result = Upgrade.init();
    ASSERT_DYGMA( result == RESULT_OK, "Upgrade.init failed!" );

    // Overlay keys and layer notifications to Dygma-Lens over Raw HID.
    // Must be registered before the LED Manager: the kbdif manager stops at the
    // first interface that consumes an event, and the LED Manager consumes the
    // layer change.
    result = OverlayProcessing.init();
    ASSERT_DYGMA( result == RESULT_OK, "OverlayProcessing.init failed!" );

    // LED Manager
    result = LEDManager_init();
    ASSERT_DYGMA( result == RESULT_OK, "LEDManager_init failed!" );

    //SuperkeysHandler.setup(); // Initialize the SuperkeysHandler plugin.
    keyRoleManager.setup_superkeys();   // Initialize the keyRoleManager plugin.
    DynamicMacros.reserve_storage();

    // The configuration memory is allocated in request order, so the blocks added after the first
    // dynamic-allocation release must stay last to keep the layout of the already saved images.
    Autoshift.reserve_storage();
    CapsWordTrigger.reserve_storage();
    Combos.reserve_storage();
    DefaultLayer.reserve_storage();

    // Keep the HID begin after the Kaleidoscope setup.
    HID().begin();

    UNUSED( result );
}

void loop()
{
    watchdog_timer.reset();

    // Execute Kaleidoscope.
    Kaleidoscope.loop();
    Communications.run();
    BleManager.run();
    Battery.run();
    Upgrade.run();
    OverlayProcessing.run();
//    protocolBreathe();    /* (Commented in Nov 2025) See the note above */

    LEDManager.run();
    ConfigManager.run();

    NRF_LOG_PROCESS(); // Process deferred logs (send it to the host computer via UART).

    /* Control the sleep mode here */
    /* We need a way of deciding on when we can go to sleep mode and when we should continue. */
    /* When we have such process, we need to add it to the rf_glue.c mcu_sleep_postpone( ) */
    // mcu_sleep_control( );

    // Even if we miss an event enabling USB, USB event would wake us up.
    //__WFE();
    // Clear SEV flag if CPU was woken up by event.
    //__SEV();
    //__WFE();
}


static void gpio_output_voltage_setup(void)
{
    // Configure UICR_REGOUT0 register only if it is set to default value.
    if ((NRF_UICR->REGOUT0 & UICR_REGOUT0_VOUT_Msk) != (UICR_REGOUT0_VOUT_3V3 << UICR_REGOUT0_VOUT_Pos))
    {
        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);

        NRF_UICR->REGOUT0 = (NRF_UICR->REGOUT0 & ~((uint32_t)UICR_REGOUT0_VOUT_Msk)) |
                            (UICR_REGOUT0_VOUT_3V3 << UICR_REGOUT0_VOUT_Pos);

        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);

        // System reset is needed to update UICR registers.
        NVIC_SystemReset();  // Soft reset MCU.
        NRF_UICR->REGOUT0;
    }
}

static void init_gpio(void)
{
    // Configure pins as Inputs
    nrf_gpio_cfg_input(BTN_RESET, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BTN_BOOT, NRF_GPIO_PIN_PULLUP);

    nrf_gpio_cfg_output(BSP_GPIO_nRST1);
    nrf_gpio_cfg_output(BSP_GPIO_nRST2);

    nrf_gpio_pin_write(BSP_GPIO_nRST1, 0);
    nrf_gpio_pin_write(BSP_GPIO_nRST2, 0);

/* Only for DEBUG */
#if (COMPILE_FOR_DEBUG_BOARD_HARDWARE_V1_0 | COMPILE_FOR_DEBUG_BOARD_HARDWARE_V1_1)
    // Configure pins as Inputs
    nrf_gpio_cfg_input(BTN1, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BTN2, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BTN3, NRF_GPIO_PIN_PULLUP);

    // Configure pins as Outputs
    nrf_gpio_cfg_output(LED1);
    nrf_gpio_cfg_output(LED2);
    nrf_gpio_cfg_output(LED3);
    nrf_gpio_cfg_output(LED8);
#endif
}

// Lest implement the reset_mcu so that if we have something to write to the flash is goin to wait for the procedure to finish.
void reset_mcu(void)
{
    watchdog_timer.reset();

    sd_softdevice_disable();  // Disable SD.

    // Disable all interrupts
    NVIC->ICER[0] = 0xFFFFFFFF;
    NVIC->ICPR[0] = 0xFFFFFFFF;
#if (defined(__NRF_NVIC_ISER_COUNT) && (__NRF_NVIC_ISER_COUNT == 2))
    NVIC->ICER[1] = 0xFFFFFFFF;
    NVIC->ICPR[1] = 0xFFFFFFFF;
#endif

    NRF_LOG_WARNING("<< Soft reset >>");
    NRF_LOG_FINAL_FLUSH();
    NVIC_SystemReset();  // Soft reset MCU.

    // maybe yield ?
    while (1)
    {
        yield();
    }
}


void yield(void)
{
    watchdog_timer.reset();

#ifdef USE_TINYUSB
    TinyUSB_Device_FlushCDC();
#endif

    if(BleManager.is_connected())
    {
        RawHID.flush();
    }

    //FreeRTOS yield to other tasks
#ifdef USE_TINYUSB
    HID().SendLastReport();
    TinyUSB_Device_Task();
#endif

    /*
     * The BleManager.run() is still needed to be run in the yield function due to the modules like "Macros" still using blocking
     * delays which internally call the yield for their proper functionality
     */
    if( FirmwareVersion.keyboard_is_wireless() == true && BleManager.is_enabled() == true )
    {
        BleManager.run();
    }
}

/************************************************************************/
/*                     KBD Low Level Glue Functions                     */
/************************************************************************/

bool_t kbd_glue_left_wired_connected( void )
{
    return nrf_gpio_pin_read( BSP_GPIO_nRST2 );
}

bool_t kbd_glue_right_wired_connected( void )
{
    return nrf_gpio_pin_read( BSP_GPIO_nRST1 );
}

void kbd_glue_side_power_left_set( bool_t power )
{
    if (power == true)
    {
        nrf_gpio_cfg_input(BSP_GPIO_nRST2, NRF_GPIO_PIN_NOPULL);
    }
    else
    {
        nrf_gpio_cfg_output(BSP_GPIO_nRST2);
        nrf_gpio_pin_write(BSP_GPIO_nRST2, 0);
    }
}

void kbd_glue_side_power_right_set( bool_t power )
{
    if (power == true)
    {
        nrf_gpio_cfg_input(BSP_GPIO_nRST1, NRF_GPIO_PIN_NOPULL);
    }
    else
    {
        nrf_gpio_cfg_output(BSP_GPIO_nRST1);
        nrf_gpio_pin_write(BSP_GPIO_nRST1, 0);
    }
}

void kbd_glue_status_leds_init( void )
{
    /* NOTE: We currently do not use the status leds to save battery power */
//    status_leds.init();
//    status_leds.static_green(NEURON_LED_BRIGHTNESS);
}
