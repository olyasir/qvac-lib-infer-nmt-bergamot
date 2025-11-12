#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>

#include "bergamot.hpp"
#include "qvac-lib-inference-addon-cpp/RuntimeStats.hpp"

namespace qvac_lib_inference_addon_bergamot {

class TranslationModel {
public:
  using Input = std::string;
  using InputView = std::string_view;
  using Output = std::string;

  TranslationModel() = default;
  explicit TranslationModel(const std::string& modelPath);
  void unload();
  void load();
  void reload();
  void saveLoadParams(const std::string &modelPath);
  void setConfig(
      const std::unordered_map<std::string, std::variant<double, int64_t>>&
          config);
  void setUseGpu(bool useGpu);

  void unloadWeights();

  std::unordered_map<std::string, std::variant<double, int64_t>>
  getConfig() const;
  void reset();
  void initializeBackend();
  bool isLoaded() const;

  // ModelInterface-compliant process method
  std::string process(
      const std::string& text,
      const std::function<void(const Output&)>& consumer);

  // Convenience overload for internal use
  std::string process(const std::string& text);

  std::string runtimeStatsToString() const;
  [[nodiscard]] qvac_lib_inference_addon_cpp::RuntimeStats runtimeStats() const;

  virtual ~TranslationModel();

  TranslationModel(const TranslationModel&) = delete;
  TranslationModel& operator=(const TranslationModel&) = delete;
  TranslationModel(TranslationModel&&) noexcept = default;
  TranslationModel& operator=(TranslationModel&&) noexcept = default;


private:
  size_t instance_id_{};

  std::string modelPath_;
  std::unique_ptr<bergamot_context, decltype(&bergamot_free)> bergamotCtx_{nullptr, bergamot_free};
  std::unordered_map<std::string, std::variant<double, int64_t>> config_;
  bool useGpu_ = false;  // Bergamot typically runs on CPU

  void updateConfig();
};

} // namespace qvac_lib_inference_addon_bergamot
