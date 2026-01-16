#include <stdio.h>
#include "pico/stdlib.h"

#include "bsp/board_api.h"
#include "tusb.h"

#define DEBUG 1

int main() {
	stdio_init_all();
	board_init();
	tud_init(0);
	if (board_init_after_tusb)
		board_init_after_tusb();

	gpio_init(28);
	gpio_set_dir(28, false);
	gpio_init(25);
	gpio_set_dir(25, true);

	bool old = false;
	bool state = false;
	while (true) {
		tud_task();
		if (!tud_mounted)
			continue;
		state = gpio_get(28);
		if (state != old) {
			old = state;
			uint8_t rep[1];
			rep[0] = 0;
			if (state)
				rep[0] |= 0b00000001;
			if (tud_hid_ready()) {
				tud_hid_report(1, &rep, 1);
			}
		}
	}
}

const uint8_t hid_report_desc[] = {
		0x05, 0x01,	 // Usage Page (Generic Desktop),
		0x09, 0x06,	 // Usage (Keyboard),
		0xA1, 0x01,	 // Collection (Application),

		// bitmap of keys
		0x85, 1,		 //   Report ID (1),
		0x95, 3,		 //   Report Count (),
		0x75, 1,		 //   Report Size (1),
		0x15, 0,		 //   Logical Minimum (0),
		0x25, 1,		 //   Logical Maximum(1),
		0x05, 0x07,	 //   Usage Page (Key Codes),
		0x19, 0x04,	 //   Usage Minimum (0),
		0x29, 0x06,	 //   Usage Maximum (),
		0x81, 0x02,	 //   Input (Data, Variable, Absolute),
		// padding
		0x95, 5,		 //   Report Count (),
		0x75, 1,		 //   Report Size (1),
		0x81, 0x01,	 //   Input (Constant),

		// array of keys
		0x85, 2,		 //   Report ID (2),
		0x95, 1,		 //   Report Count,
		0x75, 8,		 //   Report Size,
		0x15, 0x00,	 //   Logical Minimum (0),
		0x25, 0xFF,	 //   Logical Maximum(1),
		0x05, 0x07,	 //   Usage Page (Key Codes),
		0x19, 0x04,	 //   Usage Minimum (0),
		0x29, 0x73,	 //   Usage Maximum (),
		0x81, 0x00,	 //   Input (Data, Array, Absolute),

		// End Collection
		0xc0	//
};

const tusb_desc_device_t device_desc = {
		.bLength = sizeof(tusb_desc_device_t),
		.bDescriptorType = 1,
		.bcdUSB = 0x0200,

		.bDeviceClass = 0x00,
		.bDeviceSubClass = 0x00,
		.bDeviceProtocol = 0x00,
		.bMaxPacketSize0 = 64,

		.idVendor = 0xCafe,
		.idProduct = 1,
		.bcdDevice = 0x0100,
		.iManufacturer = 1,
		.iProduct = 1,
		.iSerialNumber = 0,

		.bNumConfigurations = 1,
};

typedef struct {
	tusb_desc_configuration_t config;
	tusb_desc_interface_t interface1;
	tusb_hid_descriptor_hid_t hid;
	tusb_desc_endpoint_t endpoints;
} full_config_desc_t;
const tusb_desc_configuration_t config_desc = {
		.bLength = sizeof(tusb_desc_configuration_t),
		.bDescriptorType = 2,
		.wTotalLength = sizeof(full_config_desc_t),

		.bNumInterfaces = 1,
		.bConfigurationValue = 1,
		.iConfiguration = 1,
		.bmAttributes = 0b10000000,
		.bMaxPower = 100,	 // 電流値、後で調整
};
const tusb_desc_interface_t interface_desc = {
		.bLength = sizeof(tusb_desc_interface_t),
		.bDescriptorType = 4,
		.bInterfaceNumber = 0,
		.bAlternateSetting = 0,
		.bNumEndpoints = 1,
		.bInterfaceClass = 0x03,
		.bInterfaceSubClass = 0,
		.bInterfaceProtocol = 0,
		.iInterface = 0,
};
const tusb_hid_descriptor_hid_t hid_desc = {
		.bLength = sizeof(tusb_hid_descriptor_hid_t),
		.bDescriptorType = 0x21,
		.bcdHID = 0x0111,
		.bCountryCode = 0,
		.bNumDescriptors = 1,
		.bReportType = 0x22,
		.wReportLength = sizeof(hid_report_desc),
};
const tusb_desc_endpoint_t endpoint_desc = {
		.bLength = sizeof(tusb_desc_endpoint_t),
		.bDescriptorType = 5,
		.bEndpointAddress = 0b10000001,
		.bmAttributes = 0b00000011,
		.wMaxPacketSize = 64,
		.bInterval = 1,
};
const full_config_desc_t full_config_desc = {
		.config = config_desc,
		.interface1 = interface_desc,
		.hid = hid_desc,
		.endpoints = endpoint_desc,
};

const uint16_t string_desc_lang[] = {4 | (3 << 8), 0x411};
const uint16_t string_desc_product[] = {16 | (3 << 8), 'R', 'a', 's', 'p', 'i', 'c', 'o'};

uint8_t const* tud_descriptor_device_cb(void) {
	return (uint8_t const*)&device_desc;
}
uint8_t const* tud_descriptor_configuration_cb(uint8_t index) {
	return (uint8_t const*)&full_config_desc;
}
uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
	switch (index) {
		case 0:
			return string_desc_lang;
		case 1:
			return string_desc_product;
		default:
			return NULL;
	}
}

uint8_t const* tud_hid_descriptor_report_cb(uint8_t instance) {
	return hid_report_desc;
}
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
#if DEBUG
	printf("get report cb called");
	gpio_put(25, 1);
#endif
	return 0;
}
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {
	return;
}

// void tud_mount_cb(void) {
// 	printf("USB mounted\n");
// }
// void tud_umount_cb(void) {
// 	printf("USB unmounted\n");
// }