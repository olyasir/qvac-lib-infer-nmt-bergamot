#include "TranslationModel.hpp"

#include <chrono>
#include <iostream>
#include <sstream>
#include <vector>

#include "qvac-lib-inference-addon-cpp/Errors.hpp"
#include "qvac-lib-inference-addon-cpp/Logger.hpp"

namespace qvac_lib_inference_addon_bergamot {

TranslationModel::TranslationModel(const std::string& modelPath) {
  if (!modelPath.empty()) {
    saveLoadParams(modelPath);
  }
}

void TranslationModel::unload() { bergamotCtx_ = nullptr; }

void TranslationModel::load() {
  QLOG(
      qvac_lib_inference_addon_cpp::logger::Priority::INFO,
      "[TRANSLATION MODEL] modelPath_: " + modelPath_);

  if (modelPath_.empty()) {
    QLOG(
        qvac_lib_inference_addon_cpp::logger::Priority::ERROR,
        "[TRANSLATION MODEL] ERROR: modelPath_ is empty!");
    throw std::runtime_error("Failed to load model.");
  }

  QLOG(
      qvac_lib_inference_addon_cpp::logger::Priority::INFO,
      "[TRANSLATION MODEL] About to call bergamot_init()");

  bergamot_params params;
  params.use_gpu = useGpu_;
  params.num_workers = 1;
  params.cache_size = 0;

  std::ostringstream oss;
  oss << "[TRANSLATION MODEL] use_gpu set to: " << (useGpu_ ? "true" : "false");
  QLOG(qvac_lib_inference_addon_cpp::logger::Priority::INFO, oss.str());

  bergamotCtx_.reset(bergamot_init(modelPath_.c_str(), params));

  std::ostringstream ctxMsg;
  ctxMsg
      << "[TRANSLATION MODEL] bergamot_init() returned, ctx="
      << (void*)bergamotCtx_.get();
  QLOG(qvac_lib_inference_addon_cpp::logger::Priority::INFO, ctxMsg.str());

  if (bergamotCtx_ == nullptr) {
    QLOG(
        qvac_lib_inference_addon_cpp::logger::Priority::ERROR,
        "[TRANSLATION MODEL] ERROR: bergamotCtx_ is NULL!");
    throw std::runtime_error("Failed to load model");
  }

  QLOG(
      qvac_lib_inference_addon_cpp::logger::Priority::INFO,
      "[TRANSLATION MODEL] load() completed successfully");
}

void TranslationModel::reload() {
  unload();
  load();
}

void TranslationModel::saveLoadParams(const std::string& modelPath) {
  modelPath_ = modelPath;
}

void TranslationModel::reset() {
  if (bergamotCtx_) {
    bergamot_reset_runtime_stats(bergamotCtx_.get());
  }
}

void TranslationModel::initializeBackend() {
  // No-op: backend initialized by bergamot construction/init
}

bool TranslationModel::isLoaded() const { return bergamotCtx_ != nullptr; }

std::string TranslationModel::process(const std::string& text) {
  if (!bergamotCtx_) {
    QLOG(
        qvac_lib_inference_addon_cpp::logger::Priority::WARNING,
        "Attempted to process text without a model loaded");
    return "";
  }

  QLOG(
      qvac_lib_inference_addon_cpp::logger::Priority::DEBUG,
      "[PROCESS] Starting process for text length: " +
          std::to_string(text.length()));

  bool allAreSpace =
      std::all_of(text.begin(), text.end(), [](unsigned char chr) {
        return std::isspace(chr);
      });
  if (allAreSpace) {
    QLOG(
        qvac_lib_inference_addon_cpp::logger::Priority::DEBUG,
        "[PROCESS] Text is all spaces, returning empty");
    return "";
  }

  std::string output = bergamot_translate(bergamotCtx_.get(), text.c_str());
  return output;
}

std::string TranslationModel::process(
    const std::string& text,
    const std::function<void(const Output&)>& consumer) {
  std::string output = process(text);

  if (consumer) {
    consumer(output);
  }

  return output;
}

qvac_lib_inference_addon_cpp::RuntimeStats TranslationModel::runtimeStats()
    const { // NOLINT(readability-convert-member-functions-to-static)
  if (!bergamotCtx_) {
    return {};
  }

  double encodeTime = 0.0;
  double decodeTime = 0.0;
  int totalTokens = 0;

  if (bergamot_get_runtime_stats(
          bergamotCtx_.get(), &encodeTime, &decodeTime, &totalTokens) == 0) {
    return {
        std::make_pair(
            "totalTokens",
            std::variant<double, int64_t>(static_cast<int64_t>(totalTokens))),
        std::make_pair(
            "totalTime",
            std::variant<double, int64_t>(encodeTime + decodeTime)),
        std::make_pair("encodeTime", std::variant<double, int64_t>(encodeTime)),
        std::make_pair(
            "decodeTime", std::variant<double, int64_t>(decodeTime))};
  }

  return {};
}

std::string TranslationModel::runtimeStatsToString() const {
  auto stats = runtimeStats();
  if (stats.empty()) {
    return "No runtime statistics available";
  }

  std::ostringstream oss;
  for (const auto& stat : stats) {
    oss << stat.first << ": ";
    if (std::holds_alternative<double>(stat.second)) {
      oss << std::get<double>(stat.second);
    } else {
      oss << std::get<int64_t>(stat.second);
    }
    oss << '\n';
  }

  return oss.str();
}

TranslationModel::~TranslationModel() { unload(); }

std::unordered_map<std::string, std::variant<double, int64_t>>
TranslationModel::getConfig() const {
  return config_;
}

void TranslationModel::setConfig(
    const std::unordered_map<std::string, std::variant<double, int64_t>>&
        config) {
  config_ = config;
  updateConfig();
}

void TranslationModel::setUseGpu(bool useGpu) { useGpu_ = useGpu; }

void TranslationModel::unloadWeights() {
  // No-op, defined it for unit-testing template.
}

void TranslationModel::updateConfig() {
  if (bergamotCtx_) {
    auto setInt64Param = [&](const std::string& key, auto setter) {
      auto iter = config_.find(key);
      if (iter != config_.end()) {
        if (std::holds_alternative<int64_t>(iter->second)) {
          setter(bergamotCtx_.get(), static_cast<int>(std::get<int64_t>(iter->second)));
          QLOG(
              qvac_lib_inference_addon_cpp::logger::Priority::INFO,
              "Set " + key + " to " +
                  std::to_string(std::get<int64_t>(iter->second)));

        } else {
          QLOG(
              qvac_lib_inference_addon_cpp::logger::Priority::ERROR,
              "Error: Invalid type for parameter '" + key + "'. Expected int");
        }
      }
    };

    auto setBoolParam = [&](const std::string& key, auto setter) {
      auto iter = config_.find(key);
      if (iter != config_.end()) {
        if (std::holds_alternative<int64_t>(iter->second)) {
          bool value = std::get<int64_t>(iter->second) != 0;
          setter(bergamotCtx_.get(), value);
          QLOG(
              qvac_lib_inference_addon_cpp::logger::Priority::INFO,
              "Set " + key + " to " + (value ? "true" : "false"));
        } else {
          QLOG(
              qvac_lib_inference_addon_cpp::logger::Priority::ERROR,
              "Error: Invalid type for parameter '" + key + "'. Expected bool");
        }
      }
    };

    setInt64Param("beamsize", bergamot_set_beam_size);
    setBoolParam("normalize", bergamot_set_normalize);
    setInt64Param("maxlengthfactor", bergamot_set_max_length_factor);
  }
}

} // namespace qvac_lib_inference_addon_bergamot
