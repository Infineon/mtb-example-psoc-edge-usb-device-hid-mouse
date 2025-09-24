/*******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for the USB HID Mouse Example
*              running in CM33 Non-secure Processing Environment (NSPE)
*              for ModusToolbox.
*
* Related Document: See README.md
*
*
********************************************************************************
* Copyright 2023-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/
#include <string.h>
#include "USB.h"
#include "USB_HID.h"
#include "retarget_io_init.h"

/*******************************************************************************
* Macros
********************************************************************************/
#define USB_CONFIG_DELAY_MS     (50u)
#define USB_WRITE_DELAY_MS      (10u)
#define MOUSE_STEP_SIZE_PLUS    ((int8_t) (20))
#define MOUSE_STEP_SIZE_MINUS   ((int8_t) (-20))
#define CURSOR_STEP_POS         (1u)
#define CURSOR_DELAY            (128u)
#define MOUSE_DATA_LEN          (3u)
#define VENDOR_ID               (0x058B)
#define PRODUCT_ID              (0x0283)
#define RESET_VAL               (0u)
#define DIV_BY_DLY              (0u)
#define USB_EP_INT              (1u)
#define USB_ENABLE_FLAGS        (0u)
#define LED_ON                  (1u)

/* The timeout value in microseconds used to wait for CM55 core to be booted */
#define CM55_BOOT_WAIT_TIME_USEC    (10U)

/* App boot address for CM55 project */
#define CM55_APP_BOOT_ADDR          (CYMEM_CM33_0_m55_nvm_START + \
                                        CYBSP_MCUBOOT_HEADER_SIZE)

/*******************************************************************************
* Information that are used during USB device enumeration
*******************************************************************************/
static const USB_DEVICE_INFO usb_dev_info = {
    /* VendorId */
    VENDOR_ID,

    /* ProductId */
    PRODUCT_ID,

    /* VendorName */
    "Infineon Technologies",
    
    /* ProductName */
    "HID mouse sample",         
    
    /* SerialNumber */
    "12345678"                       
};


/*******************************************************************************
* usb_hid_report
*  This report is generated according to HID spec and
*  HID Usage Tables specifications.
*******************************************************************************/
const U8 usb_hid_report[] = {
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_GENERIC_DESKTOP,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_MOUSE,
    USB_HID_MAIN_COLLECTION + 1,        USB_HID_COLLECTION_APPLICATION,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_POINTER,
    USB_HID_MAIN_COLLECTION + 1,        USB_HID_COLLECTION_PHYSICAL,
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_BUTTON,
    USB_HID_LOCAL_USAGE_MINIMUM + 1,    1,
    USB_HID_LOCAL_USAGE_MAXIMUM + 1,    3,
    USB_HID_GLOBAL_LOGICAL_MINIMUM + 1, 0,
    USB_HID_GLOBAL_LOGICAL_MAXIMUM + 1, 1,
    USB_HID_GLOBAL_REPORT_COUNT + 1,    3,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     1,
    USB_HID_MAIN_INPUT + 1,             USB_HID_VARIABLE,  /* 3 button bits */ 
    USB_HID_GLOBAL_REPORT_COUNT + 1,    1,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     5,
    USB_HID_MAIN_INPUT + 1,             USB_HID_CONSTANT,  /* 5 bit padding */ 
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_GENERIC_DESKTOP,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_X,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_Y,
    USB_HID_GLOBAL_LOGICAL_MINIMUM + 1, 129,
    USB_HID_GLOBAL_LOGICAL_MAXIMUM + 1, 127,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     8,
    USB_HID_GLOBAL_REPORT_COUNT + 1,    2,
    USB_HID_MAIN_INPUT + 1,             (USB_HID_VARIABLE | USB_HID_RELATIVE),
    USB_HID_MAIN_ENDCOLLECTION,
    USB_HID_MAIN_ENDCOLLECTION
};


/*******************************************************************************
* Global Variables
********************************************************************************/
static USB_HID_HANDLE usb_hid_context;


/*******************************************************************************
* Function Name: usb_add_hid 
*********************************************************************************    
* Summary
*  Add HID mouse class to USB stack
*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
static void usb_add_hid(void) {
    USB_HID_INIT_DATA init_data;
    USB_ADD_EP_INFO   ep_int_in;

    memset(&init_data, RESET_VAL, sizeof(init_data));
    memset(&ep_int_in, RESET_VAL, sizeof(ep_int_in));

    /* Flags not used */
    ep_int_in.Flags           = USB_ENABLE_FLAGS;
    
    /* IN direction (Device to Host) */                           
    ep_int_in.InDir           = USB_DIR_IN;                     
    
    /* Interval of 125 us (125 us * 1) */
    ep_int_in.Interval        = USB_EP_INT;                    
    
    /* Maximum packet size (64 for Interrupt) */
    ep_int_in.MaxPacketSize   = USB_HS_INT_MAX_PACKET_SIZE;

    /* Endpoint type - Interrupt */ 
    ep_int_in.TransferType    = USB_TRANSFER_TYPE_INT;         

    init_data.EPIn = USBD_AddEPEx(&ep_int_in, NULL, 0);
    init_data.pReport = usb_hid_report;
    init_data.NumBytesReport = sizeof(usb_hid_report);
    usb_hid_context = USBD_HID_Add(&init_data);
}


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for CM33 CPU NSPE.
*
*  1. It initializes the USB Device block
*  and enumerates as a HID mouse device.
*
*  2. It moves the cursor from left to right
*  and vice-versa indefinitely.
*
*
* Parameters:
*  void
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    uint32_t counter = 0;
    int8_t mouse_data[MOUSE_DATA_LEN];

    /* Initialize the device and board peripherals. */
    result = cybsp_init();

    /* Board initialization failed. Stop program execution. */
    if (CY_RSLT_SUCCESS != result)
    {
        handle_app_error();
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize retarget-io middleware */
    init_retarget_io();

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen. */
    printf("\x1b[2J\x1b[;H");

    printf("****************** "
           "PSOC Edge MCU: HID mouse using emUSB-device "
           "****************** \r\n\n");

    /* Enable CM55. */
    /* CM55_APP_BOOT_ADDR must be updated if CM55 memory layout is changed.*/
    Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC);

    /* Initializes the USB stack */
    USBD_Init();
    
    /* Endpoint Initialization for HID class */
    usb_add_hid();

    /* Set device info used in enumeration */
    USBD_SetDeviceInfo(&usb_dev_info);
    
    /* Start the USB stack */
    USBD_Start();

    /* Turning the LED on to indicate device is active */
    Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, LED_ON);

    for (;;)
    {
        /* Wait for configuration */ 
        while (USB_STAT_CONFIGURED != (USBD_GetState() & (USB_STAT_CONFIGURED | USB_STAT_SUSPENDED))) 
        {
            Cy_SysLib_Delay(USB_CONFIG_DELAY_MS);
        }
        
        counter++;

        memset(mouse_data, RESET_VAL, MOUSE_DATA_LEN);
      
        if(DIV_BY_DLY == (counter % CURSOR_DELAY))
        {
            /* Shift left*/
            mouse_data[CURSOR_STEP_POS] = MOUSE_STEP_SIZE_PLUS;   
        }

        if(DIV_BY_DLY == (counter % (2*CURSOR_DELAY)))
        {
            /* Shift right*/
            mouse_data[CURSOR_STEP_POS] = MOUSE_STEP_SIZE_MINUS;  
        }

        /* Write data to host*/
        USBD_HID_Write(usb_hid_context, &mouse_data[0], MOUSE_DATA_LEN, 0);      
      
        Cy_SysLib_Delay(USB_WRITE_DELAY_MS);
                    
    }
}

/* [] END OF FILE */