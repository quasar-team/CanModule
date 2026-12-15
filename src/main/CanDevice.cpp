#include "CanDevice.h"

#include <algorithm>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "CanLogIt.h"
#include "CanVendorAnagate.h"
#include "CanVendorLoopback.h"

#ifndef _WIN32
#include "CanVendorSocketCan.h"
#include "CanVendorSocketCanSystec.h"
#endif

void CanDevice::warn_ignored_parameters(
    std::string_view vendor, const CanDeviceConfiguration& config,
    const std::set<std::string>& accepted_parameters) noexcept {
  for (const auto& [name, value] : config.set_parameters()) {
    if (accepted_parameters.count(name) == 0) {
      LOG(Log::WRN, CanLogIt::h())
          << "Ignoring configuration parameter " << name << "=" << value
          << ": it is not accepted by vendor " << vendor;
    }
  }
}

/**
 * @brief Opens the CAN device for communication.
 *
 * This function initializes and opens the CAN device using the vendor-specific
 * implementation.
 *
 * @return int Returns 0 on success, or a non-zero error code on failure.
 */
CanReturnCode CanDevice::open() noexcept {
  LOG(Log::INF, CanLogIt::h()) << "Opening CAN device " << m_vendor;

  CanReturnCode result = vendor_open();

  if (result != CanReturnCode::success) {
    LOG(Log::ERR, CanLogIt::h())
        << "Failed to open CAN device: error code " << result;
  } else {
    LOG(Log::DBG, CanLogIt::h()) << "Successfully opened CAN device";
    // Calling diagnostics to initialize the support for calculated statistics,
    // if available.
    diagnostics();
  }

  return result;
}
/**
 * @brief Closes the CAN device.
 *
 * This function finalizes and closes the CAN device using the vendor-specific
 * implementation.
 *
 * @return int Returns 0 on success, or a non-zero error code on failure.
 */
CanReturnCode CanDevice::close() noexcept {
  LOG(Log::INF, CanLogIt::h()) << "Closing CAN device " << m_vendor;

  CanReturnCode result = vendor_close();

  if (result != CanReturnCode::success) {
    LOG(Log::ERR, CanLogIt::h())
        << "Failed to close CAN device: error code " << result;
  } else {
    LOG(Log::DBG, CanLogIt::h()) << "Successfully closed CAN device";
  }

  return result;
}

/**
 * @brief Sends a CAN frame.
 *
 * This function sends a single CAN frame using the vendor-specific
 * implementation.
 *
 * If the skip_send configuration parameter is set, the frame is not sent but
 * success is returned anyway.
 *
 * @param frame The CAN frame to be sent. It must be a valid frame.
 * @return int Returns 0 on success, or a non-zero error code on failure.
 */
CanReturnCode CanDevice::send(const CanFrame& frame) noexcept {
  if (m_args.config.skip_send.value_or(false)) {
    LOG(Log::DBG, CanLogIt::h())
        << "skip_send is set, CAN frame not sent: " << frame;
    return CanReturnCode::success;
  }

  LOG(Log::DBG, CanLogIt::h()) << "Sending CAN frame: " << frame;

  CanReturnCode result = vendor_send(frame);

  if (result != CanReturnCode::success) {
    LOG(Log::ERR, CanLogIt::h())
        << "Failed to send CAN frame: error code " << result;
  } else {
    LOG(Log::TRC, CanLogIt::h()) << "Successfully sent CAN frame: " << frame;
  }

  return result;
}

/**
 * @brief Sends multiple CAN frames.
 *
 * This function sends a list of CAN frames using the vendor-specific
 * implementation. It returns a vector of integers where each integer represents
 * the result of sending the corresponding CAN frame.
 *
 * @param frames A vector of CAN frames to be sent. Each frame must be a valid
 * frame.
 * @return std::vector<int> A vector of integers where each integer is 0 on
 * success or a non-zero error code on failure for the corresponding frame.
 */
std::vector<CanReturnCode> CanDevice::send(
    const std::vector<CanFrame>& frames) noexcept {
  std::vector<CanReturnCode> result(frames.size());
  std::transform(frames.begin(), frames.end(), result.begin(),
                 [this](const CanFrame& frame) { return send(frame); });
  return result;
}

/**
 * @brief Retrieves diagnostic information from the CAN device.
 *
 * This function retrieves and returns diagnostic information from the CAN
 * device using the vendor-specific implementation. The returned object contains
 * various parameters such as error counters, bus status, and other relevant
 * diagnostic data.
 *
 * @return CanDiagnostics A structure containing diagnostic information.
 * The structure is defined in the CanDiagnostics.h header file. Each field is
 * optional and depends on the vendor-specific implementation.
 */
CanDiagnostics CanDevice::diagnostics() noexcept {
  auto result = vendor_diagnostics();
  m_derived_stats.update(result);
  return result;
}

/**
 * @brief Creates a CAN device instance based on the specified vendor.
 *
 * This function creates and returns a unique pointer to a CAN device object
 * that corresponds to the specified vendor. The created device is configured
 * using the provided configuration.
 *
 * @param vendor A string view representing the vendor name. Supported values
 * are "loopback", "socketcan" (only Linux platforms or Windows with WSL),
 * "socketcan_systec" (only Linux, to bypass kernel panic of Systec when using
 * the restart-ms option and "anagate".
 * @param configuration A reference to a CanDeviceArguments object that contains
 * the configuration settings for the CAN device.
 * @return std::unique_ptr<CanDevice> A unique pointer to the created CAN device
 * object. Returns nullptr if the vendor is not recognized.
 * @throws std::bad_optional_access if a required configuration entry was not
 * provided.
 */
std::unique_ptr<CanDevice> CanDevice::create(
    std::string_view vendor, const CanDeviceArguments& configuration) {
  LOG(Log::INF, CanLogIt::h()) << "Creating CAN device for vendor: " << vendor;
  LOG(Log::INF, CanLogIt::h()) << "Configuration: " << configuration.config;

  if (vendor == "loopback") {
    LOG(Log::DBG, CanLogIt::h()) << "Creating Loopback CAN device";
    return std::make_unique<CanVendorLoopback>(configuration);
  }

#ifndef _WIN32
  if (vendor == "socketcan") {
    LOG(Log::DBG, CanLogIt::h()) << "Creating SocketCAN CAN device";
    warn_ignored_parameters(vendor, configuration.config,
                            CanVendorSocketCan::accepted_parameters);
    return std::make_unique<CanVendorSocketCan>(configuration);
  }

  if (vendor == "socketcan_systec") {
    LOG(Log::DBG, CanLogIt::h()) << "Creating SocketCAN Systec CAN device";
    warn_ignored_parameters(vendor, configuration.config,
                            CanVendorSocketCanSystec::accepted_parameters);
    return std::make_unique<CanVendorSocketCanSystec>(configuration);
  }
#endif

  if (vendor == "anagate") {
    LOG(Log::DBG, CanLogIt::h()) << "Creating Anagate CAN device";
    warn_ignored_parameters(vendor, configuration.config,
                            CanVendorAnagate::accepted_parameters);
    return std::make_unique<CanVendorAnagate>(configuration);
  }

  LOG(Log::ERR, CanLogIt::h()) << "Unrecognized CAN device vendor: " << vendor;
  return nullptr;
}

std::ostream& operator<<(std::ostream& os, CanReturnCode code) {
  switch (code) {
    case CanReturnCode::success:
      return os << "SUCCESS";
    case CanReturnCode::unknown_open_error:
      return os << "UNKNOWN_OPEN_ERROR";
    case CanReturnCode::socket_error:
      return os << "SOCKET_ERROR";
    case CanReturnCode::too_many_connections:
      return os << "TOO_MANY_CONNECTIONS";
    case CanReturnCode::timeout:
      return os << "TIMEOUT";
    case CanReturnCode::disconnected:
      return os << "NOT_CONNECTED";
    case CanReturnCode::internal_api_error:
      return os << "INTERNAL_API_ERROR";
    case CanReturnCode::unknown_send_error:
      return os << "UNKNOWN_SEND_ERROR";
    case CanReturnCode::not_ack:
      return os << "CAN_NACK";
    case CanReturnCode::tx_error:
      return os << "CAN_TX_ERROR";
    case CanReturnCode::tx_buffer_overflow:
      return os << "CAN_TX_BUFFER_OVERFLOW";
    case CanReturnCode::lost_arbitration:
      return os << "CAN_LOST_ARBITRATION";
    case CanReturnCode::invalid_bitrate:
      return os << "CAN_INVALID_BITRATE";
    case CanReturnCode::unknown_close_error:
      return os << "UNKNOWN_CLOSE_ERROR";
    default:
      return os << "Unknown";
  }
}
