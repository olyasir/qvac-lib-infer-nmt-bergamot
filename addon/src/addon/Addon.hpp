#pragma once

#include "model-interface/TranslationModel.hpp"
#include "qvac-lib-inference-addon-cpp/Addon.hpp"

namespace qvac_lib_inference_addon_bergamot {

using Addon = qvac_lib_inference_addon_cpp::Addon<TranslationModel>;

}

namespace qvac_lib_inference_addon_cpp {

template <>
void qvac_lib_inference_addon_bergamot::Addon::loadWeights(
    js_env_t* env, js_value_t* weightsData);

template <> std::string qvac_lib_inference_addon_bergamot::Addon::getNextPiece(std::string &input, size_t lastPieceEnd);

template <>
void qvac_lib_inference_addon_bergamot::Addon::processSignalUnloadWeights(
    std::string& input);

template <>
void qvac_lib_inference_addon_bergamot::Addon::processSignalFinetune(
    std::string& input);

template <>
template <>
void qvac_lib_inference_addon_bergamot::Addon::load(
    std::string modelPath,
    std::unordered_map<std::string, std::variant<double, int64_t>> config);

template <>
template <>
void qvac_lib_inference_addon_bergamot::Addon::reload(
    std::string modelPath,
    std::unordered_map<std::string, std::variant<double, int64_t>> config);

} // namespace qvac_lib_inference_addon_cpp
