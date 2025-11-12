#include "Addon.hpp"

namespace qvac_lib_inference_addon_cpp {

// ADDON_CTOR_NOLINT_BEGIN
// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
template <>
void qvac_lib_inference_addon_bergamot::Addon::loadWeights(
    js_env_t* env, js_value_t* weightsData) {}

template <> std::string qvac_lib_inference_addon_bergamot::Addon::getNextPiece(std::string &input, size_t lastPieceEnd) {
  auto pieceEnd = input.find_first_of(".!?", lastPieceEnd);
  if (pieceEnd != std::string::npos) {
    ++pieceEnd;
  }
  return input.substr(lastPieceEnd, pieceEnd - lastPieceEnd);
}

template <> // NOLINT(cppcoreguidelines-pro-type-member-init)
template <> // NOLINT(cppcoreguidelines-pro-type-member-init)
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
qvac_lib_inference_addon_bergamot::Addon::
    Addon( // NOLINT(cppcoreguidelines-pro-type-member-init)
        js_env_t* env, std::reference_wrapper<const std::string> modelPath,
        std::unordered_map<std::string, std::variant<double, int64_t>> config,
        bool useGpu,
        js_value_t* jsHandle, js_value_t* outputCb,
        js_value_t*
            transitionCb) // NOLINT(cppcoreguidelines-pro-type-member-init)
    : env_{env}, transitionCb_{transitionCb}, model_{modelPath},
      jsHandle_{nullptr}, outputCb_{nullptr}, jsOutputCallbackAsyncHandle_{},
      threadsafeOutputCb_{
          nullptr} { // NOLINT(cppcoreguidelines-pro-type-member-init)
  model_.setUseGpu(useGpu);
  model_.load();
  model_.setConfig(config);
  initializeProcessingThread(env, jsHandle, outputCb, transitionCb);
}
// NOLINTEND(cppcoreguidelines-pro-type-member-init)
// ADDON_CTOR_NOLINT_END

template <>
void qvac_lib_inference_addon_bergamot::Addon::processSignalUnloadWeights(
    std::string& input) {
  throw qvac_errors::StatusError(
      qvac_errors::general_error::InvalidArgument,
      "Invalid signal: UnloadWeights");
}

template <>
void qvac_lib_inference_addon_bergamot::Addon::processSignalFinetune(
    std::string& input) {
  throw qvac_errors::StatusError(
      qvac_errors::general_error::InvalidArgument, "Invalid signal: Finetune");
}

template <>
template <>
void qvac_lib_inference_addon_bergamot::Addon::load(
    std::string modelPath,
    std::unordered_map<std::string, std::variant<double, int64_t>> config) {
  {
    std::scoped_lock lock(mtx_);
    if (status_ != AddonStatus::Unloaded)
      throw qvac_errors::StatusError(
          qvac_errors::general_error::InternalError,
          "load called when status not UNLOADED");
    model_.saveLoadParams(modelPath);
    signal_ = ProcessSignals::Load;
    if (!config.empty()) {
      model_.setConfig(config);
    }
  }
}

template <>
template <>
void qvac_lib_inference_addon_bergamot::Addon::reload(
    std::string modelPath,
    std::unordered_map<std::string, std::variant<double, int64_t>> config) {
  {
    std::scoped_lock lock(mtx_);
    if (!modelPath.empty()) {
      model_.saveLoadParams(modelPath);
      signal_ = ProcessSignals::Reload;
    }
    if (!config.empty()) {
      model_.setConfig(config);
    }
  }
}

} // namespace qvac_lib_inference_addon_cpp
