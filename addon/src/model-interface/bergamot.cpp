#include "bergamot.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <sstream>

#include "translator/service.h"
#include "translator/response.h"
#include "translator/response_options.h"
#include "translator/translation_model.h"
#include "translator/parser.h"
#include "common/options.h"

// Initialize bergamot context from model path
bergamot_context* bergamot_init(const char* model_path, const bergamot_params& params) {
  try {
    auto* ctx = new bergamot_context();

    // Create service configuration
    marian::bergamot::BlockingService::Config service_config;
    service_config.cacheSize = params.cache_size;

    // Create the blocking service
    ctx->service = std::make_shared<marian::bergamot::BlockingService>(service_config);

    // Create translation model configuration using marian Options
    std::string model_dir(model_path);

    // Build a YAML/JSON config string
    std::ostringstream config_str;
    config_str << "beam-size: 1\n"
               << "normalize: 1.0\n"
               << "word-penalty: 0\n"
               << "max-length-break: 128\n"
               << "mini-batch-words: 1024\n"
               << "workspace: 128\n"
               << "max-length-factor: 2.0\n"
               << "skip-cost: true\n"
               << "cpu-threads: " << params.num_workers << "\n"
               << "quiet: true\n"
               << "quiet-translation: true\n"
               << "models:\n"
               << "  - " << model_dir << "/model.enes.intgemm.alphas.bin\n"
               << "vocabs:\n"
               << "  - " << model_dir << "/vocab.enes.spm\n"
               << "  - " << model_dir << "/vocab.enes.spm\n";

    // Parse configuration from string
    auto options = marian::bergamot::parseOptionsFromString(config_str.str(), /*validate=*/false);

    // Create the translation model
    ctx->model = std::make_shared<marian::bergamot::TranslationModel>(options, /*replicas=*/1);

    return ctx;
  } catch (const std::exception& e) {
    std::cerr << "Failed to initialize bergamot: " << e.what() << std::endl;
    return nullptr;
  }
}

// Translate text
std::string bergamot_translate(bergamot_context* ctx, const char* input) {
  if (!ctx || !ctx->service || !ctx->model) {
    return "";
  }

  try {
    auto start = std::chrono::high_resolution_clock::now();

    // Prepare input
    std::vector<std::string> inputs = {std::string(input)};

    // Prepare response options
    std::vector<marian::bergamot::ResponseOptions> options(1);
    options[0].qualityScores = false;
    options[0].alignment = false;
    options[0].HTML = false;

    // Translate
    auto responses = ctx->service->translateMultiple(ctx->model, std::move(inputs), options);

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    // Update statistics (approximate - bergamot doesn't separate encode/decode)
    ctx->total_decode_time += duration.count() / 1000000.0;

    if (!responses.empty()) {
      return responses[0].target.text;
    }

    return "";
  } catch (const std::exception& e) {
    std::cerr << "Translation failed: " << e.what() << std::endl;
    return "";
  }
}

// Get runtime statistics
int bergamot_get_runtime_stats(
    bergamot_context* ctx,
    double* encode_time,
    double* decode_time,
    int* total_tokens) {
  if (!ctx) {
    return -1;
  }

  if (encode_time) {
    *encode_time = ctx->total_encode_time;
  }
  if (decode_time) {
    *decode_time = ctx->total_decode_time;
  }
  if (total_tokens) {
    *total_tokens = ctx->total_tokens;
  }

  return 0;
}

// Reset runtime statistics
void bergamot_reset_runtime_stats(bergamot_context* ctx) {
  if (ctx) {
    ctx->total_encode_time = 0.0;
    ctx->total_decode_time = 0.0;
    ctx->total_tokens = 0;
  }
}

// Free bergamot context
void bergamot_free(bergamot_context* ctx) {
  delete ctx;
}

// Set configuration parameters
void bergamot_set_beam_size(bergamot_context* ctx, int beam_size) {
  if (ctx) {
    ctx->beam_size = beam_size;
  }
}

void bergamot_set_normalize(bergamot_context* ctx, bool normalize) {
  if (ctx) {
    ctx->normalize = normalize;
  }
}

void bergamot_set_max_length_factor(bergamot_context* ctx, int factor) {
  if (ctx) {
    ctx->max_length_factor = factor;
  }
}
