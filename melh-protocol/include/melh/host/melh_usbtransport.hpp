// melh_usbtransport.hpp
#ifndef MELH_USBTRANSPORT_HPP
#define MELH_USBTRANSPORT_HPP

#include "melh/common/melh_transport.hpp"
#include <libusb.h>
#include <string>

namespace melh {
namespace host {
class USBTransport : public common::Transport {
public:
  USBTransport(const std::string &devicePath);
  virtual ~USBTransport();

  bool send(const uint8_t *data, uint32_t len) override;
  uint32_t recv(uint8_t *data, uint32_t len) override;

private:
  libusb_context *usbContext;
  libusb_device_handle *deviceHandle;
  int bulkInEndpoint;
  int bulkOutEndpoint;
  std::string devicePath;
  libusb_device **devices = nullptr;

  static bool matchesDevicePath(const std::string &path, libusb_device *device);
  static int findBulkEndpoint(libusb_device *device, int direction);
};
} // namespace host
} // namespace melh

#endif // MELH_USBTRANSPORT_HPP