[Click here](../README.md) to view the README.

## Design and implementation

The design of this application is minimalistic to get started with code examples on PSOC&trade; Edge MCU devices. All PSOC&trade; Edge E84 MCU applications have a dual-CPU three-project structure to develop code for the CM33 and CM55 cores. The CM33 core has two separate projects for the secure processing environment (SPE) and non-secure processing environment (NSPE). A project folder consists of various subfolders, each denoting a specific aspect of the project. The three project folders are as follows:

**Table 1. Application projects**

Project | Description
--------|------------------------
*proj_cm33_s* | Project for CM33 secure processing environment (SPE)
*proj_cm33_ns* | Project for CM33 non-secure processing environment (NSPE)
*proj_cm55* | CM55 project

<br>

In this code example, at device reset, the secure boot process starts from the ROM boot with the secure enclave (SE) as the root of trust (RoT). From the secure enclave, the boot flow is passed on to the system CPU subsystem where the secure CM33 application starts. After all necessary secure configurations, the flow is passed on to the non-secure CM33 application. Resource initialization for this example is performed by this CM33 non-secure project. It configures the system clocks, pins, clock to peripheral connections, and other platform resources. It then enables the CM55 core using the `Cy_SysEnableCM55()` function and the CM55 core is subsequently put to DeepSleep mode.

In the main firmware routine, the USB device block is configured to use the HID Device Class. After enumeration, the device sends a packet to the host every 10 milliseconds. Each packet contains three bytes. The first byte defines the mouse button states. The second and third bytes define the X and Y increments to move the mouse cursor. In this example, only the second byte is used to move the cursor horizontally.

The *main.c* file of CM33 NSPE contains the following definitions:

Definition | Description
------------|----------
`usb_device_info` | Device information that is used during enumeration
`usb_hid_report` | Report generated according to [HID spec](https://www.usb.org/sites/default/files/hid1_11.pdf) and [HID Usage Tables](https://www.usb.org/sites/default/files/hut1_3_0.pdf) specifications
`void usb_add_hid(void)`| Function with endpoint configurations for HID mouse class

<br>

**Figure 1. Firmware flowchart**

![flowchart](../images/hid-mouse-firmware-flow.png)