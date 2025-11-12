#include "qvac-lib-infer-bergamot.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <iostream>
#include <memory>
#include <span>
#include <unordered_map>
#include <variant>
#include <vector>

#include "addon/Addon.hpp"
#include "qvac-lib-inference-addon-cpp/JsInterface.hpp"
#include "qvac-lib-inference-addon-cpp/JsUtils.hpp"

namespace js = qvac_lib_inference_addon_cpp::js;
using JsIfBergamot = qvac_lib_inference_addon_cpp::JsInterface<qvac_lib_inference_addon_bergamot::Addon>;

static std::unordered_map<std::string, std::variant<double, int64_t>>
getConfigVariantMap(
    js_env_t* env, js::Object configurationParams, const char* propertyName) {
  auto configOpt =
      configurationParams.getOptionalProperty<js::Object>(env, propertyName);
  std::unordered_map<std::string, std::variant<double, int64_t>>
      configVariantMap;

  if (!configOpt.has_value()) {
    return configVariantMap;
  }

  auto config = configOpt.value();
  js_value_t* configKeys;
  JS(js_get_property_names(env, config, &configKeys));

  js::Array configKeysArray(env, configKeys);
  uint32_t configKeysSz = configKeysArray.size(env);

  while (configKeysSz > 0) {
    configKeysSz--;
    js_value_t* key;
    JS(js_get_element(env, configKeys, configKeysSz, &key));
    auto value = config.getProperty(env, key);

    std::string keyString = js::String::fromValue(key).as<std::string>(env);
    std::transform(
        keyString.begin(),
        keyString.end(),
        keyString.begin(),
        [](unsigned char c) { return std::tolower(c); });
    if (js::is<js::Int32>(env, value) || js::is<js::Uint32>(env, value) ||
        js::is<js::BigInt>(env, value)) {
      auto jsNumber = js::Number{env, value};
      configVariantMap[keyString] = jsNumber.as<int64_t>(env);
    } else if (js::is<js::Number>(env, value)) {
      auto jsNumber = js::Number{env, value};
      configVariantMap[keyString] = jsNumber.as<double>(env);
    } else {
      std::string msg = "Expected numeric value for config key '" + keyString +
                        "' but got a different type";
      throw qvac_errors::StatusError(
          qvac_errors::general_error::InvalidArgument, msg);
    }
  }

  return configVariantMap;
}

// Specialization of JsInterface methods for Bergamot addon
namespace qvac_lib_inference_addon_cpp {

template <> js_value_t *JsIfBergamot::createInstance(js_env_t *env, js_callback_info_t *info) try {
  auto args = js::getArguments(env, info);
  if (args.size() != 4) {
    throw qvac_errors::StatusError(
        qvac_errors::general_error::InvalidArgument,
        "Incorrect number of parameters. Expected 4 parameters");
  }
  if (!js::is<js::Function>(env, args[2])) {
    throw qvac_errors::StatusError(
        qvac_errors::general_error::InvalidArgument,
        "Expected output callback as function");
  }
  auto configurationParams = js::Object{env, args[1]};
  auto modelPathJs = configurationParams.getOptionalProperty<js::String>(env, "path");
  std::string modelPath = modelPathJs ? modelPathJs.value().as<std::string>(env) : "";

  auto numericConfig = getConfigVariantMap(env, configurationParams, "config");

  // Extract use_gpu boolean parameter (defaults to true if not specified)
  bool useGpu = true;
  auto useGpuOpt = configurationParams.getOptionalProperty<js::Boolean>(env, "use_gpu");
  if (useGpuOpt.has_value()) {
    useGpu = useGpuOpt.value().as<bool>(env);
  }

  std::scoped_lock instancesLock{instancesMtx_};
  auto& handle = instances_.emplace_back(
      std::make_unique<qvac_lib_inference_addon_bergamot::Addon>(
          env, std::cref(modelPath), numericConfig, useGpu, args[0], args[2], args[3]));

  return js::External::create(env, handle.get());
}
JSCATCH

template <> js_value_t *JsIfBergamot::load(js_env_t *env, js_callback_info_t *info) try {
  auto args = js::getArguments(env, info);
  if (args.size() != 2) {
    throw qvac_errors::StatusError(
        qvac_errors::general_error::InvalidArgument, "Expected 2 parameters");
  }
  auto &instance = getInstance(env, args[0]);
  auto configurationParams = js::Object{env, args[1]};
  std::optional<js::String> modelPath =
      configurationParams.getOptionalProperty<js::String>(env, "path");
  auto numericConfig = getConfigVariantMap(env, configurationParams, "config");
  instance.load(
      modelPath ? modelPath.value().as<std::string>(env) : "", numericConfig);

  return nullptr;
}
JSCATCH

template <> js_value_t *JsIfBergamot::reload(js_env_t *env, js_callback_info_t *info) try {
  auto args = js::getArguments(env, info);
  if (args.size() != 2) {
    throw qvac_errors::StatusError(
        qvac_errors::general_error::InvalidArgument, "Expected 2 parameters");
  }
  auto &instance = getInstance(env, args[0]);
  auto configurationParams = js::Object{env, args[1]};
  std::optional<js::String> modelPath =
      configurationParams.getOptionalProperty<js::String>(env, "path");
  auto numericConfig = getConfigVariantMap(env, configurationParams, "config");
  instance.reload(
      modelPath ? modelPath.value().as<std::string>(env) : "", numericConfig);

  return nullptr;
}
JSCATCH

} // namespace qvac_lib_inference_addon_cpp

namespace qvac_lib_inference_addon_bergamot {

js_value_t *createInstance(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::createInstance(env, info);
}

js_value_t *unload(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::unload(env, info);
}

js_value_t *load(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::load(env, info);
}

js_value_t *reload(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::reload(env, info);
}

js_value_t* loadWeights(js_env_t* /*env*/, js_callback_info_t* /*info*/) {
  throw std::logic_error{"loadWeights not supported"};
}

js_value_t* unloadWeights(js_env_t* /*env*/, js_callback_info_t* /*info*/) {
  throw std::logic_error{"unloadWeights not supported"};
}

js_value_t *activate(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::activate(env, info);
}

js_value_t *append(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::append(env, info);
}

js_value_t *status(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::status(env, info);
}

js_value_t *pause(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::pause(env, info);
}

js_value_t *stop(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::stop(env, info);
}

js_value_t *cancel(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::cancel(env, info);
}

js_value_t *destroyInstance(js_env_t *env, js_callback_info_t *info) {
  return JsIfBergamot::destroyInstance(env, info);
}

js_value_t* setLogger(js_env_t* env, js_callback_info_t* info) {
  return JsIfBergamot::setLogger(env, info);
}

js_value_t* releaseLogger(js_env_t* env, js_callback_info_t* info) {
  return JsIfBergamot::releaseLogger(env, info);
}

} // namespace qvac_lib_inference_addon_bergamot
