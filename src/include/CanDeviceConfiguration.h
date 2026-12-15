#ifndef SRC_INCLUDE_CANDEVICECONFIGURATION_H_
#define SRC_INCLUDE_CANDEVICECONFIGURATION_H_

#include <cstdint>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

/**
 * @brief Configuration structure for a CanDevice.
 *
 * This structure holds the configuration details for a CAN device. It supports
 * different configurations for various types of CAN devices, such as SocketCAN
 * and Anagate. Some configuration parameters are optional and may be ignored
 * depending on the type of CAN device being used.
 */
struct CanDeviceConfiguration {
  /**
   * @brief Builds a configuration from a map of string parameters, where
   * each key must be the name of one of the parameters below.
   *
   * @param parameters The configuration parameters, indexed by name.
   * @return The parsed configuration.
   * @throws std::invalid_argument if a key is not a configuration parameter or
   * if a value cannot be converted to the type of its parameter.
   */
  static CanDeviceConfiguration from_map(
      const std::map<std::string, std::string>& parameters);

  /**
   * @brief The name of the CAN bus.
   *
   * This parameter is required and used for SocketCAN devices. It is ignored
   * for Anagate devices.
   */
  std::optional<std::string> bus_name;

  /**
   * @brief The port number of the CAN bus.
   *
   * This parameter is required for Anagate devices. It is ignored for SocketCAN
   * devices.
   */
  std::optional<uint32_t> bus_number;

  /**
   * @brief The host address for the CAN device.
   *
   * This parameter is required for Anagate devices. It is ignored for SocketCAN
   * devices.
   */
  std::optional<std::string> host;

  /**
   * @brief The bitrate of the CAN bus.
   *
   * This parameter is optional for both Anagate and SocketCAN devices. It
   * specifies the communication speed of the CAN bus. If not provided, the
   * value of the device is kept.
   */
  std::optional<uint32_t> bitrate;

  /**
   * @brief Enable or disable termination on the CAN bus.
   *
   * This optional parameter is used for Anagate devices to enable or disable
   * termination on the CAN bus. It is ignored for SocketCAN devices. If unset,
   * it won't modify existing termination mode.
   */
  std::optional<bool> enable_termination;

  /**
   * @brief Enable or disable high speed mode on the CAN bus.
   *
   * This optional parameter is used for Anagate devices to enable or disable
   * the high speed mode on the CAN bus. It is ignored for SocketCAN devices.
   * The high speed mode supresses the acknowledgment of sent messages, reducing
   * the load of the Anagate device. If unset, it won't modify existing high
   * speed mode.
   */
  std::optional<bool> high_speed;

  /**
   * @brief The timeout value for CAN operations.
   *
   * This parameter is optional for both Anagate and SocketCAN devices. For
   * Anagate devices, it defaults to 6000 milliseconds. For SocketCAN devices,
   * it specifies the restart-ms value and it defaults to 0.
   */
  std::optional<uint32_t> timeout;

  /**
   * @brief The timeout value for CAN operations.
   *
   * This parameter is optional and only has effect for SocketCAN devices.
   * It is used to specify if we are using a real CAN or a virtual CAN, defaults
   * to false.
   */
  std::optional<bool> vcan;

  /**
   * @brief The sent acknowledgement flag for Anagate.
   *
   * This parameter is optional for Anagate and it defaults to false.
   * If turned on, the Anagate API waits for the message to be acknowledge
   * by the device before ending the call. By default the message is only sent.
   */
  std::optional<uint32_t> sent_acknowledgement;

  /**
   * @brief The operating mode of the CAN bus.
   *
   * This parameter is optional and only has effect for Anagate devices. It
   * defaults to 0 if unset. The accepted values are:
   * - 0 = default mode.
   * - 1 = loop back mode: no telegrams are sent via the CAN bus, they are
   *   instead received as if they had been transmitted over CAN by a
   *   different CAN device.
   * - 2 = listen mode: the device operates as a passive bus partner, meaning
   *   no telegrams are sent to the CAN bus (nor ACKs for incoming telegrams).
   * - 3 = offline mode: no telegrams are sent or received on the CAN bus.
   */
  std::optional<uint32_t> operating_mode;

  /**
   * @brief Skips the sending of frames.
   *
   * This parameter is optional, works for every vendor and defaults to false.
   * If turned on, send() does not send the frame to the device, but it still
   * returns success. The skip is only logged, at debug level. Unlike the
   * operating_mode listen mode, the device is still configured and
   * acknowledges incoming frames as usual.
   */
  std::optional<bool> skip_send;

  std::string to_string() const noexcept;

  /**
   * @brief The name and value of every parameter that was provided.
   */
  std::vector<std::pair<std::string, std::string>> set_parameters()
      const noexcept;
};

std::ostream& operator<<(std::ostream& os,
                         const CanDeviceConfiguration& config) noexcept;

/**
 * @brief A pointer to one of CanDeviceConfiguration's members
 */
using Member =
    std::variant<std::optional<std::string> CanDeviceConfiguration::*,
                 std::optional<uint32_t> CanDeviceConfiguration::*,
                 std::optional<bool> CanDeviceConfiguration::*>;

/**
 * @brief Describes a single configuration parameter
 */
struct FieldDescriptor {
  std::string name;
  Member member;
};

/**
 * @brief Unique list defining the configuration fields
 */
inline const std::vector<FieldDescriptor>& fields() {
  static const std::vector<FieldDescriptor> kFields = {
      {"bus_name", &CanDeviceConfiguration::bus_name},
      {"bus_number", &CanDeviceConfiguration::bus_number},
      {"host", &CanDeviceConfiguration::host},
      {"bitrate", &CanDeviceConfiguration::bitrate},
      {"enable_termination", &CanDeviceConfiguration::enable_termination},
      {"high_speed", &CanDeviceConfiguration::high_speed},
      {"timeout", &CanDeviceConfiguration::timeout},
      {"vcan", &CanDeviceConfiguration::vcan},
      {"sent_acknowledgement", &CanDeviceConfiguration::sent_acknowledgement},
      {"operating_mode", &CanDeviceConfiguration::operating_mode},
      {"skip_send", &CanDeviceConfiguration::skip_send},
  };
  return kFields;
}

#endif  // SRC_INCLUDE_CANDEVICECONFIGURATION_H_
