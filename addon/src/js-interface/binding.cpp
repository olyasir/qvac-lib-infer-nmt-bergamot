#include <iostream>
#include <vector>
#include <bare.h>
#include <js.h>

#include "qvac-lib-infer-bergamot.hpp"

// NOLINTBEGIN(readability-function-cognitive-complexity, cppcoreguidelines-macro-usage)
js_value_t* qvacLibInferenceAddonBergamotExports(js_env_t *env, js_value_t *exports) {

#define V(name, fn) \
  { \
    js_value_t *val; \
    if ( js_create_function(env, name, -1, fn, nullptr, &val) != 0) { \
      return nullptr; \
    } \
    if ( js_set_named_property(env, exports, name, val) != 0) { \
      return nullptr; \
    } \
  }

  V("createInstance", qvac_lib_inference_addon_bergamot::createInstance)
  V("unload", qvac_lib_inference_addon_bergamot::unload)
  V("load", qvac_lib_inference_addon_bergamot::load)
  V("reload", qvac_lib_inference_addon_bergamot::reload)
  V("loadWeights", qvac_lib_inference_addon_bergamot::loadWeights)
  V("unloadWeights", qvac_lib_inference_addon_bergamot::unloadWeights)
  V("activate", qvac_lib_inference_addon_bergamot::activate)
  V("append", qvac_lib_inference_addon_bergamot::append)
  V("status", qvac_lib_inference_addon_bergamot::status)
  V("pause", qvac_lib_inference_addon_bergamot::pause)
  V("stop", qvac_lib_inference_addon_bergamot::stop)
  V("cancel", qvac_lib_inference_addon_bergamot::cancel)
  V("destroyInstance", qvac_lib_inference_addon_bergamot::destroyInstance)
  V("setLogger", qvac_lib_inference_addon_bergamot::setLogger)
  V("releaseLogger", qvac_lib_inference_addon_bergamot::releaseLogger)
#undef V

  return exports;
}

BARE_MODULE(qvac_lib_inference_addon_bergamot, qvacLibInferenceAddonBergamotExports)
// NOLINTEND(readability-function-cognitive-complexity, cppcoreguidelines-macro-usage)
