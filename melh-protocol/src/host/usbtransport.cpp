// usbtransport.cpp
#include "melh/host/melh_usbtransport.hpp"
#include <cerrno>
#include <cstring>

namespace melh {
namespace host {

USBTransport::USBTransport(const std::string &devicePath)
    : devicePath(devicePath), devices(nullptr) {
  libusb_init(&usbContext);

  // Enumerate devices to find matching path
  ssize_t ret = libusb_get_device_list(usbContext, &devices);
  if (ret < 0 || !devices) {
    return;
  }

  for (int i = 0; devices[i]; i++) {
    libusb_device_descriptor desc;
    if (libusb_get_device_descriptor(devices[i], &desc) != 0) {
      continue;
    }

    // Check if this device matches the path
    if (matchesDevicePath(devicePath, devices[i])) {
      // Open device
      int ret = libusb_open(devices[i], &deviceHandle);
      if (ret != 0 || !deviceHandle) {
        continue;
      }

      // Claim interface
      int interface = 0;
      ret = libusb_claim_interface(deviceHandle, interface);
      if (ret != 0) {
        continue;
      }

      // Find bulk endpoints
      int in = findBulkEndpoint(devices[i], LIBUSB_ENDPOINT_IN);
      int out = findBulkEndpoint(devices[i], LIBUSB_ENDPOINT_OUT);

      if (in != -1 && out != -1) {
        bulkInEndpoint = in;
        bulkOutEndpoint = out;
        break;
      } else {
        continue;
      }
    }
  }
}

USBTransport::~USBTransport() {
  if (bulkInEndpoint != -1 && bulkOutEndpoint != -1 && deviceHandle) {
    libusb_release_interface(deviceHandle, 0);
  }
  if (deviceHandle) {
    libusb_close(deviceHandle);
  }

  // Free the device list - if we opened a device, unref=0 because open()
  // incremented ref count If we never opened anything, unref=1 to actually free
  int unref = (deviceHandle == nullptr) ? 1 : 0;
  if (devices) {
    libusb_free_device_list(devices, unref);
  }

  libusb_exit(usbContext);
}

bool USBTransport::send(const uint8_t *data, uint32_t size) {
  // Check if device handle is valid and endpoints are set
  if (!deviceHandle || bulkOutEndpoint == -1) {
    return false;
  }

  int transferred = 0;
  unsigned char *buffer = static_cast<unsigned char *>(malloc(size));
  if (buffer) {
    memcpy(buffer, data, size);

    if (libusb_bulk_transfer(deviceHandle, bulkOutEndpoint, buffer, size,
                             &transferred, 0) != 0) {
      free(buffer);
      return false;
    }
    free(buffer);
  }
  return true;
}

uint32_t USBTransport::recv(uint8_t *data, uint32_t size) {
  // Check if device handle is valid and endpoints are set
  if (!deviceHandle || bulkInEndpoint == -1) {
    return 0;
  }

  int transferred = 0;
  if (libusb_bulk_transfer(deviceHandle, bulkInEndpoint, data, size,
                           &transferred, 0) != 0) {
    return 0;
  }
  return static_cast<uint32_t>(transferred);
}

// Helper methods for device matching and endpoint finding
bool USBTransport::matchesDevicePath(const std::string &path,
                                     libusb_device *device) {
  libusb_device_descriptor desc;
  if (libusb_get_device_descriptor(device, &desc) != 0) {
    return false;
  }

  // Extract vendor and product IDs from path
  size_t vendorPos = path.find("vendor:");
  size_t productPos = path.find("product:");

  if (vendorPos != std::string::npos && productPos != std::string::npos) {
    std::string vendorStr =
        path.substr(vendorPos + 7, productPos - vendorPos - 7);
    std::string productStr = path.substr(productPos + 8);

    // Convert hex strings to integers
    unsigned int vendorId =
        static_cast<unsigned int>(strtoul(vendorStr.c_str(), nullptr, 16));
    unsigned int productId =
        static_cast<unsigned int>(strtoul(productStr.c_str(), nullptr, 16));

    // Compare with device descriptor
    return (desc.idVendor == vendorId && desc.idProduct == productId);
  }

  return false;
}

int USBTransport::findBulkEndpoint(libusb_device *device, int direction) {
  libusb_config_descriptor *config;
  if (libusb_get_active_config_descriptor(device, &config) != 0) {
    return -1;
  }

  for (int i = 0; i < config->bNumInterfaces; i++) {
    const struct libusb_interface *interface = &config->interface[i];

    // Use the first alternate setting
    const struct libusb_interface_descriptor *alt = &interface->altsetting[0];

    for (int j = 0; j < alt->bNumEndpoints; j++) {
      const struct libusb_endpoint_descriptor *endpoint = &alt->endpoint[j];

      // Check if it's a bulk endpoint using LIBUSB_ENDPOINT_TRANSFER_TYPE_BULK
      int isBulk = (endpoint->bmAttributes & 0x2) == 0x2;
      if (!isBulk) {
        continue;
      }

      // Check direction using the same mask logic as before
      int isOut = (endpoint->bEndpointAddress & LIBUSB_ENDPOINT_DIR_MASK) ==
                  LIBUSB_ENDPOINT_OUT;
      if (direction == LIBUSB_ENDPOINT_IN && !isOut) {
        return endpoint->bEndpointAddress;
      } else if (direction == LIBUSB_ENDPOINT_OUT && isOut) {
        return endpoint->bEndpointAddress;
      }
    }
  }

  libusb_free_config_descriptor(config);
  return -1;
}
} // namespace host
} // namespace melh
